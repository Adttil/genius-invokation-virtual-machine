#ifndef GIVM_DEFINITION_COMMANDS_MODIFY_CARD_STATUS_STATE_HPP
#define GIVM_DEFINITION_COMMANDS_MODIFY_CARD_STATUS_STATE_HPP

#include <cstdint>
#include <string>

#include "../../table.hpp"

namespace givm
{
    struct modify_card_status_state_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const modify_card_status_state_error&)
    {
        return "modify_card_status_state: cannot consume dynamic input in a root program";
    }

    struct modify_card_status_state_input
    {
        card_status_id status;
        std::int64_t count;
    };

    struct modify_card_status_state
    {
        using error_type = modify_card_status_state_error;
        using input_type = modify_card_status_state_input;
    };
}

#endif
