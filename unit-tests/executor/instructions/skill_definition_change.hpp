#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"

namespace givm_test::executor_instructions::skill_definition_change
{
namespace
{
    using namespace givm;
    constexpr player_id owner{ 0 };
    constexpr character_id actor{ owner, 0 };
    constexpr skill_id slot{ actor, 0 };
    enum class timing { payment, before, during };

    struct form_skill
    {
        static constexpr auto category = definition_category::skill;
        struct definition_type
        {
            std::string* calls;
            timing change;
            skill_definition_id original, replacement;
            preview_effect payment;
            immediate_effect before;
            normal_effect during;
        };
        std::string* calls;
        timing change;
        std::string_view name() const { return "Original"; }
        auto tags() const { return std::array<std::string_view, 1>{ "normal_attack" }; }
        auto skill_dependencies() const { return std::array<std::string_view, 2>{ "Original", "Replacement" }; }
        definition_type compile(definition_compile_context& context) const
        {
            return { calls, change, *context.resolve_id<category>(name()), *context.resolve_id<category>("Replacement"),
                context.add_preview_effect(set_skill_definition{}),
                context.add_immediate_effect(set_skill_definition{}, return_response{ 1 }),
                context.add_normal_effect(set_skill_state{}, set_skill_definition{}, set_character_element{}, return_response{ 1 }) };
        }
        static action_cost_requirement query(const definition_type&, const skill_initial_cost&)
        {
            return { .speed = action_speed::fast, .energy = 1 };
        }
        static preview_effect handle(const definition_type& data, cost_of_skill& event,
            handle_context<skill_view, event_category::preview>& context)
        {
            if(data.change != timing::payment) return {};
            return context.invoke(data.payment, set_skill_definition_input{ event.skill, data.replacement });
        }
        static immediate_effect handle(const definition_type& data, skill_will_be_used& event,
            handle_context<skill_view, event_category::immediate>& context, std::uint32_t index)
        {
            CHECK(event.definition_id == data.original);
            CHECK(event.flags.contains(skill_flag_bits::normal_attack));
            *data.calls += index == 0 ? 'B' : 'b';
            if(data.change == timing::before && index == 0)
                return context.invoke(data.before, set_skill_definition_input{ event.skill, data.replacement });
            if(index == 1) CHECK(context.entity().definition_id() == data.replacement);
            return {};
        }
        static normal_effect handle(const definition_type& data, this_skill_use& event,
            handle_context<skill_view>& context, std::uint32_t index)
        {
            CHECK(event.skill == slot);
            CHECK(event.definition_id == data.original);
            CHECK(event.flags.contains(skill_flag_bits::normal_attack));
            *data.calls += index == 0 ? 'U' : 'u';
            if(data.change == timing::during && index == 0)
                return context.invoke(data.during, set_skill_state_input{ slot, { 7 } },
                    set_skill_definition_input{ slot, data.replacement },
                    set_character_element_input{ actor, element::hydro });
            CHECK(context.entity().definition_id() == data.replacement);
            return {};
        }
    };

    struct replacement_skill
    {
        static constexpr auto category = definition_category::skill;
        struct definition_type { std::string* calls; skill_definition_id original; };
        std::string* calls;
        std::string_view name() const { return "Replacement"; }
        auto tags() const { return std::array<std::string_view, 1>{ "elemental_skill" }; }
        auto skill_dependencies() const { return std::array<std::string_view, 1>{ "Original" }; }
        definition_type compile(definition_compile_context& context) const
        {
            return { calls, *context.resolve_id<category>("Original") };
        }
        static immediate_effect handle(const definition_type& data, skill_will_be_used& event,
            handle_context<skill_view, event_category::immediate>&, std::uint32_t)
        {
            CHECK(event.definition_id == data.original);
            CHECK(event.flags.contains(skill_flag_bits::normal_attack));
            *data.calls += 'P';
            return {};
        }
        static normal_effect handle(const definition_type&, this_skill_use&, handle_context<skill_view>&, std::uint32_t)
        {
            FAIL("A replacement skill must not take over the selected effect");
            return {};
        }
        static normal_effect handle(const definition_type& data, skill_used& event,
            handle_context<skill_view>& context, std::uint32_t)
        {
            CHECK(event.skill == slot);
            CHECK(event.definition_id == data.original);
            CHECK(context.library().used_skill_flags(event, context.table()).contains(skill_flag_bits::normal_attack));
            CHECK(context.library().skill_flags(context.entity().definition_id()).contains(skill_flag_bits::elemental_skill));
            *data.calls += 'A';
            return {};
        }
    };

    struct form_character
    {
        static constexpr auto category = definition_category::character;
        struct definition_type { skill_definition_id original; };
        std::string_view name() const { return "Actor"; }
        auto skill_dependencies() const { return std::array<std::string_view, 1>{ "Original" }; }
        definition_type compile(definition_compile_context& context) const
        {
            return { *context.resolve_id<definition_category::skill>("Original") };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 2, .health = 10, .energy = 2,
                .aura = element_aura::cryo, .element = element::geo };
        }
        static optional_skill_definition_id query(const definition_type& data, const character_initial_skill& query)
        {
            if(query.skill_index == 0) return data.original;
            return {};
        }
    };
}

TEST_CASE("a skill keeps its selected definition across payment, broadcasts and response continuations", "[definition_change]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const auto change = GENERATE(timing::payment, timing::before, timing::during);
    std::string calls;
    std::vector<any_command> program{ set_character_element{ .character = {}, .value = element::pyro } };
    if(change == timing::during)
    {
        program.push_back(givm::use_skill{ .normal_attack = true });
        program.push_back(settle{});
    }
    program.push_back(givm::begin_action{});
    const auto [library, ids] = test::compile_definitions_with_program(mode, program, std::tuple{},
        form_character{}, form_skill{ &calls, change }, replacement_skill{ &calls });
    const auto character = ids.get_id<definition_category::character>("Actor");
    givm::table board{ { .self_player = owner }, { .active_character = actor } };
    load_deck(board, library, { .characters = { character } }, {});
    executor_driver execution;
    execution.start(library, board);
    const auto next_action = [&]
    {
        auto state = execution.advance(library, board, zero_random);
        while(state == execution_state::action_started) state = execution.advance(library, board, zero_random);
        REQUIRE(state == execution_state::action_selection0);
        return execution.view_in<execution_state::action_selection0>();
    };
    const auto action = next_action();
    if(change != timing::during)
    {
        const auto cost = action.calculate_skill_cost(library, board, 0);
        CHECK(board[slot].definition_id() == ids.get_id<definition_category::skill>("Original"));
        execution.submitted(action.use_skill_with_cached_cost(library, board, zero_random, cost, {}));
        next_action();
    }
    CHECK(calls == (change == timing::payment ? "PUA" : change == timing::before ? "BbUA" : "BUuA"));
    CHECK(board[actor].definition_id() == character);
    CHECK(board[actor].state().element == (change == timing::during ? element::hydro : element::pyro));
    CHECK(board[actor].state().aura == element_aura::cryo);
    CHECK(board[actor].state().energy == (change == timing::during ? 2u : 1u));
    CHECK(board[slot].definition_id() == ids.get_id<definition_category::skill>("Replacement"));
    if(change == timing::during) CHECK(board[slot].state().count == 7);
    const auto next = execution.view_in<execution_state::action_selection0>();
    REQUIRE(next.skill_count() == 1);
    CHECK(next.skill_id(0) == slot);
    const auto cost = next.calculate_skill_cost(library, board, 0);
    CHECK(next.skill_cost(cost).flags.contains(skill_flag_bits::elemental_skill));
}
}
