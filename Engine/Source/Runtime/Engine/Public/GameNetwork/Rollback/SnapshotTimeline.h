#ifndef MANGO_SNAPSHOTTIMELINE_H
#define MANGO_SNAPSHOTTIMELINE_H

#include <entt/entt.hpp>
#include <vector>
#include <array>
#include "Containers/Timeline.h"
#include "Containers/EntityPool.h"
#include "GameNetwork/Rollback/RollbackConfig.h"
#include "ECS/Components/Rollback.h"
#include "ECS/Components/Transform.h"
#include "ECS/Components/Collision.h"
#include "ECS/Components/ActiveTag.h"
#include "ECS/Components/Hierarchy.h"
#include "ECS/SystemFramework/SystemUpdateContexts.h"
#include "Utils/Logger.h"

namespace tomato
{
    class SnapshotTimelineBase
    {
    public:
        virtual ~SnapshotTimelineBase() = default;

        virtual void Rollback(entt::registry&, int64_t tick) = 0;
        virtual void Capture(entt::registry&, int64_t tick) = 0;
    };

    template<typename Component>
    class SnapshotTimeline : public SnapshotTimelineBase
    {
    public:
        void Rollback(entt::registry& reg, int64_t tick) override
        {
            const int64_t storedTick = data_[tick].tick;
            if (storedTick != tick)
            {
                TMT_WARN << "Rollback tick mismatch (requested: " << tick << ", stored: " << storedTick << ")";
                return;
            }

            for (auto& [e, component] : data_[tick].data)
            {
                if (reg.all_of<Component>(e))
                    reg.get<Component>(e) = component;
                else
                    reg.emplace<Component>(e, component);
            }
        }

        void Capture(entt::registry& reg, int64_t tick) override
        {
            auto& slice = data_[tick];

            slice.tick = tick;

            auto view = reg.view<Component, RollbackEntityTag>();
            slice.data.clear();
            slice.data.reserve(view.size_hint());

            for (auto [e, component] : view.each())
                slice.data.emplace_back(e, component);
        }

    private:
        struct TimelineSlice
        {
            int64_t tick;
            std::vector<std::pair<entt::entity, Component>> data;
        };

        Timeline<TimelineSlice> data_;
    };

    // Transform component
    template<>
    inline void SnapshotTimeline<TransformComponent>::Capture(entt::registry& reg, int64_t tick)
    {
        auto& slice = data_[tick];

        slice.tick = tick;

        auto view = reg.view<TransformComponent, RollbackEntityTag>();
        slice.data.clear();
        slice.data.reserve(view.size_hint());

        for (const auto& [e, component] : view.each())
        {
            slice.data.emplace_back(e, component);
            slice.data.back().second.MarkDirty();
        }
    }

    // Collider component
    template<>
    inline void SnapshotTimeline<ColliderComponent>::Capture(entt::registry& reg, int64_t tick)
    {
        auto& slice = data_[tick];

        slice.tick = tick;

        auto view = reg.view<ColliderComponent, RollbackEntityTag>();
        slice.data.clear();
        slice.data.reserve(view.size_hint());

        for (const auto& [e, component] : view.each())
        {
            slice.data.emplace_back(e, component);
            slice.data.back().second.aabbDirty = true;
        }
    }

    // *--------------- Active tag
    /**
     * @brief Snapshot of ActiveTag presence for rollback entities and their descendants.
     */
    template<>
    class SnapshotTimeline<ActiveTag> : public SnapshotTimelineBase
    {
    public:
        void Rollback(entt::registry& reg, int64_t tick) override
        {
            const auto& slice = data_[tick];
            if (slice.tick != tick)
            {
                TMT_WARN << "Rollback tick mismatch (requested: " << tick << ", stored: " << slice.tick;
                return;
            }

            // ActiveTag를 뗄 때 하위 계층의 엔티티까지 전부 제거하기 때문에 remove, emplace 따로 순회
            for (const auto& [e, active] : slice.states)
            {
                if (!active && reg.valid(e))
                    reg.remove<ActiveTag>(e);
            }

            for (const auto& [e, active] : slice.states)
            {
                if (active && reg.valid(e) && !reg.all_of<ActiveTag>(e))
                    reg.emplace<ActiveTag>(e);
            }
        }

