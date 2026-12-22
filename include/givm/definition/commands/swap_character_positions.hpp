#ifndef GIVM_DEFINITION_COMMANDS_SWAP_CHARACTER_POSITIONS_HPP
#define GIVM_DEFINITION_COMMANDS_SWAP_CHARACTER_POSITIONS_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

#include "../character_target.hpp"

namespace givm
{
    struct swap_character_positions_error
    {
        enum class reason
        {
            dynamic_input_in_root,
            invalid_first_player,
            invalid_first_selection,
            invalid_second_player,
            invalid_second_selection,
            different_players
        };

        reason cause;
        std::size_t value{};
    };

    inline std::string error_string(const swap_character_positions_error& error)
    {
        using reason = swap_character_positions_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "swap_character_positions: cannot consume dynamic input in a root program";
        case reason::invalid_first_player:
            return "swap_character_positions: first.player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_first_selection:
            return "swap_character_positions: first.selection must be character; got " + std::to_string(error.value);
        case reason::invalid_second_player:
            return "swap_character_positions: second.player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_second_selection:
            return "swap_character_positions: second.selection must be character; got " + std::to_string(error.value);
        case reason::different_players:
            return "swap_character_positions: both characters must belong to the same player";
        }
        return {};
    }

    struct swap_character_positions_input
    {
        character_id first;
        character_id second;
    };

    struct swap_character_positions
    {
        using error_type = swap_character_positions_error;
        using input_type = swap_character_positions_input;

        relative_character_target first{};
        relative_character_target second{ {}, std::numeric_limits<std::int32_t>::max() };
    };
}

#endif
