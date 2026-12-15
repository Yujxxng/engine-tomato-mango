#include <memory>
#include "Engine/Engine.h"
#include "Engine/EngineConfig.h"

// #define TOMATO_LOG_OUTPUT
#ifdef TOMATO_LOG_OUTPUT
#include <cstdio>
#endif

//#define TOMATO_SERVER
#ifdef TOMATO_SERVER
#include "Server/MatchServer.h"

#else
#include "Resource/PathManager.h"
#include "PlayTest/ExampleState.h"
#include "Game/GameState.h"
#include "Game/LobbyState.h"

#include "Input/GameInput.h"
#endif

//#define TOMATO_GREENTEA

using namespace tomato;

int main() {
#if defined(TOMATO_SERVER)
    auto server = std::make_unique<MatchServer>();
    server->Run();

#else //TOMATO_SERVER
#ifdef TOMATO_LOG_OUTPUT
    FILE* fp{nullptr};
    freopen_s(&fp, "log.txt", "w", stdout);
#endif // TOMATO_LOG_OUTPUT

    PathManager::SetProjectRoot(TMT_PROJECT_ROOT);

    Engine engine(1920, 1080, "TOMATO");
    SetDefaultGameInput(engine, false);

#if defined(TOMATO_GREENTEA)
    engine.SetNextState(std::make_unique<GameState>(engine));

#else //TOMATO_GREENTEA
    engine.SetNextState(std::make_unique<LobbyState>(engine));

#endif //TOMATO_GREENTEA

    engine.Run();

#endif //TOMATO_SERVER
}
