#include "Engine/Engine.h"
#include "Engine/EngineConfig.h"
#include "Engine/EngineDebug.h"
#include "Event/EventDispatcher.h"
#include "Simulation/Tick/TickClock.h"
#include "Render/GLStateCache.h"
#include "State/State.h"
#include "State/StateEvent.h"
#include "ECS/Systems/GarbageEntityCollectionSystem.h"
#include "ECS/SystemFramework/SystemUpdateContexts.h"
#include "ECS/SystemFramework/SystemRegistry.h"
#include "GameNetwork/Rollback/RollbackManager.h"
#include "Serialization/ComponentSerializer.h"
#include "Serialization/ComponentRegistry.h"
#include "Editor.h"
#include "Utils/Bitmask/BitmaskOperators.h"
#include "Utils/Logger.h"
#include "Utils/PassKey.h"
#include "Profiler/Profiler.h"
#include "Profiler/CPUProfiler.h"
#include "Input/KeyStateMap.h"

namespace tomato
{
    Engine::Engine(const int width, const int height, const char* title, NetMode netMode)
        : window_(width, height, title)
        , input_(window_)
    {
        ConnectInputChain();

        localPlayers_.reserve(MAX_MATCH_PLAYERS);
        localPlayers_.emplace_back(0);

        InitializeSerialization();

        editor_.InitImGui(window_.GetHandle(), this);

        EventDispatcher::GetInstance().Connect<Event::ChangeStateRequest, &Engine::OnChangeStateRequest>(*this);
        EventDispatcher::GetInstance().Connect<Event::NetworkModeRequest, &Engine::OnNetworkModeRequest>(*this);
    }

    Engine::~Engine()
    {
        editor_.ShutdownImGui();
    }

    void Engine::Run()
    {
        auto& systemRegistry = SystemRegistry::GetInstance();
        systemRegistry.RegisterSystems(systemManager_);
        systemRegistry.RegisterEventCallbacks();

        TickClock tickClock;
        TickPolicy tickPolicy{ GetNetMode() == NetMode::NM_Alone ? TickPolicy::Discard : TickPolicy::Keep};

#ifdef TOMATO_ENGINE
        RunMode runMode{RunMode::Editor};
#else
        RunMode runMode{RunMode::Game};
#endif

        window_.SetWindowUserPointer(input_);
        GarbageEntityCollectionSystem garbageCollectionSystem;

        auto& profiler = Profiler::GetInstance();

        ChangeState(tickClock);
        while (!window_.ShouldClose() && isRunning_)
        {
            if (nextState_)
                ChangeState(tickClock);

            // std::cout << "       *========== " << tickClock.GetTick() << " ==========*\n";
            CPU_PROFILER_TOTAL_BEGIN()

            /*if (network_->IsPlaying() && tickClock.GetTick() % 60 == 0)
                std::cout << "lag " << tickClock.GetTick() - netSession_->GetConfirmedTick() << "\n";*/

            networkRuntime_.ApplyPending(currState_.get()); // 네트워크 모드 지연 적용
            if (networkRuntime_.PollIncoming(tickClock)) // 패킷 처리
                OnMatchEnded();

            // *---------- Rollback and resimulate
            auto currT = tickClock.GetTick();
            int64_t lateT;
            if (networkRuntime_.ShouldRollback(currT, lateT))
            {
                // std::cout << "       Rollback " << lateT << "~" << currT << "\n";
                SimContext rbSimCtx{ currState_.get(), lateT };
                Rollback(rbSimCtx);
                Resimulate(rbSimCtx, currT);
                // std::cout << "       Rollback finish\n";
            }
            // ----------* Rollback and resimulate

            ProcessInputEvents();

            // *---------- Simulate and render
            SimContext simCtx{ currState_.get(), tickClock.GetTick() };
            garbageCollectionSystem.Update(simCtx);

            FixedUpdate(tickClock, tickPolicy, simCtx, runMode);

            networkRuntime_.ProcessOutgoingMessages(tickClock.GetTick() - 1);

            Update(simCtx, runMode);
            UpdateEditor(tickClock, runMode);

            CPU_PROFILER_TOTAL_END()

            window_.SwapBuffers();
            // ----------* Simulate and render
        }

        if (profiler.IsActive())
        {
            profiler.SetActive(false);
            profiler.End();
        }
    }

