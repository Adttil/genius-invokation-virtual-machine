#ifndef GIVM_DEFINITION_COMMANDS_SET_SUPPORT_DEFINITION_HPP
#define GIVM_DEFINITION_COMMANDS_SET_SUPPORT_DEFINITION_HPP

#include <string>

#include "../../table.hpp"

namespace givm
{
    struct set_support_definition_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const set_support_definition_error&)
    {
        return "set_support_definition: cannot consume dynamic input in a root program";
    }

    struct set_support_definition_input
    {
        support_id support;
        support_definition_id definition;
    };

    struct set_support_definition
    {
        using error_type = set_support_definition_error;
        using input_type = set_support_definition_input;
    };
}

#endif
