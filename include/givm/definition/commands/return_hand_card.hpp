#ifndef GIVM_DEFINITION_COMMANDS_RETURN_HAND_CARD_HPP
#define GIVM_DEFINITION_COMMANDS_RETURN_HAND_CARD_HPP

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <tuple>

#include "../../table.hpp"
#include "../../enums/relative_player.hpp"
#include "../../utils/stack.hpp"

namespace givm
{
    struct return_hand_card_error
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

    inline std::string error_string(const return_hand_card_error& error)
    {
        using reason = return_hand_card_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "return_hand_card: cannot consume dynamic input in a root program";
        case reason::invalid_player:
            return "return_hand_card: player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_definition:
            return "return_hand_card: definition ID " + std::to_string(error.value) + " is outside card_definition definitions [0, " + std::to_string(error.limit) + ")";
        }
        return {};
    }

    struct return_hand_card_input
    {
        std::span<const hand_card_id> cards;
        std::optional<std::int32_t> position = -1;
    };

    struct return_hand_card
    {
        using error_type = return_hand_card_error;

        using input_type = return_hand_card_input;

        relative_player player = relative_player::self;
        optional_card_definition_id definition{};
        std::optional<std::int32_t> position = -1;
    };
}

namespace givm::detail
{
    inline auto command_input_members(const return_hand_card_input& input) noexcept
    {
        return std::tuple{ dynamic_array<hand_card_id>(input.cards), input.position };
    }
}

#endif
