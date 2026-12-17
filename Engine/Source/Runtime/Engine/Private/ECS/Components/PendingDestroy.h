#ifndef MANGO_PENDINGDESTROY_H
#define MANGO_PENDINGDESTROY_H

#include <cstdint>
#include "Simulation/Tick/TickFwd.h"

namespace tomato
{
    struct PendingDestroyComponent
    {
        Tick destroyed;
    };
}

#endif //MANGO_PENDINGDESTROY_H
