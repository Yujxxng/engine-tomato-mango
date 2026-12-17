#ifndef MANGO_TICKFWD_H
#define MANGO_TICKFWD_H

#include <chrono>
#include <cstdint>
#include "Simulation/SimulationConfig.h"

namespace tomato
{
    // 시뮬레이션 틱 번호 및 틱 수
    // 음수로 오류나 초기화 상태를 표현할 수 있도록 부호 있는 정수를 사용
    // @note 네트워크 패킷에서는 uint32_t로 변환해서 전송 (InputCommand 참고)
    using Tick = int64_t;

    // 틱 단위의 시간 간격 (std::chrono 시간 단위와 변환할 때 사용)
    using TickDuration = std::chrono::duration<Tick, std::ratio<1, FRAME_PER_SECOND>>;

    enum class TickPolicy : uint8_t;
    class TickClock;
}

#endif //MANGO_TICKFWD_H