    LocalPlayer* Engine::AddLocalPlayer(int playerIdx)
    {
        if (GetNetMode() == NetMode::NM_Client)
            return nullptr;

        if (playerIdx < 0 || playerIdx >= MAX_MATCH_PLAYERS)
            return nullptr;

        for (const auto& localPlayer : localPlayers_)
        {
            if (localPlayer.playerIdx == playerIdx)
                return nullptr;
        }

        return &localPlayers_.emplace_back(playerIdx);
    }

    void Engine::SetNextState(std::unique_ptr<State>&& newState)
    {
        nextState_ = std::move(newState);
    }

    void Engine::TryStartGame(std::unique_ptr<State>&& newState)
    {
        if (!networkRuntime_.HasClient())
            return;

        auto& network_ = networkRuntime_.Client().Network();
        if (network_.GetNetState() == ClientNetworkState::NSS_Starting)
        {
            ServerTimeMs startTime = network_.GetLocalStartTime();
            if (startTime == 0) return;
            auto now = static_cast<ServerTimeMs>(
                duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now().time_since_epoch()).count());

            if (static_cast<int32_t>(now - startTime) >= 0)
            {
                network_.SetNetState(ClientNetworkState::NSS_Playing);
                SetNextState(std::move(newState));
                std::cout << now << "\n##### Game Start #####\n\n";
            }
        }
    }

    void Engine::ConnectInputChain()
    {
        auto& keyStateMap = KeyStateMap::GetInstance();

        // EnTT::sigh는 뒤에 연결한 리스너부터 호출
        // Editor - KeyStateMap - UI - Game
        input_.keySignal_.Connect<&Engine::OnLocalPlayerKeyEvent>(*this);
        input_.keySignal_.Connect<&InputUI::OnKeyEvent>(inputUI_);
        input_.keySignal_.Connect<&KeyStateMap::OnKeyEvent>(keyStateMap);
        input_.keySignal_.Connect<&Editor::OnKeyEvent>();

        input_.cursorSignal_.Connect<&InputUI::OnCursorPosEvent>(inputUI_);
        input_.cursorSignal_.Connect<&KeyStateMap::OnCursorPosEvent>(keyStateMap);
    }

    void Engine::ProcessInputEvents()
    {
        window_.TMP_CheckEscapeKey();
        window_.PollEvents();
    }

    bool Engine::OnLocalPlayerKeyEvent(const KeyEvent& event)
    {
        for (auto& localPlayer : localPlayers_)
            localPlayer.playerInput.OnKeyEvent(event);
        return true;
    }

    void Engine::UpdateLocalPlayerInputs(int64_t tick)
    {
        for (auto& localPlayer : localPlayers_)
        {
            localPlayer.playerInput.UpdateSnapshot(tick);
            currState_->SetPlayerInput(
                tick, localPlayer.playerInput.GetSnapshot(),
                GetNetMode() == NetMode::NM_Client ? networkRuntime_.Client().Network().GetMyPlayerID() : localPlayer.playerIdx);
        }
    }

    void Engine::FixedUpdate(TickClock& tc, const TickPolicy policy, SimContext& simCtx, RunMode mode)
    {
        int cnt = tc.GetSimulateNum(policy);
        while (cnt--)
        {
            simCtx.tick = tc.GetTick();

            // GetSimulateNum()에서 이번 프레임에 시뮬레이션 할 시간을 미리 소비하므로,
            //  빠져나가면 남은 시간은 버려지기만 할 뿐, 프레임이 밀렸을 때처럼 몰아서 따라잡지 않음
            if (networkRuntime_.HasClient())
            {
                auto& netSession_ = networkRuntime_.Client().GameNet();
                if (netSession_.ShouldStall(simCtx.tick))
                {
                    static int64_t lastPrintedStallTick = -1;
                    if (simCtx.tick != lastPrintedStallTick)
                    {
                        netSession_.DebugPrintInputStatus(simCtx.tick);
                        lastPrintedStallTick = simCtx.tick;
                    }
                    break;
                }
                TICK_LOG("\n *--------- " << simCtx.tick << " ---------*\n");
            }

            UpdateLocalPlayerInputs(simCtx.tick);

            if (networkRuntime_.HasClient())
            {
                auto& netSession_ = networkRuntime_.Client().GameNet();
                netSession_.PredictRemoteInputs(simCtx.tick);
                netSession_.DeactivateRemovedPlayers(simCtx.tick);
            }

            systemManager_.FixedUpdate(simCtx, mode);

            EventDispatcher::GetInstance().Update();
            currState_->Update();   // !!!!!! temporary !!!!!!

            ++simCtx.tick;
            tc.AddTick();

            networkRuntime_.CaptureSnapshot(simCtx);
        }
    }

    void Engine::Update(SimContext& simCtx, RunMode mode)
    {
        systemManager_.Update(simCtx, mode);
    }

    void Engine::UpdateEditor(TickClock& tc, RunMode& mode)
    {
        RunMode before{mode};

        editor_.BeginFrame();
        editor_.Draw(tc.GetTick(), currState_.get(), mode);
        editor_.EndFrame();

        // GL 상태 값 초기화
        auto& renderCtx = currState_->GetRegistry().ctx().get<RenderContext>();
        if (currState_)
            renderCtx.glState.Invalidate();

        if (before != mode)
        {
            renderCtx.runMode = mode;
            tc.ResetTick(PassKey<Engine>());
        }
    }

    void Engine::OnChangeStateRequest(const Event::ChangeStateRequest& event)
    {
        loaded = true;

        // 직렬화함수 호출하면서 Engine& 매개변수로 넘기기
        // 직렬화함수에서 직렬화 + 레지스트리 세팅 후 engine.SetNextState로 등록
        serializer_.LoadState(*this, event.filepath.string().c_str());
    }

    void Engine::OnMatchEnded()
    {
        if (nextState_) return;
        if (!lobbyFactory_)
        {
            //TMT_WARN << "Lobby factory is not set.";
            return;
        }
        SetNextState(lobbyFactory_(*this));
    }

    void Engine::OnNetworkModeRequest(const Event::NetworkModeRequest& event)
    {
        networkRuntime_.RequestClient(event.client);
        networkRuntime_.RequestServer(event.server);
    }

    void Engine::ChangeState(TickClock& tc)
    {
        if (!nextState_)
        {
            if (!currState_)
                nextState_ = std::make_unique<State>(*this);
            else
            {
                TMT_WARN << "Next state is NULL.";
                isRunning_ = false;
                return;
            }
        }

        if (currState_)
            currState_->Exit();

        currState_ = std::move(nextState_);
        currState_->Init();
        // TMT_DEBUG << "Key for current State's factory function: " << std::type_index(typeid(*currState_)).name();

        if (!loaded)
            currState_->CreateDefaultEntities();
        loaded = false;
        inputUI_.SetState(currState_.get());

        tc.ResetTick(PassKey<Engine>());
        SimContext simCtx{ currState_.get(), tc.GetTick() };
        systemManager_.Update(TickPhase::PostUpdate, simCtx, RunMode::Game | RunMode::Editor);

        networkRuntime_.OnStateChanged(currState_.get(), simCtx);
    }

    void Engine::Rollback(SimContext& simCtx)
    {
        networkRuntime_.RollBack(simCtx);
        systemManager_.Update(TickPhase::PostUpdate, simCtx, RunMode::Rollback);
    }

    void Engine::Resimulate(SimContext& simCtx, const uint32_t currT)
    {
        while (simCtx.tick < currT)
        {
            // std::cout << "        --------- " << rbSimCtx.tick << " ---------\n";
            if (!networkRuntime_.HasClient())
                break;

            auto& netSession_ = networkRuntime_.Client().GameNet();
            netSession_.PredictRemoteInputs(simCtx.tick);
            netSession_.DeactivateRemovedPlayers(simCtx.tick);

            systemManager_.FixedUpdate(simCtx, RunMode::Rollback);
            EventDispatcher::GetInstance().Update();
            currState_->Update();   // !!!!!! temporary !!!!!!

            ++simCtx.tick;
            networkRuntime_.CaptureSnapshot(simCtx);
        }
    }

    void Engine::InitializeSerialization()
    {
        Serialization::ComponentRegistry::GetInstance().Init();
    }

}
