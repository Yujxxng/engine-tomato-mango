#ifndef MANGO_MOVEMENT_H
#define MANGO_MOVEMENT_H

#include <cstdint>
#include "GameObject/Character/MovementMode.h"

namespace tomato
{
    /**
     * @brief Marks an entity as controlled by a player.
     */
    struct PlayerControlledComponent
    {
        /// State의 PlayerInputTimelines의 인덱스로 사용
        /// NM_Client일 때는 서버가 부여한 PlayerId와 일치해야 한다.
        uint8_t playerIdx{0};
    };

    struct MovementComponent
    {
        int gndStayCnt{0};
        unsigned int jumpCnt{0};

        MovementMode mode{Falling};
        InputControl control{Direct};
    };
}

#endif //MANGO_MOVEMENT_H