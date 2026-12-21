#ifndef GIVM_ENUMS_PLUNGING_STATUS_HPP
#define GIVM_ENUMS_PLUNGING_STATUS_HPP

#include <cstdint>

namespace givm
{
    enum class plunging_status : std::uint8_t
    {
        none,
        eligible,
        consuming,
        consumed
    };
}

#endif
