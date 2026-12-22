#ifndef GIVM_DEFINITION_COMMANDS_SET_CARD_DEFINITION_HPP
#define GIVM_DEFINITION_COMMANDS_SET_CARD_DEFINITION_HPP

#include <string>

#include "../../table.hpp"

namespace givm
{
    struct set_card_definition_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const set_card_definition_error&)
    {
        return "set_card_definition: cannot consume dynamic input in a root program";
    }

    struct set_card_definition_input
    {
        card_id card;
        card_definition_id definition;
    };

    struct set_card_definition
    {
        using error_type = set_card_definition_error;
        using input_type = set_card_definition_input;
    };
}

#endif
