#ifndef MANGO_SYSTEMUPDATECONTEXTS_H
#define MANGO_SYSTEMUPDATECONTEXTS_H

#include <unordered_map>
#include <entt/entt.hpp>
#include <glm/vec3.hpp>
#include "State/State.h"
#include "Simulation/Tick/TickFwd.h"
#include "Network/ClientNetwork.h"
#include "Collision/CollisionFwd.h"
#include "Collision/CollisionCache.h"
#include "Render/GLStateCache.h"
#include "ECS/SystemFramework/SystemConstants.h"
#include "Engine/EngineConfig.h"

namespace tomato
{
    struct SimContext
    {
        SimContext(State* s, Tick t) : state(s), tick(t) {}

        State* state;
        Tick tick;
    };

    struct CollisionContext
    {
        CollisionLayerMatrix* layerMtx{nullptr};
        std::unordered_map<ContactPair, ContactCache> cacheMap;
    };

    struct RenderContext
    {
        entt::entity mainCam{entt::null};
        entt::entity editorCam{entt::null};

        GLStateCache glState;

#ifdef TOMATO_ENGINE
        RunMode runMode{RunMode::Editor};
#else
        RunMode runMode{RunMode::Game};
#endif
    };

    struct UIContext
    {
        std::vector<entt::entity> screenDrawList;
        std::vector<entt::entity> worldDrawList;

        std::vector<entt::entity> selectableList;

        bool selectableDirty{ true };
    };
}

#endif //MANGO_SYSTEMUPDATECONTEXTS_H
