#ifndef GIVM_DEFINITION_COMMANDS_ADD_CARD_STATUS_HPP
#define GIVM_DEFINITION_COMMANDS_ADD_CARD_STATUS_HPP

#include <cstdint>
#include <string>

#include "../../table.hpp"

namespace givm
{
    struct add_card_status_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const add_card_status_error&)
    {
        return "add_card_status: cannot consume dynamic input in a root program";
    }

    struct add_card_status_input
    {
        card_id card;
        card_status_definition_id definition;
        status_state state{ 1 };
    };

    struct add_card_status
    {
        using error_type = add_card_status_error;
        using input_type = add_card_status_input;
    };
}

#endif
