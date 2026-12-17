#include "GameState.h"
#include "Engine/Engine.h"
#include "Resource/AssetRegistry.h"
#include "Resource/Audio/Audio.h"
#include "Resource/Render/Mesh.h"
#include "Resource/Render/Shader.h"
#include "Resource/Render/Texture.h"
#include "Resource/Render/ParticleEffect.h"
#include "Resource/PathManager.h"
#include "Input/PlayerInput.h"
#include "Input/InputAction.h"
#include "Input/KeyConstants.h"
#include "Utils/Logger.h"
#include "ECS/Components/Components.h"
#include "ECS/Entity/Hierarchy.h"
#include "Collision/CollisionEvent.h"
#include "Event/EventDispatcher.h"
#include "Prefab/Prefab.h"
#include "Prefab/UIPrefab.h"
#include "Serialization/ComponentSerializer.h"
#include "ECS/Components/Nametag.h"
#include "Particle/ParticleEmitterPool.h"
#include "Utils/RegistryEntry.h"
#include "Containers/EntityPool.h"

#include "WaveComponent.h"
#include "WaveCollisionComponent.h"
#include "WavePool.h"
#include "WaveColliderPool.h"
#include "WaveManager.h"
#include "Wave/WaveEvent.h"

#include "LobbyState.h"
REGISTER_STATE(GameState)

using namespace tomato;

GameState::GameState(Engine& engine) : State(engine) {}

GameState::~GameState() = default;

void GameState::Init()
{
    Mesh::Create(Mesh::Primitive::OpenCylinder, 50, 10);

    entt::entity player = Prefab::CreateCharacter(registry_, true, "Player");
    auto& trfP0 = registry_.get<TransformComponent>(player);
    trfP0.SetPosition(1, -1, 0);

    auto& renderp0 = registry_.get<RenderComponent>(player);
    renderp0.mesh = GetAssetID(Mesh::GetPrimitiveName(Mesh::Primitive::Sphere));
    renderp0.color = { 0.f, 1.f, 1.f, 1.f };
    auto& channelp = registry_.get<PlayerControlledComponent>(player);
    channelp.playerIdx = 0;
    registry_.emplace<WaveCollisionComponent>(player);
    entt::entity colObj = registry_.get<HierarchyComponent>(player).children[0];
    auto& colp = registry_.get<ColliderComponent>(colObj);
    colp.layer = CollisionLayer::Wave1;
    auto& moveP0 = registry_.get<MovementComponent>(player);
    // moveP0.control = InputControl::Accelerate;

    entt::entity player1 = Prefab::CreateCharacter(registry_, true, "Player");
    auto& trfP1 = registry_.get<TransformComponent>(player1);
    trfP1.SetPosition(-1, -1, 0);

    auto& renderp1 = registry_.get<RenderComponent>(player1);
    renderp1.mesh = GetAssetID(Mesh::GetPrimitiveName(Mesh::Primitive::Sphere));
    renderp1.color = { 0.f, 0.5f, 0.2f, 1.f };
    auto& channelp1 = registry_.get<PlayerControlledComponent>(player1);
    channelp1.playerIdx = 1;
    registry_.emplace<WaveCollisionComponent>(player1);
    entt::entity colObj1 = registry_.get<HierarchyComponent>(player1).children[0];
    auto& colp1 = registry_.get<ColliderComponent>(colObj1);
    colp1.layer = CollisionLayer::Wave2;

    // entt::entity box = Prefab::CreateWorldObject(registry_, true, false, true, "Box");
    // auto& trfBox = registry_.get<TransformComponent>(box);
    // trfBox.SetPosition(-0.5, -2.425, -0.1);

    auto& wavePool = EntityPool<WavePoolTraits>::EmplaceInContext(registry_);
    auto& colliderPool = EntityPool<WaveColliderPoolTraits>::EmplaceInContext(registry_);
    registry_.ctx().emplace<WaveManager>(wavePool, colliderPool);

    // Ground
    entt::entity ground = Prefab::CreateGround(registry_);
    auto& trfGnd = registry_.get<TransformComponent>(ground);
    trfGnd.SetPosition(0, -3, 0);
    trfGnd.SetScale(20, 0.1, 20);
    auto& renderGnd = registry_.get<RenderComponent>(ground);
    //renderGnd.color = { 0.639f, 0.8f, 0.639f, 1.f };
    renderGnd.color = { 0.710f, 0.839f, 0.573f, 1.f };
    auto& stencilGnd = registry_.emplace<StencilComponent>(ground);
    stencilGnd.writeRef = 1 << 0;


    engine_.collisionLayerMtx_.SetCollisionLayer(CollisionLayer::Wave1, CollisionLayer::Wave2, true);


    auto& eventDispatcher = EventDispatcher::Simulation();
    eventDispatcher.Connect<TriggerEnterEvent, &OnTriggerEnter>();
//    eventDispatcher.Connect<TriggerExitEvent, &OnTriggerExit>();
    eventDispatcher.Connect<WaveCollisionEvent, &OnWaveCollision>();
    eventDispatcher.Connect<LandingEvent, &GameState::MakeWaveJump>(*this);

    engine_.SetLobbyFactory([](Engine& e) { return std::make_unique<LobbyState>(e); });
    auto btn = UIPrefab::CreateButton(registry_, "Exit", { 80.f, 40.f }, {770.f, 400.f});
    auto& mouseEvt = registry_.get<MouseEventComponent>(btn);

    mouseEvt.onClick =
        [this](const MouseClickEvent& e)
        {
            engine_.Network().LeaveMatch();
            if(engine_.GetNetMode() == NetMode::NM_Alone)
                engine_.SetNextState(std::make_unique<LobbyState>(engine_));
        };
}

