#ifndef GIVM_DEFINITION_COMMANDS_SET_CARD_COUNT_HPP
#define GIVM_DEFINITION_COMMANDS_SET_CARD_COUNT_HPP

#include <cstdint>
#include <string>

#include "../../table.hpp"

namespace givm
{
    struct set_card_count_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const set_card_count_error&)
    {
        return "set_card_count: cannot consume dynamic input in a root program";
    }

    struct set_card_count_input
    {
        card_id card;
        std::uint32_t count;
    };

    struct set_card_count
    {
        using error_type = set_card_count_error;
        using input_type = set_card_count_input;
    };
}

#endif
