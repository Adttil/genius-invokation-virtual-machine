#ifndef GIVM_EXECUTOR_COMMANDS_REMOVE_SUPPORT_HPP
#define GIVM_EXECUTOR_COMMANDS_REMOVE_SUPPORT_HPP

#include "../program_writer.hpp"

#include <vector>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include <algorithm>

#include "../broadcast.hpp"
#include <givm/definition.hpp>
#include <givm/macro_define.hpp>

namespace givm::detail
{


    inline support_id require_support(
        const unrestricted_table& table, player_id player, definition_id<definition_category::support> definition)
    {
        auto supports = table[player].supports();
        const auto target = std::ranges::find_if(supports,
            [&](const auto entity) { return entity.definition_id() == definition; });
        const bool found = target != supports.end();
        GIVM_ASSERT(found);
        [[assume(found)]];
        return (*target).id();
    }

    template<class T, bool Fixed>
    inline support_id read_support_target(const definition_library& library, const unrestricted_table& table,
        execution_context& context, [[maybe_unused]] const char* name)
    {
        if constexpr(Fixed)
        {
            const auto& command = context.instruction_data<1, T>(library);
            const auto player = command.player == relative_player::self
                ? table.state().self_player.get() : other_player(table.state().self_player.get());
#ifndef NDEBUG
            debug_validate_required_entity(table, player, *command.definition, name, "support");
#endif
            context.advance(instruction_extent<1, T>);
            return require_support(table, player, *command.definition);
        }
        else
        {
            const auto support = get<0>(context.stack().top<typename T::input_type>()).support;
            context.stack().pop<typename T::input_type>();
            context.enter_next();
#ifndef NDEBUG
            debug_validate_entity(table, support, name, "support");
#endif
            return support;
        }
    }

    template<bool Fixed>
    inline execution_state prepare_support_removal(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto support = read_support_target<remove_support, Fixed>(library, table, context, "remove_support");
        table[support].erase();
        append_removal_record<this_support_remove>(context, support, support_removed{ support });
        return continue_execution;
    }

    inline void compile(program_writer& writer, const givm::remove_support& command, compile_mode)
    {
        if(command.definition)
        {
            writer.write(execute_fn{ prepare_support_removal<true> });
            writer.write(command);
        }
        else
            writer.write(execute_fn{ prepare_support_removal<false> });
    }
}

namespace givm::detail
{
    template<class T>
    std::vector<typename T::error_type> check_support_target(const T& command,
        const definition_compile_context& context, program_kind kind)
    {
        using reason = typename T::error_type::reason;
        std::vector<typename T::error_type> errors;
        if(not command.definition)
        {
            if(kind != program_kind::response)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.player != relative_player::self && command.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_player, .value = static_cast<std::size_t>(command.player) });
        const auto limit = context.definition_count<definition_category::support>();
        if((*command.definition).value() >= limit)
            errors.push_back({ .cause = reason::invalid_definition, .value = (*command.definition).value(), .limit = limit });
        return errors;
    }

    inline std::vector<remove_support::error_type> check(const remove_support& command,
        const definition_compile_context& context, program_kind kind)
    {
        return check_support_target(command, context, kind);
    }
}

#include <givm/macro_undef.hpp>

namespace givm::detail
{
    template<class TInputTypes>
    constexpr std::size_t input_marker(const remove_support& command) noexcept
    {
        return not command.definition ? TInputTypes::template index_of<remove_support::input_type>() : std::size_t(-1);
    }
}

#endif
