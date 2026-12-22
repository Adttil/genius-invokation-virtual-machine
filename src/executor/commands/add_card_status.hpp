#ifndef GIVM_EXECUTOR_COMMANDS_ADD_CARD_STATUS_HPP
#define GIVM_EXECUTOR_COMMANDS_ADD_CARD_STATUS_HPP

#include "../broadcast.hpp"
#ifndef NDEBUG
#include "../debug_validation.hpp"
#endif
#include <limits>

namespace givm::detail
{
    inline std::uint32_t adjusted_card_status_count(std::uint32_t count, std::int64_t delta) noexcept
    {
        constexpr auto maximum = std::numeric_limits<std::uint32_t>::max();
        if(delta < -static_cast<std::int64_t>(count)) return 0;
        if(delta > static_cast<std::int64_t>(maximum - count)) return maximum;
        return static_cast<std::uint32_t>(count + delta);
    }

    template<class TCard>
    void rebuild_card_state(const definition_library& library, TCard card)
    {
        auto state = library[card.definition_id()].query(card_initial_state{});
        for(const auto status : card.statuses())
            library[status.definition_id()].query(card_state_modification{ state, status.state() });
        state.count = card.state().count;
        card.state() = state;
    }

    inline execution_state execute_add_card_status(
        const definition_library& library, unrestricted_table& table,
        execution_context& context, random_fn&)
    {
        const auto input = get<0>(context.stack().top<add_card_status_input>());
        context.stack().pop<add_card_status_input>();
#ifndef NDEBUG
        debug_validate_entity(table, input.card, "add_card_status", "card");
        debug_validate_definition(library, input.definition, "add_card_status", "definition");
#endif
        input.card.visit([&](auto id)
        {
            const auto card = table[id];
            for(const auto status : card.statuses())
            {
                if(status.definition_id() != input.definition) continue;
                status.state().count = adjusted_card_status_count(status.state().count, input.state.count);
                rebuild_card_state(library, card);
                return;
            }
            card.add(input.definition, input.state);
            const auto count = card.state().count;
            library[input.definition].query(card_state_modification{ card.state(), input.state });
            card.state().count = count;
        });
        append_event_record(context, card_status_added{ input.card, input.definition });
        return context.enter_next();
    }

    inline void compile(program_writer& writer, const add_card_status&, compile_mode)
    {
        writer.write(execute_fn{ execute_add_card_status });
    }

    inline std::vector<add_card_status_error> check(
        const add_card_status&, const definition_compile_context&, program_kind kind)
    {
        if(kind != program_kind::response)
            return { { add_card_status_error::reason::dynamic_input_in_root } };
        return {};
    }

    template<class TInputTypes>
    constexpr std::size_t input_marker(const add_card_status&) noexcept
    {
        return TInputTypes::template index_of<add_card_status_input>();
    }
}

#endif
