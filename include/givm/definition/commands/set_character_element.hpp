#ifndef GIVM_DEFINITION_COMMANDS_SET_CHARACTER_ELEMENT_HPP
#define GIVM_DEFINITION_COMMANDS_SET_CHARACTER_ELEMENT_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

#include "../../enums/element.hpp"
#include "../character_target.hpp"

namespace givm
{
    struct set_character_element_error
    {
        enum class reason
        {
            dynamic_input_in_root,
            invalid_character_player,
            invalid_character_selection,
            invalid_element
        };

        reason cause;
        std::size_t value{};
    };

    inline std::string error_string(const set_character_element_error& error)
    {
        using reason = set_character_element_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "set_character_element: cannot consume dynamic input in a root program";
        case reason::invalid_character_player:
            return "set_character_element: character.player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_character_selection:
            return "set_character_element: character.selection must be character; got " + std::to_string(error.value);
        case reason::invalid_element:
            return "set_character_element: value must be a declared element value; got " + std::to_string(error.value);
        }
        return {};
    }

    struct set_character_element_input
    {
        character_id character;
        element value;
    };

    struct set_character_element
    {
        using error_type = set_character_element_error;
        using input_type = set_character_element_input;

        relative_character_target character{ {}, std::numeric_limits<std::int32_t>::max() };
        element value = element::none;
    };
}

#endif
