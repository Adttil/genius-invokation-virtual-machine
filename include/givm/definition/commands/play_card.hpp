#ifndef GIVM_DEFINITION_COMMANDS_PLAY_CARD_HPP
#define GIVM_DEFINITION_COMMANDS_PLAY_CARD_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>

#include "../../table.hpp"
#include "../../enums/relative_player.hpp"
#include "../events.hpp"

namespace givm
{
    struct play_card_error
    {
        enum class reason
        {
            dynamic_input_in_root,
            invalid_player,
            invalid_definition
        };

        reason cause;
        std::uint64_t value{};
        std::size_t limit{};
    };

    inline std::string error_string(const play_card_error& error)
    {
        using reason = play_card_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "play_card: cannot consume dynamic input in a root program";
        case reason::invalid_player:
            return "play_card: player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_definition:
            return "play_card: definition ID " + std::to_string(error.value) + " is outside card_definition definitions [0, " + std::to_string(error.limit) + ")";
        }
        return {};
    }

    struct play_card_input
    {
        hand_card_id card;
        std::optional<action_targets> targets{};
    };

    struct play_card
    {
        using error_type = play_card_error;

        using input_type = play_card_input;

        relative_player player = relative_player::self;
        optional_card_definition_id definition{};
    };
}

#endif
