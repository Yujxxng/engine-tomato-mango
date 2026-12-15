#include "WaveColliderPool.h"
#include <entt/entt.hpp>

#include "ECS/Components/Nametag.h"
#include "ECS/Components/Collision.h"
#include "ECS/Components/Transform.h"
#include "ECS/Components/Render.h"
#include "ECS/Components/Target.h"
#include "ECS/Components/Visibility.h"
#include "ECS/Components/Hierarchy.h"
#include "ECS/Components/EditorTag.h"
#include "WaveComponent.h"
#include "ECS/Entity/Entity.h"
#include "Prefab/Prefab.h"

#include "Resource/AssetRegistry.h"
#include "Resource/Render/Mesh.h"
#include "Resource/Render/Shader.h"
#include "Resource/Render/Texture.h"

using namespace tomato;

void WaveColliderPoolTraits::Assemble(entt::registry& registry_, entt::entity e)
{
    auto& trfPt = registry_.get<TransformComponent>(e);
    trfPt.SetPosition(glm::vec3{ 100.f, 100.f, 100.f }); //@TODO : set life time
    trfPt.SetScale(glm::vec3{ 0.1f, 0.1f, 0.1f });

    registry_.emplace<TargetComponent>(e);
    auto& renderPt = registry_.emplace<RenderComponent>(e,
        glm::vec4{ 0.8f, 0.f, 0.8f, 1.f },
        GetAssetID(Mesh::GetPrimitiveName(Mesh::Primitive::Plain)),
        GetAssetID(Shader::PrimitiveName),
        GetAssetID(Texture::PrimitiveName));

//    registry_.emplace<EditorHiddenTag>(e);
//    registry_.emplace<NoSaveTag>(e);

    registry_.emplace<ColliderComponent>(e, true);
    registry_.emplace<WaveColliderComponent>(e);
    registry_.emplace<WaveColliderTag>(e);
}

void WaveColliderPoolTraits::Reset(entt::registry& registry_, entt::entity e, entt::entity wave, entt::entity target)
{
    auto& targetComp = registry_.get<TargetComponent>(e);
    targetComp.targetEntity = target;

    auto& waveCollider = registry_.get<WaveColliderComponent>(e).wave = wave;
    auto& transformComp = registry_.get<TransformComponent>(e);
    auto& waveComp = registry_.get<WaveComponent>(wave);
    transformComp.SetPosition(waveComp.origin);
    
    // Set ColliderLayer
    entt::entity ownerColObj = registry_.get<HierarchyComponent>(waveComp.owner).children[0];
	auto& colp = registry_.get<ColliderComponent>(ownerColObj);
    auto& myColp = registry_.get<ColliderComponent>(e);
    myColp.layer = colp.layer;

    auto& visibility = registry_.get<VisibilityComponent>(e);
    visibility.visible = true;
}

bool WaveColliderPoolTraits::Deactivate(entt::registry& registry_, entt::entity e)
{
    auto& visibility = registry_.get<VisibilityComponent>(e);
    visibility.visible = false;

    return true;
}
