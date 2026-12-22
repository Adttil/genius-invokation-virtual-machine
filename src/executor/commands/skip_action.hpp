#ifndef GIVM_EXECUTOR_COMMANDS_SKIP_ACTION_HPP
#define GIVM_EXECUTOR_COMMANDS_SKIP_ACTION_HPP

#include "../program_writer.hpp"
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include <vector>

#include <givm/definition.hpp>
#include <givm/executor/compile_error.hpp>
#include <givm/executor/executor.hpp>

namespace givm::detail
{
    template<relative_player Player>
    inline execution_state execute_skip_action(
        const definition_library&, unrestricted_table& table, execution_context& context, random_fn&)
    {
        auto player = table.state().self_player.get();
#ifndef NDEBUG
        debug_validate_entity(table, player, "skip_action", "self_player");
#endif
        if constexpr(Player == relative_player::opponent) player = other_player(player);
        table[player].state().skip_action = true;
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const skip_action& command, compile_mode)
    {
        writer.write<execute_fn>(command.player == relative_player::self
            ? execute_skip_action<relative_player::self> : execute_skip_action<relative_player::opponent>);
    }

    inline std::vector<skip_action_error> check(
        const skip_action& command, const definition_compile_context&, program_kind)
    {
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            return { { skip_action_error::reason::invalid_player, static_cast<std::size_t>(command.player) } };
        return {};
    }
}

#endif
