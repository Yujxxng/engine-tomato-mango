#ifndef MANGO_ROLLBACKSMOOTHINGSYSTEM_H
#define MANGO_ROLLBACKSMOOTHINGSYSTEM_H

#include <chrono>
#include <entt/fwd.hpp>
#include <glm/mat4x4.hpp>
#include "ECS/Systems/System.h"
#include "ECS/Forward/PhysCompFwd.h"

namespace tomato
{
    /**
     * @brief 롤백으로 인한 위치 변동을 부드럽게 보이도록 보정하는 시스템
     *
     * TransformComponent의 시뮬레이션 결과는 수정하지 않으며, 렌더링에서만 오프셋을 더한다.
     * RenderSmoothingComponent::offset을 매 프레임 0으로 줄인다.
     */
    class RollbackSmoothingSystem : public System
    {
    public:
        RollbackSmoothingSystem();

        void Update(SimContext& simCtx) override;

        static void CaptureRenderPositions(entt::registry& reg);
        static void ComputeCorrectionOffsets(entt::registry& reg);

        static glm::mat4 GetSmoothedModelMatrix(const entt::registry& reg, entt::entity e, const TransformComponent& trf);

    private:
        std::chrono::steady_clock::time_point lastTP_{};
    };
}

#endif //MANGO_ROLLBACKSMOOTHINGSYSTEM_H