#include "ECS/Systems/GarbageEntityCollectionSystem.h"
#include "ECS/Components/PendingDestroy.h"
#include "ECS/Entity/Entity.h"
#include "ECS/SystemFramework/SystemUpdateContexts.h"
#include "GameNetwork/Rollback/RollbackConfig.h"

namespace tomato
{
    void GarbageEntityCollectionSystem::Update(SimContext &simCtx)
    {
        auto& registry = simCtx.state->GetRegistry();
        auto view = registry.view<PendingDestroyComponent>();
        for (auto [e, destroy] : view.each())
        {
            // 에디터에서 RunMode를 바꾸면 틱이 0으로 초기화되어 음수가 될 수 있음 (이 경우 바로 제거)
            const Tick elapsed = simCtx.tick - destroy.destroyed;
            if (elapsed < 0 || elapsed > ROLLBACK_WINDOW)
                registry.destroy(e);
        }
    }
}
