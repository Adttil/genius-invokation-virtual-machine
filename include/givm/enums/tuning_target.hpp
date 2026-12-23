#ifndef GIVM_ENUMS_TUNING_TARGET_HPP
#define GIVM_ENUMS_TUNING_TARGET_HPP

#include <cstdint>

namespace givm
{
    enum class tuning_target : std::uint8_t
    {
        cryo,
        hydro,
        pyro,
        electro,
        geo,
        dendro,
        anemo,
        omni,
        active_character
    };
}

#endif
