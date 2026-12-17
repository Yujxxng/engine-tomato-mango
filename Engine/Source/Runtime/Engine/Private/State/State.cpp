#include "Engine/Engine.h"
#include "State/State.h"
#include "State/StateRegistry.h"
#include "ECS/SystemFramework/SystemUpdateContexts.h"
#include "ECS/Entity/Entity.h"
#include "ECS/Entity/Hierarchy.h"
#include "ECS/Components/EditorTag.h"
#include "ECS/Components/Hierarchy.h"
#include "ECS/Components/PendingDestroy.h"
#include "ECS/Components/UI.h"
#include "Particle/ParticleEmitterPool.h"
#include "Particle/ParticleConfig.h"
#include "Prefab/Prefab.h"
#include "Utils/PassKey.h"
#include "Render/GLStateCache.h"

namespace tomato
{
    State::State(Engine& engine) : engine_(engine)
    {
        registry_.on_construct<PendingDestroyComponent>().template connect<&OnPendingDestroyComponentConstructed>();
        registry_.on_construct<SelectableComponent>().template connect<&OnSelectableComponentConstructed>();
        registry_.on_destroy<ActiveTag>().template connect<&OnActiveTagDestroyed>();
        registry_.on_destroy<HierarchyComponent>().template connect<&OnHierarchyComponentDestroyed>();
        registry_.on_destroy<SelectableComponent>().template connect<&OnSelectableComponentConstructed>();

        registry_.ctx().emplace<RenderContext>();
        registry_.ctx().emplace<CollisionContext>();
        registry_.ctx().emplace<UIContext>();
        registry_.ctx().emplace<EntityNameGenerator>();

        registry_.ctx().emplace<ParticleConfig>();
        ParticleEmitterPool::EmplaceInContext(registry_);

        //// Set render context
        auto& renderCtx = registry_.ctx().get<RenderContext>();

        // Create editor camera
        entt::entity& editCam = renderCtx.editorCam;
        editCam = Prefab::CreateCamera(registry_, true, false, "Edit Camera");
        registry_.emplace<EditorHiddenTag>(editCam);

        // Skybox
        Prefab::CreateSkybox(registry_);

        // View gizmo
        Prefab::CreateGizmo(registry_);

        //// Set collision context
        auto& collisionCtx = registry_.ctx().get<CollisionContext>();
        collisionCtx.layerMtx = &engine.collisionLayerMtx_;
    }

    Window& State::GetWindow()
    {
        return engine_.GetWindow();
    }

    CollisionLayerMatrix& State::GetCollisionLayerMatrix()
    {
        return engine_.collisionLayerMtx_;
    }

    const CharacterInputActions& State::GetCharacterInputActions() const
    {
        return engine_.GetCharacterInputActions();
    }

    void State::SetPlayerInput(Tick tick, ActionSnapshot input, int playerID)
    {
        playerInputs_[playerID].SetData(tick, input);
    }

}
