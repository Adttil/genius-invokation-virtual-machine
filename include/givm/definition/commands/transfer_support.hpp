#ifndef GIVM_DEFINITION_COMMANDS_TRANSFER_SUPPORT_HPP
#define GIVM_DEFINITION_COMMANDS_TRANSFER_SUPPORT_HPP

#include <cstddef>
#include <cstdint>
#include <string>

#include "../../table.hpp"
#include "../../enums/relative_player.hpp"

namespace givm
{
    struct transfer_support_error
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

    inline std::string error_string(const transfer_support_error& error)
    {
        using reason = transfer_support_error::reason;
        switch(error.cause)
        {
        case reason::dynamic_input_in_root:
            return "transfer_support: cannot consume dynamic input in a root program";
        case reason::invalid_player:
            return "transfer_support: player must be self or opponent; got " + std::to_string(error.value);
        case reason::invalid_definition:
            return "transfer_support: definition ID " + std::to_string(error.value) + " is outside support_view definitions [0, " + std::to_string(error.limit) + ")";
        }
        return {};
    }

    struct transfer_support_input
    {
        support_id support;
    };

    struct transfer_support
    {
        using error_type = transfer_support_error;
        using input_type = transfer_support_input;

        relative_player player = relative_player::self;
        optional_support_definition_id definition{};
    };
}

#endif
