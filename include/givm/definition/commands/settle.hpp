#ifndef GIVM_DEFINITION_COMMANDS_SETTLE_HPP
#define GIVM_DEFINITION_COMMANDS_SETTLE_HPP

#include <cstdint>
#include <string>

namespace givm
{
    enum class damage_summary_scope : std::uint8_t { settlement, segment };

    struct settle_error
    {
        damage_summary_scope value;
    };

    inline std::string error_string(const settle_error&)
    {
        return "settle: damage must be settlement or segment";
    }

    struct settle
    {
        using error_type = settle_error;

        damage_summary_scope damage = damage_summary_scope::settlement;
    };
}

#endif