        void Capture(entt::registry& reg, int64_t tick) override
        {
            auto& slice = data_[tick];
            slice.tick = tick;
            slice.states.clear();

            for (auto e : reg.view<RollbackEntityTag>())
                CaptureHierarchyActiveStates(reg, e, slice.states);
        }

    private:
        struct TimelineSlice
        {
            int64_t tick{-1};
            std::vector<std::pair<entt::entity, bool>> states;
        };

        static void CaptureHierarchyActiveStates(entt::registry& reg, entt::entity e,
            std::vector<std::pair<entt::entity, bool>>& out)
        {
            out.emplace_back(e, reg.all_of<ActiveTag>(e));

            if (const auto* hierarchy = reg.try_get<HierarchyComponent>(e))
            {
                for (entt::entity child : hierarchy->children)
                    CaptureHierarchyActiveStates(reg, child, out);
            }
        }

        Timeline<TimelineSlice> data_;
    };
    // ---------------* Active tag

    // *--------------- Collision context
    template<>
    class SnapshotTimeline<CollisionContext> : public SnapshotTimelineBase
    {
    public:
        void Rollback(entt::registry& reg, int64_t tick) override
        {
            const int64_t storedTick = data_[tick].tick;
            if (storedTick != tick)
            {
                TMT_WARN << "Rollback tick mismatch (requested: " << tick << ", stored: " << storedTick << ")";
                return;
            }

            auto& contactPairs = reg.ctx().get<CollisionContext>().cacheMap;
            // TMT_INFO << "     Restore collision pair " << collisionPairs.size() << " -> " << data_[tick].data.size();
            contactPairs.clear();

            for (auto& pb : data_[tick].data)
                contactPairs[pb.first] = pb.second;
        }

        void Capture(entt::registry& reg, int64_t tick) override
        {
            auto& slice = data_[tick];

            slice.tick = tick;
            slice.data.clear();

            auto& contactPairs = reg.ctx().get<CollisionContext>().cacheMap;
            slice.data.reserve(contactPairs.size());
            // TMT_INFO << "     Back up collision pair size: " << collisionPairs.size();
            for (auto it = contactPairs.begin(); it != contactPairs.end(); ++it)
                slice.data.emplace_back(*it);
        }

    private:
        struct TimelineSlice
        {
            int64_t tick;
            std::vector<std::pair<ContactPair, ContactCache>> data;
        };

        Timeline<TimelineSlice> data_;
    };
    // ---------------* Collision context

    // *--------------- Entity pool
    template<EntityPoolTraits Traits>
    class SnapshotTimeline<EntityPool<Traits>> : public SnapshotTimelineBase
    {
    public:
        void Rollback(entt::registry& reg, int64_t tick) override
        {
            const int64_t storedTick = data_[tick].tick;
            if (storedTick != tick)
            {
                TMT_WARN << "Rollback tick mismatch (requested: " << tick << ", stored: " << storedTick << ")";
                return;
            }
            
            auto* pool = reg.ctx().find<EntityPool<Traits>>();
            if (!pool)
            {
                TMT_ERR << "This entity pool is not found in the registry context.";
                return;
            }

            auto& slice = data_[tick];
            pool->entries_ = slice.entries;
            pool->freeIndices_ = slice.freeIndices;
            pool->freeEntityCount_ = slice.freeEntityCount;
        }

        void Capture(entt::registry& reg, int64_t tick) override
        {
            auto* pool = reg.ctx().find<EntityPool<Traits>>();
            if (!pool)
            {
                TMT_ERR << "This entity pool is not found in the registry context.";
                return;
            }

            auto& slice = data_[tick];
            slice.tick = tick;
            slice.entries = pool->entries_;
            slice.freeIndices = pool->freeIndices_;
            slice.freeEntityCount = pool->freeEntityCount_;
        }

    private:
        struct TimelineSlice
        {
            int64_t tick;
            std::array<_entityPoolDetail::Entry, Traits::N> entries;
            std::array<uint32_t, Traits::N> freeIndices;
            uint32_t freeEntityCount;
        };

        Timeline<TimelineSlice> data_;
    };
    // ---------------* Entity pool
}

#endif //MANGO_SNAPSHOTTIMELINE_H