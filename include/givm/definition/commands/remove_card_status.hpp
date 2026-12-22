#ifndef GIVM_DEFINITION_COMMANDS_REMOVE_CARD_STATUS_HPP
#define GIVM_DEFINITION_COMMANDS_REMOVE_CARD_STATUS_HPP

#include <cstdint>
#include <string>

#include "../../table.hpp"

namespace givm
{
    struct remove_card_status_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const remove_card_status_error&)
    {
        return "remove_card_status: cannot consume dynamic input in a root program";
    }

    struct remove_card_status_input
    {
        card_status_id status;
    };

    struct remove_card_status
    {
        using error_type = remove_card_status_error;
        using input_type = remove_card_status_input;
    };
}

#endif
