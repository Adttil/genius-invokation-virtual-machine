#ifndef GIVM_DEFINITION_COMMANDS_SET_CARD_STATUS_STATE_HPP
#define GIVM_DEFINITION_COMMANDS_SET_CARD_STATUS_STATE_HPP

#include <cstdint>
#include <string>

#include "../../table.hpp"

namespace givm
{
    struct set_card_status_state_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const set_card_status_state_error&)
    {
        return "set_card_status_state: cannot consume dynamic input in a root program";
    }

    struct set_card_status_state_input
    {
        card_status_id status;
        status_state state;
    };

    struct set_card_status_state
    {
        using error_type = set_card_status_state_error;
        using input_type = set_card_status_state_input;
    };
}

#endif