void GameState::Update()
{
}

void GameState::Exit()
{}

void GameState::OnTriggerEnter(const tomato::TriggerEnterEvent& event) {
    entt::entity a = GetRootEntity(event.reg, event.a);
    entt::entity b = GetRootEntity(event.reg, event.b);

    if (event.reg->all_of<WaveColliderTag>(b))
        EventDispatcher::Simulation().Enqueue(WaveCollisionEvent{a, event.reg});
    else if (event.reg->all_of<WaveColliderTag>(a))
        EventDispatcher::Simulation().Enqueue(WaveCollisionEvent{b, event.reg});

    entt::entity root1 = GetRootEntity(event.reg, event.a);
    entt::entity root2 = GetRootEntity(event.reg, event.b);

//    {
//        auto* testComp = event.reg->try_get<WaveCollisionComponent>(root1);
//        if (testComp && event.reg->all_of<WaveColliderTag>(root2))
//        {
//            if (auto* render = event.reg->try_get<RenderComponent>(root1))
//            {
//                if (!testComp->color.has_value())
//                    testComp->color = render->color;
//                render->color = WaveCollisionComponent::COLLISION_COLOR;
//            }
//        }
//    }
//
//    {
//        auto* testComp = event.reg->try_get<WaveCollisionComponent>(root2);
//        if (testComp && event.reg->all_of<WaveColliderTag>(root1))
//        {
//            if (auto* render = event.reg->try_get<RenderComponent>(root2))
//            {
//                if (!testComp->color.has_value())
//                    testComp->color = render->color;
//                render->color = WaveCollisionComponent::COLLISION_COLOR;
//            }
//        }
//    }
}

void GameState::OnTriggerExit(const tomato::TriggerExitEvent& event)
{
    entt::entity root = GetRootEntity(event.reg, event.a);
    if (auto* testComp = event.reg->try_get<WaveCollisionComponent>(root))
    {
        if (auto* render = event.reg->try_get<RenderComponent>(root))
        {
            if (testComp->color.has_value())
                render->color = testComp->color.value();
        }
    }

    root = GetRootEntity(event.reg, event.b);
    if (auto* testComp = event.reg->try_get<WaveCollisionComponent>(root))
    {
        if (auto* render = event.reg->try_get<RenderComponent>(root))
        {
            if (testComp->color.has_value())
                render->color = testComp->color.value();
        }
    }
}

void GameState::OnWaveCollision(const WaveCollisionEvent& event)
{
    std::cout << "wave collision\n";
}

void GameState::MakeWaveJump(const LandingEvent& event)
{
    if (event.isLandedOnCharacter)
        return;

    if (event.remainingJumpCount == 0)
        registry_.ctx().get<WaveManager>().Acquire(registry_, event.e, event.position, 0.01f);
}
