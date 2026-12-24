#ifndef GIVM_EXECUTOR_COMPILE_OPTIONS_HPP
#define GIVM_EXECUTOR_COMPILE_OPTIONS_HPP

#include <cstdint>
#include <span>
#include <string_view>

#include "instruction.hpp"

namespace givm
{
    enum class reaction_ownership : std::uint8_t { opponent_of_target, source };
    enum class simultaneous_defeat_rule : std::uint8_t { both_loss, first_defeated_loses };
    enum class dying_order : std::uint8_t { first_hit, lethal_hit };

    class settlement_view;
    class settlement_writer;
    using settlement_fn = void (*)(settlement_view, settlement_writer&);

    void official_settlement(settlement_view input, settlement_writer& output);
    void unmerged_settlement(settlement_view input, settlement_writer& output);
    void chronological_settlement(settlement_view input, settlement_writer& output);

    struct compile_options
    {
        compile_mode mode;
        std::span<const std::string_view> public_tags{};
        reaction_ownership reaction_owner = reaction_ownership::opponent_of_target;
        settlement_fn settlement = official_settlement;
        simultaneous_defeat_rule simultaneous_defeat = simultaneous_defeat_rule::both_loss;
        dying_order dying = dying_order::first_hit;
    };
}

#endif
