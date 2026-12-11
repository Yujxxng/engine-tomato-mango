#ifndef MANGO_NETSERIALIZABLEINT_H
#define MANGO_NETSERIALIZABLEINT_H

#include <concepts>

namespace tomato
{
    template<typename T>
    concept NetSerializableInt = std::unsigned_integral<T> && !std::same_as<T, bool>;
    // bool은 uint8_t로 캐스팅
}

#endif //MANGO_NETSERIALIZABLEINT_H
