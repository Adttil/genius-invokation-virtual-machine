#ifndef GIVM_EXECUTOR_COMMANDS_SELECT_ACTIVE_CHARACTER_BOTH_HPP
#define GIVM_EXECUTOR_COMMANDS_SELECT_ACTIVE_CHARACTER_BOTH_HPP

#include "../program_writer.hpp"

#include <vector>

#include <givm/executor/executor.hpp>
#include <givm/definition.hpp>

#include <cstddef>

#include "../broadcast.hpp"

#include <givm/macro_define.hpp>

namespace givm::detail
{
    inline execution_state prepare_initial_character_selection(
        const definition_library&, unrestricted_table&,
        execution_context& context, random_fn&
    )
    {
        context.stack().push(std::size_t{ 0 }, character_id{});
        return context.yield_next(execution_state::initial_active_character_selection);
    }

    inline execution_state accept_first_character_selection(
        const definition_library&, unrestricted_table&,
        execution_context& context, random_fn&
    )
    {
        return context.yield_next(other_player(get<1>(context.stack().top<std::size_t, character_id>()).player_id()) == player_id{ 0 }
            ? execution_state::remaining_active_character_selection0 : execution_state::remaining_active_character_selection1);
    }

    inline execution_state prepare_initial_character_broadcasts(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&
    )
    {
        const auto input = context.stack().top<std::size_t, character_id>();
        const auto first = get<1>(input);
        const character_id second{ other_player(first.player_id()), static_cast<std::uint32_t>(get<0>(input)) };
        const auto player0 = first.player_id() == player_id{ 0 } ? first : second;
        const auto player1 = first.player_id() == player_id{ 0 } ? second : first;
        context.stack().pop<std::size_t, character_id>();

        append_event_record(context, active_character_changed{ player0 });
        append_event_record(context, active_character_changed{ player1 });
        return context.enter_next();
    }

    template<bool Observed>
    inline execution_state apply_initial_character_selections(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random
    )
    {
        const auto input = context.stack().top<std::size_t, character_id>();
        const auto first = get<1>(input);
        const character_id second{ other_player(first.player_id()), static_cast<std::uint32_t>(get<0>(input)) };
        const auto player0 = first.player_id() == player_id{ 0 } ? first : second;
        const auto player1 = first.player_id() == player_id{ 0 } ? second : first;
        GIVM_ASSERT(static_cast<bool>(table[player0]));
        GIVM_ASSERT(static_cast<bool>(table[player1]));
        table[player_id{ 0 }].state().active_character = player0;
        table[player_id{ 1 }].state().active_character = player1;
        table[player_id{ 0 }].state().plunging = plunging_status::eligible;
        table[player_id{ 1 }].state().plunging = plunging_status::eligible;

        if constexpr(Observed)
        {
            return context.yield_next(execution_state::initial_active_characters_selected);
        }
        else
        {
            return prepare_initial_character_broadcasts(library, table, context, random);
        }
    }

    inline void compile(program_writer& writer, const givm::select_active_character_both&, compile_mode mode)
    {
        writer.write(execute_fn{ &prepare_initial_character_selection });
        writer.write(execute_fn{ &accept_first_character_selection });
        if(mode == compile_mode::observed)
        {
            writer.write(execute_fn{ &apply_initial_character_selections<true> });
            writer.write(execute_fn{ &prepare_initial_character_broadcasts });
        }
        else
        {
            writer.write(execute_fn{ &apply_initial_character_selections<false> });
        }
    }
}

namespace givm::detail
{
    inline std::vector<select_active_character_both::error_type> check(const select_active_character_both&,
        const definition_compile_context&, program_kind)
    {
        return {};
    }
}

#include <givm/macro_undef.hpp>
#endif
