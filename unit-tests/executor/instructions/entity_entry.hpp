#include <array>
#include <cstdint>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::entity_entry
{
namespace
{
    using namespace givm;
    using trace = std::vector<std::string>;
    constexpr player_id owner{ 0 };
    constexpr character_id actor{ owner, 0 };
    constexpr character_id opponent{ player_id{ 1 }, 0 };

    struct support_source
    {
        static constexpr auto category = definition_category::support;
        struct definition_type { trace* calls; immediate_effect enter; };
        trace* calls;
        std::string_view name() const { return "EntrySupport"; }
        definition_type compile(definition_compile_context& context) const
        {
            return { calls, context.add_immediate_effect(modify_support_state{}, return_response{ .index = 7 }) };
        }
        static support_state query(const definition_type&, const support_state_limit&) { return { 10, 1 }; }
        static immediate_effect handle(const definition_type& data, this_support_enter&,
            immediate_handle_context<support_view>& context, std::uint32_t index)
        {
            if(index == 0)
            {
                data.calls->push_back("enter support");
                return context.invoke(data.enter, modify_support_state_input{ context.entity().id(), 1 });
            }
            CHECK(index == 7);
            CHECK(context.entity().state().count == 2);
            data.calls->push_back("resume support");
            return {};
        }
        static normal_effect handle(const definition_type& data, this_support_state_change& event,
            handle_context<support_view>&, std::uint32_t)
        {
            CHECK(event.current.count == event.previous.count + 1);
            data.calls->push_back(event.current.count == 2 ? "self 2" : "self 3");
            return {};
        }
    };

    struct summon_source
    {
        static constexpr auto category = definition_category::summon;
        struct definition_type { trace* calls; normal_effect refresh; normal_effect replace; };
        trace* calls;
        std::string_view name() const { return "EntrySummon"; }
        definition_type compile(definition_compile_context& context) const
        {
            return { calls, context.add_normal_effect(modify_summon_state{}, return_response{ .index = 1 }),
                context.add_normal_effect(remove_summon{}, add_summon{}) };
        }
        static summon_state query(const definition_type&, const summon_state_limit&) { return { 10, 10 }; }
        static normal_effect handle(const definition_type& data, this_summon_enter&,
            handle_context<summon_view>&, std::uint32_t)
        {
            data.calls->push_back("enter summon");
            return {};
        }
        static normal_effect handle(const definition_type& data, this_summon_resummon& event,
            handle_context<summon_view>& context, std::uint32_t index)
        {
            if(index == 1)
            {
                CHECK(event.refreshed);
                CHECK(context.entity().state().usages == 2);
                data.calls->push_back("resume refresh");
                return {};
            }
            CHECK_FALSE(event.refreshed);
            if(event.state.value == 2)
            {
                data.calls->push_back("ignore");
                return {};
            }
            event.refreshed = true;
            if(event.state.value == 3)
            {
                data.calls->push_back("mark only");
                return {};
            }
            const std::array ids{ context.entity().id() };
            if(event.state.value == 4)
            {
                data.calls->push_back("refresh");
                return context.invoke(data.refresh, modify_summon_state_input{ .summons = ids, .usages = 1 });
            }
            data.calls->push_back("replace");
            return context.invoke(data.replace, remove_summon_input{ ids },
                add_summon_input{ owner, context.entity().definition_id(), { 1, 1 } });
        }
    };

    struct driver_source
    {
        static constexpr auto category = definition_category::character;
        struct definition_type { trace* calls; normal_effect setup; support_definition_id support; };
        trace* calls;
        std::string_view name() const { return "EntryDriver"; }
        auto support_dependencies() const { return std::array{ std::string_view{ "EntrySupport" } }; }
        auto summon_dependencies() const { return std::array{ std::string_view{ "EntrySummon" } }; }
        definition_type compile(definition_compile_context& context) const
        {
            const auto support = context.resolve_id<definition_category::support>("EntrySupport");
            const auto definition = context.resolve_id<definition_category::summon>("EntrySummon");
            return { calls, context.add_normal_effect(
                add_support{ .definition = support, .trigger_self_enter = false }, settle{},
                remove_support{ .definition = support }, add_support{}, add_support{ .definition = support },
                set_support_state{ .definition = support, .state = { 3, 0 } }, settle{},
                summon{ .definition = definition, .state = { 1, 1 } }, add_summon{ .definition = definition },
                summon{ .definition = definition, .state = { 2, 1 } },
                summon{ .definition = definition, .state = { 3, 1 } },
                summon{ .definition = definition, .state = { 4, 1 } }, settle{},
                summon{ .definition = definition, .state = { 5, 1 } }), support.get() };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 3, .health = 10 };
        }
        static normal_effect handle(const definition_type& data, round_started&, handle_context<skill_view>& context, std::uint32_t)
        {
            return context.invoke(data.setup, add_support_input{ owner, data.support, { 1, 0 } });
        }
        static normal_effect handle(const definition_type& data, support_added& event, handle_context<skill_view>&, std::uint32_t)
        {
            data.calls->push_back(event.support.index() == 0 ? "silent support added" : "support added");
            return {};
        }
        static normal_effect handle(const definition_type& data, support_removed&, handle_context<skill_view>&, std::uint32_t)
        {
            data.calls->push_back("support removed");
            return {};
        }
        static normal_effect handle(const definition_type& data, support_state_changed& event,
            handle_context<skill_view>&, std::uint32_t)
        {
            CHECK(event.support == support_id{ owner, 1 });
            CHECK(event.current.count == event.previous.count + 1);
            data.calls->push_back(event.current.count == 2 ? "public 2" : "public 3");
            return {};
        }
        static normal_effect handle(const definition_type& data, summoned& event, handle_context<skill_view>&, std::uint32_t)
        {
            if(event.refreshed) CHECK(event.summon == summon_id{ owner, 0 });
            data.calls->push_back(event.refreshed ? "refreshed" : "summoned");
            return {};
        }
    };
}

TEST_CASE("support entry is immediate, summon entry is queued and only successful refreshes are announced",
    "[executor][support][summon]")
{
    trace calls;
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        givm::test::with_passive_skill(driver_source{ &calls }), support_source{ &calls }, summon_source{ &calls },
        givm::test::initialized_character_source{ "EntryOpponent" });
    givm::table table{ { .self_player = owner },
        { .active_character = actor, .summon_limit = 1, .support_limit = 1 }, { .active_character = opponent } };
    load_deck(table, library,
        { .characters = { ids.get_id<givm::definition_category::character>("EntryDriver") } },
        { .characters = { ids.get_id<givm::definition_category::character>("EntryOpponent") } });
    givm::executor execution;
    REQUIRE(execution.start(library, table).resume(library, table, givm_test::zero_random) == givm::execution_state::finished);
    CHECK(calls == trace{
        "silent support added", "enter support", "resume support", "support removed",
        "self 2", "public 2", "support added", "self 3", "public 3",
        "ignore", "mark only", "refresh", "resume refresh", "enter summon", "summoned", "refreshed", "refreshed",
        "replace", "enter summon", "summoned" });
}
}
