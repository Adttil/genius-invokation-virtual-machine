#ifndef GIVM_EXECUTOR_COMMANDS_MODIFY_ENERGY_HPP
#define GIVM_EXECUTOR_COMMANDS_MODIFY_ENERGY_HPP

#include "../program_writer.hpp"

#include <algorithm>
#include <memory>
#include <vector>

#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif

#include <cstddef>
#include <cstdint>

#include <givm/executor/executor.hpp>
#include "../character_target.hpp"
#include "../broadcast.hpp"
#include <givm/definition.hpp>
#include <givm/macro_define.hpp>

namespace givm::detail
{
    template<class TEvent>
    bool has_energy_response(const definition_compile_context& context)
    {
        // The selected definitions already have their final subscriptions, including dynamic sources.
        const bool subscribed = [&]<entity_category... Entities>(variant_entity_id<Entities...>)
        {
            return (... || std::ranges::any_of(context.definitions<definition_category_of<Entities>>(),
                [](const auto& definition) { return definition.template can_handle<TEvent, Entities>(); }));
        }(handler_id<TEvent>{});
        if constexpr(requires { history_subscribed_events::index_of<TEvent>(); })
            return subscribed || std::ranges::any_of(context.definitions<definition_category::history_summary>(),
                [](const auto& definition) { return definition.template can_handle<TEvent>(); });
        else return subscribed;
    }

    template<bool Adjust, bool Notify>
    struct energy_modification_driver
    {
        static void commit(unrestricted_table& table, execution_context& context, changing_energy event)
        {
            auto& state = table[event.target].state();
            if(not state.alive) return;
            const auto previous = static_cast<std::int64_t>(state.energy);
            if(event.delta <= -previous)
                state.energy = 0;
            else if(event.delta >= static_cast<std::int64_t>(state.max_energy) - previous)
                state.energy = state.max_energy;
            else
                state.energy = static_cast<std::uint32_t>(previous + event.delta);
            if constexpr(Notify)
                if(state.energy != previous) append_event_record(context, energy_changed{ event.target,
                    static_cast<std::uint32_t>(previous), state.energy });
        }

        static void change(const definition_library& library, unrestricted_table& table,
            execution_context& context, changing_energy event)
        {
            if constexpr(Adjust) prepare_broadcast(library, event, table, context.stack(), context.position());
            else commit(table, context, event);
        }

        static execution_state next_range(const definition_library& library, unrestricted_table& table,
            execution_context& context)
        {
            const auto range = context.stack().top<character_id[], std::int64_t, std::size_t>();
            const auto targets = get<0>(range);
            auto& cursor = get<2>(range);
            while(cursor != targets.size())
            {
                const auto target = targets[cursor++];
                const auto character = table[target];
                if(not character || not character.state().alive || character.state().health == 0) continue;
                change(library, table, context, { target, get<1>(range) });
                return continue_execution;
            }
            context.stack().pop<character_id[], std::int64_t, std::size_t>();
            return context.advance(response_extent<changing_energy>);
        }

        static execution_state next_input(const definition_library& library, unrestricted_table& table,
            execution_context& context, std::size_t& cursor)
        {
            const auto input = [&]
            {
                if constexpr(Adjust)
                    return get<0>(context.stack().top<frame<character_id[], std::int64_t>, frame<std::size_t>>());
                else return context.stack().top<character_id[], std::int64_t>();
            }();
            const auto targets = get<0>(input);
            while(cursor != targets.size())
            {
                const auto target = targets[cursor++];
                if(not table[target].state().alive) continue;
                change(library, table, context, { target, get<1>(input) });
                if constexpr(Adjust) return continue_execution;
            }
            if constexpr(Adjust) context.stack().pop<std::size_t>();
            context.stack().pop<character_id[], std::int64_t>();
            return context.advance(Adjust * response_extent<changing_energy>);
        }

