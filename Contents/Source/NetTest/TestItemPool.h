#ifndef MANGO_TESTITEMPOOL_H
#define MANGO_TESTITEMPOOL_H

#include <entt/entt.hpp>
#include "Containers/EntityPool.h"

/// 롤백 테스트용 아이템 (캐릭터가 트리거에 닿으면 풀에 반납)
struct TestItemTag {};

struct TestItemPoolTraits
{
    static constexpr uint32_t N = 32;
    static constexpr const char* Name = "Test Item";

    static void Assemble(entt::registry& registry, entt::entity e);
    static void Reset(entt::registry& registry, entt::entity e, const glm::vec3& position);
};

using TestItemPool = tomato::EntityPool<TestItemPoolTraits>;

#endif //MANGO_TESTITEMPOOL_H
