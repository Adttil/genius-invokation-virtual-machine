#ifndef GIVM_DEFINITION_COMMANDS_SET_SKILL_DEFINITION_HPP
#define GIVM_DEFINITION_COMMANDS_SET_SKILL_DEFINITION_HPP

#include <string>

#include "../../table.hpp"

namespace givm
{
    struct set_skill_definition_error
    {
        enum class reason { dynamic_input_in_root };
        reason cause;
    };

    inline std::string error_string(const set_skill_definition_error&)
    {
        return "set_skill_definition: cannot consume dynamic input in a root program";
    }

    struct set_skill_definition_input
    {
        skill_id skill;
        skill_definition_id definition;
    };

    struct set_skill_definition
    {
        using error_type = set_skill_definition_error;
        using input_type = set_skill_definition_input;
    };
}

#endif
