#ifndef MANGO_TICKCLOCK_H
#define MANGO_TICKCLOCK_H

#include <chrono>
#include "Simulation/Tick/TickFwd.h"
#include "Engine/TomatoFwd.h"
#include "Utils/PassKey.h"

namespace tomato
{
    enum class TickPolicy : uint8_t
    {
        Keep,
        Discard
    };

    class TickClock
    {
    public:
        [[nodiscard]] int64_t GetTick() const { return tick_.count(); }

        int GetSimulateNum(TickPolicy policy);

        void AddTick() { ++tick_; }
        void ResetTick(PassKey<Engine>);

    private:
        static constexpr TickDuration DT_{1};
        TickDuration tick_{0};

        std::chrono::nanoseconds adder_{0};
        std::chrono::steady_clock::time_point start_{};
    };
}

#endif //MANGO_TICKCLOCK_H
