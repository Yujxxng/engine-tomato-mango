#include <limits>

#include "GameNetwork/Message/InputMessage.h"

#include "Network/NetBitReader.h"
#include "Network/NetBitWriter.h"

#include "ECS/SystemFramework/SystemUpdateContexts.h"

namespace tomato
{
    void InputCommand::Read(NetBitReader& reader)
    {
        constexpr int64_t uint32Max = std::numeric_limits<uint32_t>::max();

        uint32_t ackNext = 0;
        reader.ReadInt(ackNext, uint32Max);
        ackTick = static_cast<Tick>(ackNext) - 1;  // +1 해서 전송되었기 때문에 -1로 복구

        uint32_t start = 0;
        reader.ReadInt(start, uint32Max);
        startTick = start;

        uint32_t cnt = 0;
        reader.ReadInt(cnt, MAX_INPUTS_PER_MESSAGE + 1);
        count = std::min(static_cast<int>(cnt), MAX_INPUTS_PER_MESSAGE);

        for (int i = 0; i < count; ++i)
        {
            ActionSnapshot& input = inputs[i];
            input.tick = startTick + i;

            uint32_t value = 0;
            reader.ReadInt(value, uint32Max);
            input.pressed = static_cast<InputAction>(value);
            reader.ReadInt(value, uint32Max);
            input.down = static_cast<InputAction>(value);
        }
    }

    void InputCommand::Write(NetBitWriter& writer) const
    {
        constexpr int64_t uint32Max = std::numeric_limits<uint32_t>::max();

        writer.WriteInt(static_cast<uint32_t>(ackTick + 1), uint32Max);
        writer.WriteInt(static_cast<uint32_t>(startTick), uint32Max);
        writer.WriteInt(static_cast<uint32_t>(count), MAX_INPUTS_PER_MESSAGE + 1);
        for (int i = 0; i < count; ++i)
        {
            writer.WriteInt(static_cast<uint32_t>(inputs[i].pressed), uint32Max);
            writer.WriteInt(static_cast<uint32_t>(inputs[i].down), uint32Max);
        }
    }
}
