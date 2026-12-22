#ifndef GIVM_DEFINITION_COMMANDS_CONVERT_DICE_HPP
#define GIVM_DEFINITION_COMMANDS_CONVERT_DICE_HPP

#include <cstddef>
#include <string>

#include "../../enums/elemental_dice.hpp"
#include "../../enums/relative_player.hpp"
#include "../../table/entity_id.hpp"

namespace givm
{
    struct convert_dice_error
    {
        enum class reason
        {
            dynamic_input_in_root,
            invalid_player,
            invalid_target,
            too_many_dice
        };

        reason cause;
        std::size_t value{};
    };

    inline std::string error_string(const convert_dice_error& error)
    {
        using reason = convert_dice_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "convert_dice: cannot consume dynamic input in a root program";
        case reason::invalid_player:
            return "convert_dice: player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_target:
            return "convert_dice: invalid target dice type " + std::to_string(error.value);
        case reason::too_many_dice:
            return "convert_dice: cannot convert " + std::to_string(error.value) + " dice to one type";
        }
        return {};
    }

    struct convert_dice_input
    {
        player_id player;
        dice_counts dice;
        elemental_dice target = elemental_dice::omni;
    };

    struct convert_dice
    {
        using error_type = convert_dice_error;
        using input_type = convert_dice_input;

        relative_player player = static_cast<relative_player>(-1);
        dice_counts dice{};
        elemental_dice target = elemental_dice::omni;
    };
}

#endif
