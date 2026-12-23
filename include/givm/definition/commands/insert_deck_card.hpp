#ifndef GIVM_DEFINITION_COMMANDS_INSERT_DECK_CARD_HPP
#define GIVM_DEFINITION_COMMANDS_INSERT_DECK_CARD_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string>
#include <tuple>

#include "../../table.hpp"
#include "../../utils/stack.hpp"

namespace givm
{
    struct insert_deck_card_error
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

    inline std::string error_string(const insert_deck_card_error& error)
    {
        using reason = insert_deck_card_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "insert_deck_card: cannot consume dynamic input in a root program";
        case reason::invalid_player:
            return "insert_deck_card: player must be player 0 or 1; got " + std::to_string(error.value);
        case reason::invalid_definition:
            return "insert_deck_card: definition ID " + std::to_string(error.value) + " is outside card_definition definitions [0, " + std::to_string(error.limit) + ")";
        }
        return {};
    }

    inline constexpr std::int32_t random_deck_position = std::numeric_limits<std::int32_t>::min();

    struct deck_card_insertion
    {
        card_definition_id definition;
        std::int32_t position = -1;
    };

    struct insert_deck_card_input
    {
        player_id player;
        std::span<const deck_card_insertion> cards;
    };

    struct insert_deck_card
    {
        using error_type = insert_deck_card_error;
        using input_type = insert_deck_card_input;

        player_id player{};
        optional_card_definition_id definition{};
        std::int32_t position = -1;
    };
}

namespace givm::detail
{
    inline auto command_input_members(const insert_deck_card_input& input) noexcept
    {
        return std::tuple{ dynamic_array<deck_card_insertion>(input.cards), input.player };
    }
}

#endif
