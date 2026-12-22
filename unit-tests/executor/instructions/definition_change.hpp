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
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::definition_change
{
namespace
{
    using namespace givm;
    constexpr player_id owner{ 0 };
    constexpr character_id first{ owner, 0 }, second{ owner, 1 }, third{ owner, 2 };

    struct card_log
    {
        std::vector<card_definition_id> conversions;
        int drawn = 0, added = 0, statuses = 0;
    };

    struct wind_flask
    {
        static constexpr auto category = definition_category::card;
        struct definition_type
        {
            card_log* log;
            card_definition_id inner, outer;
            normal_effect change;
        };
        card_log* log;
        std::string_view inner;
        std::string_view name() const { return "Wind"; }
        auto card_dependencies() const { return std::array{ std::string_view{ "Ice" }, std::string_view{ "Water" } }; }
        definition_type compile(definition_compile_context& context) const
        {
            return { log, context.resolve_id<category>(inner).get(), context.resolve_id<category>("Water").get(),
                context.add_normal_effect(set_card_definition{}) };
        }
        static card_state query(const definition_type&, const card_initial_state&)
        {
            return { .cost = { .dice_requirement = { .any = 6 } } };
        }
        static normal_effect handle(const definition_type& data, active_character_changed& event,
            handle_context<hand_card_view>& context, std::uint32_t)
        {
            if(event.current != second) return {};
            const auto card = context.entity();
            data.log->conversions.push_back(card.definition_id());
            const auto target = event.previous == third ? data.inner : data.outer;
            return context.invoke(data.change, set_card_definition_input{ card.id(), target });
        }
    };

    struct colored_flask
    {
        static constexpr auto category = definition_category::card;
        struct definition_type { std::uint8_t cost; };
        std::string_view label;
        std::uint8_t cost;
        std::string_view name() const { return label; }
        definition_type compile(definition_compile_context&) const { return { cost }; }
        static card_state query(const definition_type& data, const card_initial_state&)
        {
            return { .cost = { .dice_requirement = { .any = data.cost } }, .elemental_tuning_allowed = false };
        }
    };

    struct discount
    {
        static constexpr auto category = definition_category::card_status;
        struct definition_type {};
        std::string_view name() const { return "Discount"; }
        definition_type compile(definition_compile_context&) const { return {}; }
        static void query(const definition_type&, const card_state_modification& query)
        {
            query.state.cost.dice_requirement.any -= static_cast<std::uint8_t>(query.status.count);
        }
    };

    struct switch_driver
    {
        static constexpr auto category = definition_category::character;
        struct definition_type
        {
            card_log* log;
            card_definition_id wind;
            card_status_definition_id status;
            normal_effect setup, nested;
        };
        card_log* log;
        std::string_view name() const { return "SwitchDriver"; }
        auto card_dependencies() const { return std::array{ std::string_view{ "Wind" } }; }
        auto status_dependencies() const { return std::array{ std::string_view{ "Discount" } }; }
        definition_type compile(definition_compile_context& context) const
        {
            return { log, context.resolve_id<definition_category::card>("Wind").get(),
                context.resolve_id<definition_category::card_status>("Discount").get(),
                context.add_normal_effect(set_card_definition{}, givm::draw_cards{ .position = 0 },
                    set_card_count{}, add_card_status{}),
                context.add_normal_effect(set_active_character{}, set_active_character{}) };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static normal_effect handle(const definition_type& data, battle_started&,
            handle_context<skill_view>& context, std::uint32_t)
        {
            constexpr hand_card_id card{ owner, 0 };
            return context.invoke(data.setup, set_card_definition_input{ deck_card_id{ owner, 0 }, data.wind },
                set_card_count_input{ card, 17 }, add_card_status_input{ card, data.status, { 2 } });
        }
        static normal_effect handle(const definition_type& data, active_character_changed& event,
            handle_context<skill_view>& context, std::uint32_t)
        {
            if(event.previous != first || event.current != second) return {};
            // The inner switch back to the second character reaches the card before the outer one.
            return context.invoke(data.nested, set_active_character_input{ third }, set_active_character_input{ second });
        }
        static normal_effect handle(const definition_type& data, card_drawn&, handle_context<skill_view>&, std::uint32_t)
        {
            ++data.log->drawn;
            return {};
        }
        static normal_effect handle(const definition_type& data, hand_card_added&, handle_context<skill_view>&, std::uint32_t)
        {
            ++data.log->added;
            return {};
        }
        static normal_effect handle(const definition_type& data, card_status_added&, handle_context<skill_view>&, std::uint32_t)
        {
            ++data.log->statuses;
            return {};
        }
    };

    struct lamp
    {
        static constexpr auto category = definition_category::summon;
        struct definition_type { std::string* calls; char marker; summon_definition_id lit; };
        std::string* calls;
        char marker;
        std::string_view name() const { return marker == 'A' ? "Dim" : "Lit"; }
        auto summon_dependencies() const { return std::array{ std::string_view{ "Lit" } }; }
        definition_type compile(definition_compile_context& context) const
        {
            return { calls, marker, context.resolve_id<category>("Lit").get() };
        }
        static normal_effect handle(const definition_type& data, round_ended&,
            handle_context<summon_view>& context, std::uint32_t)
        {
            CHECK(context.entity().definition_id() == data.lit);
            *data.calls += data.marker;
            return {};
        }
    };

    struct support_source
    {
        static constexpr auto category = definition_category::support;
        struct definition_type { std::string* calls; char marker; };
        std::string* calls;
        std::string_view label;
        std::string_view name() const { return label; }
        definition_type compile(definition_compile_context&) const { return { calls, label.front() }; }
        static normal_effect handle(const definition_type& data, this_support_state_change& event,
            handle_context<support_view>& context, std::uint32_t)
        {
            CHECK(data.marker == 'N');
            CHECK(context.entity().id() == support_id{ owner, 0 });
            CHECK(event.previous.count == 8);
            CHECK(event.current.count == 4);
            CHECK(context.entity().state().count == event.current.count);
            *data.calls += 'S';
            return {};
        }
        static normal_effect handle(const definition_type& data, round_ended&, handle_context<support_view>&, std::uint32_t)
        {
            *data.calls += data.marker;
            return {};
        }
    };

    struct phase_driver
    {
        static constexpr auto category = definition_category::character;
        struct definition_type
        {
            summon_definition_id lit;
            support_definition_id replacement;
            normal_effect setup, change;
        };
        std::string_view name() const { return "PhaseDriver"; }
        auto summon_dependencies() const { return std::array<std::string_view, 2>{ "Dim", "Lit" }; }
        auto support_dependencies() const { return std::array<std::string_view, 4>{ "Old", "New", "Witness", "Removed" }; }
        definition_type compile(definition_compile_context& context) const
        {
            const auto dim = context.resolve_id<definition_category::summon>("Dim");
            const auto old = context.resolve_id<definition_category::support>("Old");
            const auto witness = context.resolve_id<definition_category::support>("Witness");
            const auto removed = context.resolve_id<definition_category::support>("Removed");
            return { context.resolve_id<definition_category::summon>("Lit").get(),
                context.resolve_id<definition_category::support>("New").get(),
                context.add_normal_effect(add_summon{ relative_player::self, dim, { 5, 7 }, true },
                    add_support{ relative_player::self, old, { 8, 6 }, true },
                    add_support{ .definition = witness }, add_support{ .definition = removed }),
                context.add_normal_effect(set_summon_definition{}, set_support_state{ .definition = old, .state = { 4, 6 } },
                    set_support_definition{}, remove_support{}) };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static normal_effect handle(const definition_type& data, battle_started&,
            handle_context<skill_view>& context, std::uint32_t)
        {
            return context.invoke(data.setup);
        }
        static normal_effect handle(const definition_type& data, round_ended&,
            handle_context<skill_view>& context, std::uint32_t)
        {
            constexpr summon_id summon{ owner, 0 };
            if(context.table()[summon].definition_id() == data.lit) return {};
            return context.invoke(data.change, set_summon_definition_input{ summon, data.lit },
                set_support_definition_input{ support_id{ owner, 0 }, data.replacement },
                remove_support_input{ support_id{ owner, 2 } });
        }
    };
}

TEST_CASE("nested broadcasts can convert the same hand card twice without another hand entry", "[definition_change]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const auto inner = GENERATE("Ice", "Water");
    card_log log;
    const auto [library, ids] = test::compile_definitions_with_program(mode,
        std::tuple{ start_battle{}, settle{}, set_active_character{ { relative_player::self, 1 } }, settle{},
            end_game{ game_result::both_loss } }, std::tuple{},
        test::with_passive_skill(switch_driver{ &log }), test::initialized_character_source{ "Other" },
        wind_flask{ &log, inner }, colored_flask{ "Ice", 3 }, colored_flask{ "Water", 4 }, discount{});
    const auto ice = ids.get_id<definition_category::card>("Ice");
    const auto water = ids.get_id<definition_category::card>("Water");
    const auto other = ids.get_id<definition_category::character>("Other");
    givm::table board{ { .round_number = 1, .self_player = owner }, { .active_character = first } };
    load_deck(board, library, { .cards = { ice }, .characters = {
        ids.get_id<definition_category::character>("SwitchDriver"), other, other } }, {});
    executor_driver execution;
    execution.start(library, board);
    while(execution.advance(library, board, zero_random) != execution_state::finished) {}

    CHECK(log.conversions == std::vector{ ids.get_id<definition_category::card>("Wind"),
        ids.get_id<definition_category::card>(inner) });
    CHECK(log.drawn == 1);
    CHECK(log.added == 0);
    CHECK(log.statuses == 1);
    REQUIRE(board[owner].hand_card_count() == 1);
    const auto card = *board[owner].hand_cards().begin();
    CHECK(card.id() == hand_card_id{ owner, 0 });
    CHECK(card.definition_id() == water);
    CHECK(card.state().count == 17);
    CHECK(card.state().cost.dice_requirement.any == 2);
    CHECK_FALSE(card.state().elemental_tuning_allowed);
    auto status = card.statuses().begin();
    REQUIRE(status != card.statuses().end());
    CHECK((*status).state().count == 2);
    CHECK(++status == card.statuses().end());
}

TEST_CASE("broadcast keeps collected definitions while reading live summons and supports", "[definition_change]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    std::string calls;
    const auto [library, ids] = test::compile_definitions_with_program(mode,
        std::tuple{ start_battle{}, settle{}, end_round{}, settle{}, end_round{}, settle{},
            end_game{ game_result::both_loss } }, std::tuple{},
        test::with_passive_skill(phase_driver{}), lamp{ &calls, 'A' }, lamp{ &calls, 'B' },
        test::named_definition_source<definition_category::support>{ "Old" },
        support_source{ &calls, "New" }, support_source{ &calls, "Witness" }, support_source{ &calls, "Removed" });
    givm::table board{ { .round_number = 1, .self_player = owner }, { .active_character = first } };
    load_deck(board, library, { .characters = { ids.get_id<definition_category::character>("PhaseDriver") } }, {});
    executor_driver execution;
    execution.start(library, board);
    while(execution.advance(library, board, zero_random) != execution_state::finished) {}

    // The queued unicast sees New immediately. Only the next round-end broadcast includes New.
    CHECK(calls == "SAWBNW");
    const auto summon = board[summon_id{ owner, 0 }];
    CHECK(summon.definition_id() == ids.get_id<definition_category::summon>("Lit"));
    CHECK(summon.state().value == 5);
    CHECK(summon.state().usages == 7);
    const auto support = board[support_id{ owner, 0 }];
    CHECK(support.definition_id() == ids.get_id<definition_category::support>("New"));
    CHECK(support.state().count == 4);
    CHECK(support.state().round_usages == 6);
}
}
