#ifndef MANGO_ROLLBACK_H
#define MANGO_ROLLBACK_H

#include <glm/vec3.hpp>

namespace tomato
{
    struct RollbackEntityTag{};

    /**
     * @brief 롤백 보정으로 생긴 위치 변화를 화면에서 부드럽게 만들기 위한 컴포넌트
     * @remark 오직 보정을 위한 컴포넌트이므로 롤백하거나 값을 직렬화하여 저장하지 않는다.
     */
    struct RollbackSmoothingComponent
    {
        glm::vec3 offset{0};    // 롤백 직전 화면에 그려졌던 위치 - 재시뮬레이션 후 위치
        glm::vec3 preRenderPosition{0};
    };
}

#endif //MANGO_ROLLBACK_H