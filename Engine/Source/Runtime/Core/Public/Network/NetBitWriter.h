#ifndef TOMATO_NETBITWRITER_H
#define TOMATO_NETBITWRITER_H

#include <cstdint>
#include <concepts>
#include "Network/NetTypes.h"
#include "Network/NetSerializableInt.h"

namespace tomato
{
    /**
     * @brief Bit-level writer for network message serialization.
     *
     * @see Core/Network/NetBitReader.h
     */
    class NetBitWriter
    {
    public:
        /**
         * @param out Pointer of raw byte buffer to be sent to the network.
         * @param byteSize Size of the valid data in bytes. Must not exceed MAX_PACKET_SIZE
         */
        NetBitWriter(uint8_t* out, int16_t byteSize);

        /**
         * @param out Pointer of raw byte buffer to be sent to the network.
         */
        explicit NetBitWriter(RawBuffer* out)
            : buffer_(out->data()), byteNum_(MAX_PACKET_SIZE), bitPos_(0) {}

        /**
         * @brief Writes an integer value with the range [0, maxValue) to buffer.
         * @tparam T Unsigned integer (uint8_t/uint16_t/uint32_t)
         * @param inValue Input variable to encode.
         * @param maxValue Exclusive upper bound of the value range.
         *
         * [0, maxValue) 범위 내의 inValue 직렬화를 수행한다.
         *
         * @note inValue \< maxValue
         */
        template<typename T>
        requires NetSerializableInt<T>
        void WriteInt(const T inValue, int64_t maxValue)
        {
            SerializeInt(inValue, maxValue);
        }

        int16_t GetByteSize() const {
            if (bitPos_ < 0)
                return 0;
            return (bitPos_ + 7) / 8;
        }

    private:
        void SerializeInt(int64_t value, int64_t maxValue);

        uint8_t* buffer_{ nullptr };
        int16_t byteNum_;
        int16_t bitPos_{ -1 };
    };
}

#endif //TOMATO_NETBITWRITER_H