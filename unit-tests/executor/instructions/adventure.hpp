#include <array>
#include <cstdint>
#include <ranges>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::adventure
{
namespace
{
    using namespace givm;
    constexpr player_id owner{ 0 };
    constexpr character_id actor{ owner, 0 };
    enum class step { enter, added, advance, complete, removed, choose, resumed, selected };
    using trace = std::vector<step>;

    struct spot_source
    {
        static constexpr auto category = definition_category::support;
        struct definition_type { trace* log; normal_effect remove; };
        std::string_view spot;
        trace* log;
        std::string_view name() const { return spot; }
        definition_type compile(definition_compile_context& context) const
        {
            return { log, context.add_normal_effect(remove_support{}) };
        }
        static support_state query(const definition_type&, const support_state_limit&) { return { 6, 0 }; }
        static immediate_effect handle(const definition_type& data, this_support_enter&,
            immediate_handle_context<support_view>&, std::uint32_t)
        {
            data.log->push_back(step::enter);
            return {};
        }
        static normal_effect handle(const definition_type& data, support_state_changed& event,
            handle_context<support_view>& context, std::uint32_t)
        {
            if(event.support != context.entity().id()) return {};
            CHECK(event.current.count == event.previous.count + 1);
            data.log->push_back(step::advance);
            if(event.current.count != 6) return {};
            data.log->push_back(step::complete);
            return context.invoke(data.remove, remove_support_input{ event.support });
        }
    };

    struct adventure_source
    {
        static constexpr auto category = definition_category::routine;
        struct definition_type
        {
            trace* log;
            support_definition_id first, second;
            normal_effect advance, choose, enter;
        };
        trace* log;
        std::string_view name() const { return "Adventure"; }
        auto support_dependencies() const { return std::array<std::string_view, 2>{ "OldSpot", "NewSpot" }; }
        definition_type compile(definition_compile_context& context) const
        {
            return { log, *context.resolve_id<definition_category::support>("OldSpot"),
                *context.resolve_id<definition_category::support>("NewSpot"),
                context.add_normal_effect(modify_support_state{}), context.add_normal_effect(givm::select{}),
                context.add_normal_effect(add_support{}, return_response{ .index = 1 }) };
        }
        static normal_effect handle(const definition_type& data, this_routine_call& event,
            handle_context<player_view>& context, std::uint32_t index)
        {
            const auto player = context.entity();
            CHECK(player.id() == owner);
            CHECK(event.source == effect_source_id{ skill_id{ actor, 0 } });
            if(event.call.definition)
            {
                CHECK(event.call.definition.get<support_definition_id>() == data.second);
                if(index == 1)
                {
                    data.log->push_back(step::resumed);
                    return {};
                }
                return context.invoke(data.enter, add_support_input{ player.id(),
                    event.call.definition.get<support_definition_id>(), { event.call.counter, 0 } });
            }

            // Resolve the destination when this request runs, after any earlier spot has left.
            for(auto support : player.supports())
                if(support.definition_id() == data.first || support.definition_id() == data.second)
                    return context.invoke(data.advance, modify_support_state_input{ support.id(), 1 });
            data.log->push_back(step::choose);
            const std::array options{ routine_call{ event.call.routine, data.first, 1 },
                routine_call{ event.call.routine, data.second, 1 } };
            return context.invoke(data.choose, select_input{ player.id(), event.source, options, event.targets });
        }
    };

    struct driver_source
    {
        static constexpr auto category = definition_category::character;
        struct definition_type { trace* log; routine_definition_id adventure; normal_effect requests; bool twice; };
        trace* log;
        std::uint32_t initial;
        std::string_view name() const { return "Adventurer"; }
        auto routine_dependencies() const { return std::array<std::string_view, 1>{ "Adventure" }; }
        auto support_dependencies() const { return std::array<std::string_view, 1>{ "OldSpot" }; }
        definition_type compile(definition_compile_context& context) const
        {
            const auto routine = *context.resolve_id<definition_category::routine>("Adventure");
            if(initial == 0) return { log, routine, context.add_normal_effect(defer_routine{}), false };
            const auto old = context.resolve_id<definition_category::support>("OldSpot");
            return { log, routine, context.add_normal_effect(add_support{ .definition = old, .state = { initial, 0 } },
                defer_routine{}, defer_routine{}), true };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static normal_effect handle(const definition_type& data, round_started&,
            handle_context<skill_view>& context, std::uint32_t)
        {
            const defer_routine_input input{ owner, context.entity().id(), routine_call{ data.adventure }, {} };
            if(data.twice) return context.invoke(data.requests, input, input);
            return context.invoke(data.requests, input);
        }
        static normal_effect handle(const definition_type& data, support_added&,
            handle_context<skill_view>&, std::uint32_t)
        {
            data.log->push_back(step::added);
            return {};
        }
        static normal_effect handle(const definition_type& data, support_removed&,
            handle_context<skill_view>&, std::uint32_t)
        {
            data.log->push_back(step::removed);
            return {};
        }
        static normal_effect handle(const definition_type& data, givm::selected& event,
            handle_context<skill_view>&, std::uint32_t)
        {
            CHECK(event.player == owner);
            data.log->push_back(step::selected);
            return {};
        }
    };
}

TEST_CASE("each adventure sees the previous result and only a completed choice notifies selected", "[adventure][routine][select]")
{
    using namespace givm;
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const auto initial = GENERATE(4u, 5u, 0u);
    trace log;
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ start_round{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{},
        givm::test::with_passive_skill(driver_source{ &log, initial }), adventure_source{ &log },
        spot_source{ "OldSpot", &log }, spot_source{ "NewSpot", &log },
        givm::test::initialized_character_source{ "Opponent" });
    givm::table board{ { .self_player = owner }, { .active_character = actor, .support_limit = initial == 0 ? 0u : 1u },
        { .active_character = character_id{ player_id{ 1 }, 0 } } };
    load_deck(board, library, { .characters = { ids.get_id<definition_category::character>("Adventurer") } },
        { .characters = { ids.get_id<definition_category::character>("Opponent") } });
    givm::executor execution;
    auto random = [] { return std::uint32_t{}; };
    const auto state = execution.start(library, board).resume(library, board, random);
    CHECK(std::ranges::empty(board[owner].supports()));
    if(initial == 4)
    {
        CHECK(state == execution_state::finished);
        CHECK(log == trace{ step::enter, step::added, step::advance, step::advance, step::complete, step::removed });
        return;
    }
    REQUIRE(state == execution_state::selection0);
    if(initial == 5)
        CHECK(log == trace{ step::enter, step::added, step::advance, step::complete, step::removed, step::choose });
    else CHECK(log == trace{ step::choose });
    const auto view = execution.view_in<execution_state::selection0>();
    REQUIRE(view.options().size() == 2);
    REQUIRE(view.selection_validate(1));
    CHECK_FALSE(view.selection_validate(2));
    log.clear();
    REQUIRE(view.select(library, board, random, 1) == execution_state::finished);
    auto supports = board[owner].supports();
    if(initial == 0)
    {
        CHECK(std::ranges::empty(supports));
        CHECK(log == trace{ step::resumed, step::selected });
        return;
    }
    REQUIRE(std::ranges::distance(supports) == 1);
    const auto spot = *supports.begin();
    CHECK(spot.definition_id() == ids.get_id<definition_category::support>("NewSpot"));
    CHECK(spot.state().count == 1);
    CHECK(log == trace{ step::enter, step::added, step::resumed, step::selected });
}
}