        template<bool Fixed, character_selection Selection>
        static execution_state prepare(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn&)
        {
            if constexpr(Fixed)
            {
                const auto& command = context.instruction_data<1, modify_energy>(library);
                context.advance(instruction_extent<1, modify_energy>);
                const auto anchor = resolve_character_target<false>(table, command.target);
                if(not anchor) return context.advance(Adjust * response_extent<changing_energy>);
                if constexpr(Selection == character_selection::character)
                {
                    if(not table[*anchor].state().alive) return context.advance(Adjust * response_extent<changing_energy>);
                    change(library, table, context, { *anchor, command.delta });
                    return continue_execution;
                }
                else
                {
                    const auto first = table[*anchor];
                    if constexpr(Adjust)
                    {
                        // An immediate response can reorder the lineup or insert another character.
                        const auto count = first.player().characters<false>().size() - (Selection == character_selection::others);
                        const auto targets = get<0>(context.stack().push(
                            dynamic_array<character_id>(count), command.delta, std::size_t{}));
                        std::size_t index = 0;
                        for_each_group_target(first, Selection, [&](const auto character)
                        {
                            std::construct_at(&targets[index++], character.id());
                        });
                        return next_range(library, table, context);
                    }
                    else
                    {
                        for_each_group_target(first, Selection, [&](const auto character)
                        {
                            if(character && character.state().alive && character.state().health != 0)
                                commit(table, context, { character.id(), command.delta });
                        });
                        return continue_execution;
                    }
                }
            }
            else
            {
#ifndef NDEBUG
                const auto targets = get<0>(context.stack().top<character_id[], std::int64_t>());
                for(std::size_t index = 0; index != targets.size(); ++index)
                    debug_validate_entity(table, targets[index], "modify_energy", "targets[" + std::to_string(index) + "]");
#endif
                context.enter_next();
                std::size_t cursor = 0;
                if constexpr(Adjust)
                {
                    context.stack().push(cursor);
                    return next_input(library, table, context, get<0>(context.stack().top<std::size_t>()));
                }
                else return next_input(library, table, context, cursor);
            }
        }

        template<bool Fixed, character_selection Selection>
        static execution_state apply(const definition_library& library, unrestricted_table& table,
            execution_context& context, random_fn& random)
        {
            if(not continue_broadcast<changing_energy>(library, table, context, random)) return continue_execution;
            const auto event = get<0>(context.stack().top<changing_energy, response_return>());
            pop_broadcast<changing_energy>(context);
            commit(table, context, event);
            if constexpr(not Fixed)
                return next_input(library, table, context, get<0>(context.stack().top<std::size_t>()));
            else if constexpr(Selection == character_selection::character)
                return context.advance(response_extent<changing_energy>);
            else return next_range(library, table, context);
        }

        template<bool Fixed, character_selection Selection = character_selection::character>
        static void write(program_writer& writer, const modify_energy& command)
        {
            writer.write(execute_fn{ prepare<Fixed, Selection> });
            if constexpr(Fixed) writer.write(command);
            if constexpr(Adjust) compile_broadcast<changing_energy>(writer, apply<Fixed, Selection>);
        }

        static void compile(program_writer& writer, const modify_energy& command)
        {
            if(command.target.offset == std::numeric_limits<std::int32_t>::max()) return write<false>(writer, command);
            switch(command.target.selection)
            {
            case character_selection::character: return write<true>(writer, command);
            case character_selection::others: return write<true, character_selection::others>(writer, command);
            case character_selection::all: return write<true, character_selection::all>(writer, command);
            case character_selection::prioritized: std::unreachable();
            }
        }
    };

    inline void compile(program_writer& writer, const modify_energy& command, compile_mode,
        const definition_compile_context& context)
    {
        const bool notify = has_energy_response<energy_changed>(context);
        if(has_energy_response<changing_energy>(context))
        {
            if(notify) energy_modification_driver<true, true>::compile(writer, command);
            else energy_modification_driver<true, false>::compile(writer, command);
        }
        else if(notify) energy_modification_driver<false, true>::compile(writer, command);
        else energy_modification_driver<false, false>::compile(writer, command);
    }
}

namespace givm::detail
{
    inline std::vector<modify_energy::error_type> check(const modify_energy& command, const definition_compile_context&, program_kind kind)
    {
        using reason = modify_energy::error_type::reason;
        std::vector<modify_energy::error_type> errors;
        if(command.target.offset == std::numeric_limits<std::int32_t>::max())
        {
            if(kind != program_kind::response)
                errors.push_back({ .cause = reason::dynamic_input_in_root });
            return errors;
        }
        if(command.target.player != relative_player::self && command.target.player != relative_player::opponent)
            errors.push_back({ .cause = reason::invalid_target_player, .value = static_cast<std::size_t>(command.target.player) });
        if(command.target.selection != character_selection::character && command.target.selection != character_selection::others
            && command.target.selection != character_selection::all)
            errors.push_back({ .cause = reason::invalid_target_selection, .value = static_cast<std::size_t>(command.target.selection) });
        return errors;
    }
}

#include <givm/macro_undef.hpp>

namespace givm::detail
{
    template<class TInputTypes>
    constexpr std::size_t input_marker(const modify_energy& command) noexcept
    {
        return command.target.offset == std::numeric_limits<std::int32_t>::max() ? TInputTypes::template index_of<modify_energy::input_type>() : std::size_t(-1);
    }
}

#endif
