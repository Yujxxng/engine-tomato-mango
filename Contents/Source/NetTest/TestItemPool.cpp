#include "NetTest/TestItemPool.h"
#include "ECS/Components/Collision.h"
#include "ECS/Components/Render.h"
#include "ECS/Components/Transform.h"

using namespace tomato;

void TestItemPoolTraits::Assemble(entt::registry& registry, const entt::entity e)
{
    registry.get<TransformComponent>(e).SetScale(0.4f, 0.4f, 0.4f);

    registry.emplace<RenderComponent>(e).color = {1.f, 0.85f, 0.1f, 1.f};
    registry.emplace<ColliderComponent>(e, true);   // 트리거 콜라이더 루트에 직접 부착
    registry.emplace<TestItemTag>(e);
}

void TestItemPoolTraits::Reset(entt::registry& registry, const entt::entity e, const glm::vec3& position)
{
    registry.get<TransformComponent>(e).SetPosition(position);
    registry.get<ColliderComponent>(e).aabbDirty = true;    // AABB 갱신 위함
}