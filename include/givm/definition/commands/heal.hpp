#ifndef GIVM_DEFINITION_COMMANDS_HEAL_HPP
#define GIVM_DEFINITION_COMMANDS_HEAL_HPP

#include <cstddef>
#include <cstdint>
#include <limits>
#include <span>
#include <string>
#include <tuple>

#include "../events.hpp"
#include "../../utils/stack.hpp"

namespace givm
{
    struct heal_error
    {
        enum class reason
        {
            dynamic_input_in_root,
            invalid_source_player,
            invalid_source_selection,
            invalid_target_player,
            invalid_target_selection,
            invalid_kind
        };

        reason cause;
        std::size_t value{};
    };

    inline std::string error_string(const heal_error& error)
    {
        using reason = heal_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "heal: cannot consume dynamic input in a root program";
        case reason::invalid_source_player:
            return "heal: source.player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_source_selection:
            return "heal: source.selection must be character; got " + std::to_string(error.value);
        case reason::invalid_target_player:
            return "heal: target.player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_target_selection:
            return "heal: target.selection must be character, others or all; got " + std::to_string(error.value);
        case reason::invalid_kind:
            return "heal: invalid healing kind " + std::to_string(error.value);
        }
        return {};
    }

    struct heal_input
    {
        struct item
        {
            effect_source_id source;
            character_target target;
            std::uint32_t value;
            healing_kind kind = healing_kind::normal;
        };

        std::span<const item> healings;
    };

    struct heal
    {
        using error_type = heal_error;

        using input_type = heal_input;

        relative_character_target source{};
        relative_character_target target{ {}, std::numeric_limits<std::int32_t>::max() };
        std::uint32_t value{};
        healing_kind kind = healing_kind::normal;
    };
}

namespace givm::detail
{
    inline auto command_input_members(const heal_input& input) noexcept
    {
        return std::tuple{ dynamic_array<heal_input::item>(input.healings) };
    }
}

#endif
