#ifndef GIVM_EXECUTOR_COMMANDS_SELECT_HPP
#define GIVM_EXECUTOR_COMMANDS_SELECT_HPP

#include <givm/executor/views/selection.hpp>
#include "../settlement.hpp"
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

namespace givm::detail
{
    struct selection_record
    {
        mixed_record_header header;
        player_id player;
        effect_source_id source;
        action_targets targets;
        std::size_t count;
        // Followed by count routine calls in display order.
    };

    inline execution_state accept_selection(const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn& random)
    {
        const auto window = get<0>(context.stack().top<selection_window>());
        context.stack().pop<selection_window>();
        const auto offset = get<0>(context.stack().top<settlement_progress>()).current;
        const auto record = read_record<selection_record>(context, offset);
        const auto call = window.options(context)[window.selection];
        return queued_single_response<this_routine_call, player_id, false>::start(library, table, context, random,
            this_routine_call{ call, record.source, record.targets }, record.player,
            settlement_driver::continue_records, context.position() + sizeof(execute_fn));
    }

    inline std::optional<execution_state> request_selection(const definition_library&, unrestricted_table&,
        execution_context& context, random_fn&)
    {
        const auto offset = get<0>(context.stack().top<settlement_progress>()).current;
        const auto record = read_record<selection_record>(context, offset);
        context.stack().push(selection_window{ offset + record_extent(sizeof(selection_record)), record.count });
        context.stack().push(notification_continuation{ accept_selection, context.position() });
        return context.yield(record.player == player_id{ 0 } ? execution_state::selection0 : execution_state::selection1);
    }

    inline execution_state execute_select(const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto [options, player, source, targets] =
            context.stack().top<routine_call[], player_id, effect_source_id, action_targets>();
#ifndef NDEBUG
        debug_validate_routine_arguments(table, player, source, targets, "select");
        for(std::size_t i = 0; i != options.size(); ++i)
            debug_validate_routine(library, options[i], "select", "options[" + std::to_string(i) + "]");
#endif
        if(not options.empty())
        {
            const auto extent = record_extent(sizeof(selection_record)) + record_extent(options.size_bytes());
            append_record(context, selection_record{ { request_selection, extent }, player, source, targets, options.size() },
                { reinterpret_cast<const unsigned char*>(options.data()), options.size_bytes() });
            // The next record is reached only after the selected routine has completely settled.
            append_event_record(context, selected{ player });
        }
        context.stack().pop<routine_call[], player_id, effect_source_id, action_targets>();
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const givm::select&, compile_mode)
    {
        writer.write(execute_fn{ execute_select });
    }

    inline std::vector<select_error> check(
        const givm::select&, const definition_compile_context&, program_kind kind)
    {
        if(kind != program_kind::effect)
            return { { select_error::reason::dynamic_input_in_root } };
        return {};
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const givm::select&) noexcept
    {
        return TInputTypes::template index_of<select_input>();
    }
}

#endif
