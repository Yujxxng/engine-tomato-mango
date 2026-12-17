#ifndef MANGO_INPUT_MESSAGE_H
#define MANGO_INPUT_MESSAGE_H

#include <array>
#include "Simulation/Tick/TickFwd.h"
#include "Network/NetworkFwd.h"
#include "Network/NetTypes.h"
#include "GameNetwork/Rollback/RollbackConfig.h"
#include "Input/ActionSnapshot.h"

namespace tomato
{
    inline constexpr int MAX_INPUTS_PER_MESSAGE{ROLLBACK_WINDOW};

    /**
     * @brief Network message carrying a range of player inputs for rollback simulation
     *
     * 이동/점프/공격 등 의도가 있는 입력(InputAction)만 포함한다.
     *
     * 패킷 손실에 대비하기 위해 다음의 데이터를 묶어서 보낸다.
     * - 송신자가 수신자의 입력을 어디까지 받았는지(ackTick)
     * - 수신자가 아직 확인하지 않은 틱(수신자에게 받았던 ackTick)부터 최신 틱까지의 입력(inputs)
     *
     * [ackTick + 1][startTick][count][pressed, down] * count
     * - ackTick이 -1일 수 있기 때문에 +1 (uint32_t의 최댓값을 maxValue로 이용하기 때문)
     * @note 틱은 64비트를 전부 사용하지 않고 하위 32비트만 사용하고 있음.
     *       (60틱에서 매치가 2년 넘게 이어지지 않는 이상 문제 없기 때문에 후처리는 추가하지 않음)
     */
    struct InputCommand
    {
        void Read(NetBitReader& reader);
        void Write(NetBitWriter& writer) const;

        /// 송신하는 플레이어의 ID
        PlayerId id{0};

        /// 송신 플레이어가 수신 플레이어의 입력을 빠짐없이 받은 마지막 틱 (ack)
        Tick ackTick{-1};

        std::array<ActionSnapshot, MAX_INPUTS_PER_MESSAGE> inputs;
        /// inputs[0]의 틱 (inputs[i]는 startTick + i의 틱)
        Tick startTick{0};
        /// inputs에 담긴 입력 수
        int count{0};
    };
}

#endif // !MANGO_INPUT_MESSAGE_H
