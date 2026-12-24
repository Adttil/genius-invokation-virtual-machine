#include <array>
#include <cstdint>
#include <initializer_list>
#include <ranges>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "test_character_source.hpp"

namespace givm_test::executor::settlement_records
{
namespace
{
    using namespace givm;
    constexpr character_id source{ player_id{ 0 }, 0 };
    constexpr character_id target(std::size_t index) { return { player_id{ 1 }, static_cast<std::uint32_t>(index) }; }
    enum class scenario { aggregate, individual, repeat_dying, enter_dying, revive };

    struct record_log
    {
        scenario kind;
        std::vector<std::size_t> dying;
        std::vector<std::size_t> damage_targets;
        std::vector<std::uint32_t> damage_values;
        std::vector<bool> defeated;
        std::vector<std::uint32_t> healed_values;
        std::vector<healing_kind> healed_kinds;
        std::vector<int> order;
        std::size_t calculations = 0;
        bool revived = false;
    };

    struct observer_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            record_log* log;
            normal_effect heal;
            immediate_effect prevent;
            immediate_effect nested;
        };
        record_log* log;
        std::string_view name() const { return "RecordObserver"; }
        auto character_dependencies() const { return std::array{ std::string_view{ "RecordVictim" } }; }
        definition_type compile(definition_compile_context& context) const
        {
            const auto nested = log->kind == scenario::enter_dying
                ? context.add_immediate_effect(enter_character{ player_id{ 1 }, context.resolve_id<givm::definition_category::character>("RecordVictim") },
                    deal_damage{}, givm::heal{})
                : context.add_immediate_effect(deal_damage{}, givm::heal{});
            return { log, context.add_normal_effect(givm::heal{}), context.add_immediate_effect(givm::heal{}), nested };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static immediate_effect handle(const definition_type& data, character_will_be_defeated& event,
            handle_context<skill_view, event_category::immediate>& context, std::uint32_t = 0)
        {
            auto& log = *data.log;
            log.dying.push_back(event.target.index());
            CHECK(context.table()[event.target].state().alive);
            CHECK(context.table()[event.target].state().health == 0);
            if(log.kind == scenario::repeat_dying)
            {
                if(log.dying.size() == 1)
                    return context.invoke(data.prevent, heal_input{ std::array{ heal_input::item{ source, event.target, 2, healing_kind::prevent_defeat } } });
                if(event.target == target(1))
                    return context.invoke(data.nested,
                        deal_damage_input{ std::array{ damage{ .source = source, .target = target(0), .value = 2, .type = damage_type::physical } } },
                        heal_input{ std::array{ heal_input::item{ source, event.target, 1, healing_kind::prevent_defeat } } });
            }
            if(log.kind == scenario::enter_dying && event.target == target(0))
                return context.invoke(data.nested,
                    deal_damage_input{ std::array{ damage{ .source = source, .target = target(2), .value = 1, .type = damage_type::physical } } },
                    heal_input{ std::array{ heal_input::item{ source, event.target, 1, healing_kind::prevent_defeat } } });
            return {};
        }
        static immediate_effect handle(const definition_type&, healing_preparation& event,
            handle_context<skill_view, event_category::immediate>&, std::uint32_t = 0)
        {
            CHECK(event.kind == healing_kind::normal);
            return {};
        }
        static immediate_effect handle(const definition_type& data, healing& event,
            handle_context<skill_view, event_category::immediate>&, std::uint32_t = 0)
        {
            ++data.log->calculations;
            event.value = 0;
            return {};
        }
        static normal_effect handle(const definition_type& data, healed& event,
            handle_context<skill_view>& context, std::uint32_t = 0)
        {
            CHECK(event.expected_value == event.value);
            data.log->healed_values.push_back(event.value);
            data.log->healed_kinds.push_back(event.kind);
            data.log->order.push_back(1);
            if(data.log->kind == scenario::revive && event.kind == healing_kind::normal && not data.log->revived)
            {
                data.log->revived = true;
                CHECK_FALSE(context.table()[target(0)].state().alive);
                return context.invoke(data.heal, heal_input{ std::array{ heal_input::item{ source, target(0), 2, healing_kind::revive } } });
            }
            return {};
        }
        static normal_effect handle(const definition_type& data, character_revived& event,
            handle_context<skill_view>& context, std::uint32_t = 0)
        {
            CHECK(event.target == target(0));
            CHECK(context.table()[event.target].state().alive);
            data.log->order.push_back(2);
            return {};
        }
        static normal_effect handle(const definition_type& data, after_damage& event,
            handle_context<skill_view>& context, std::uint32_t = 0)
        {
            data.log->damage_targets.push_back(event.target.index());
            data.log->damage_values.push_back(event.value);
            data.log->defeated.push_back(event.defeated);
            data.log->order.push_back(3);
            if(data.log->kind == scenario::individual)
            {
                REQUIRE(event.hits.size() == 1);
                const auto& hit = event.hits.front();
                CHECK(hit.target == event.target);
                CHECK(hit.value == event.value);
                CHECK(hit.defeated == event.defeated);
                CHECK(event.type == damage_type_mask{ hit.type });
            }
            if(data.log->kind == scenario::aggregate && event.target == target(1))
            {
                CHECK(event.value == 2);
                CHECK(event.type.count() == 2);
                CHECK(event.type[damage_type::physical]);
                CHECK(event.type[damage_type::pyro]);
                CHECK(event.flags.contains(damage_flag_bits::normal_attack));
                CHECK(event.flags.contains(damage_flag_bits::elemental_skill));
                CHECK(event.reaction.none());
            }
            if(data.log->kind == scenario::revive)
            {
                CHECK(event.defeated);
                CHECK(context.table()[event.target].state().alive);
                CHECK(context.table()[event.target].state().health == 2);
            }
            return {};
        }
    };

    void finish(executor_driver& execution, const definition_library& library, givm::table& table)
    {
        auto state = advance_selecting_first_alive(execution, library, table, zero_random);
        while(state == execution_state::health_reduced)
            state = advance_selecting_first_alive(execution, library, table, zero_random);
        REQUIRE(state == execution_state::finished);
    }

    struct attribution_log
    {
        std::vector<damage> first_segment;
        std::vector<damage> next_segment;
        bool settle_between = false;
        bool separate_summaries = false;
        std::vector<after_damage> events;
        std::vector<std::vector<damage_hit>> hits;
        std::vector<elemental_reaction> reactions;
        std::vector<after_elemental_reaction> reaction_events;
    };

    struct attribution_observer_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { attribution_log* log; normal_effect damage; };
        attribution_log* log;
        std::string_view name() const { return "AttributionObserver"; }
        definition_type compile(definition_compile_context& context) const
        {
            if(log->next_segment.empty()) return { log, context.add_normal_effect(deal_damage{}) };
            if(log->settle_between) return { log, context.add_normal_effect(deal_damage{}, settle{}, deal_damage{}) };
            if(log->separate_summaries)
                return { log, context.add_normal_effect(deal_damage{}, end_segment{}, deal_damage{},
                    settle{ .damage = damage_summary_scope::segment }) };
            return { log, context.add_normal_effect(deal_damage{}, end_segment{}, deal_damage{}) };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static normal_effect handle(const definition_type& data, round_started&,
            handle_context<skill_view>& context, std::uint32_t = 0)
        {
            if(data.log->next_segment.empty())
                return context.invoke(data.damage, deal_damage_input{ data.log->first_segment });
            return context.invoke(data.damage, deal_damage_input{ data.log->first_segment },
                deal_damage_input{ data.log->next_segment });
        }
        static normal_effect handle(const definition_type& data, after_damage& event,
            handle_context<skill_view>&, std::uint32_t = 0)
        {
            REQUIRE_FALSE(event.hits.empty());
            CHECK(event.hits.front().source == event.source);
            CHECK(event.hits.front().flags.value() == event.first_flags.value());
            auto& hits = data.log->hits.emplace_back();
            for(const auto& hit : event.hits)
            {
                CHECK(hit.target == event.target);
                hits.push_back(hit);
            }
            CHECK(hits.size() == event.hits.size());
            data.log->events.push_back({ .source = event.source, .target = event.target, .value = event.value,
                .type = event.type, .flags = event.flags, .reaction = event.reaction, .defeated = event.defeated,
                .first_flags = event.first_flags });
            return {};
        }
        static normal_effect handle(const definition_type& data, after_elemental_reaction& event,
            handle_context<skill_view>&, std::uint32_t = 0)
        {
            data.log->reactions.push_back(event.reaction.slot());
            data.log->reaction_events.push_back(event);
            return {};
        }
    };

    struct hand_log
    {
        std::vector<definition_id<givm::definition_category::card>> definitions;
        std::vector<bool> overflow;
        std::vector<bool> valid;
        std::vector<char> order;
    };

    struct discard_history_source
    {
        static constexpr auto category = givm::definition_category::history_summary;
        struct definition_type { hand_log* log; };
        hand_log* log;
        std::string_view name() const { return "DiscardHistory"; }
        history_summary_layout layout(const definition_compile_context&) const { return {}; }
        definition_type compile(definition_compile_context&) const { return { log }; }
        static void handle(const definition_type& data, history_summary_state,
            const hand_card_discarded&, const givm::table&, const definition_library&)
        {
            data.log->order.push_back('R');
        }
    };

    template<bool Gate>
    struct card_source
    {
        static constexpr auto category = givm::definition_category::card;
        struct definition_type { hand_log* log; normal_effect remove; };
        std::string_view source_name;
        hand_log* log;
        std::string_view name() const { return source_name; }
        auto card_dependencies() const
        {
            if constexpr(Gate) return std::array{ std::string_view{ "Retained" } };
            else return std::array<std::string_view, 0>{};
        }
        definition_type compile(definition_compile_context& context) const
        {
            if constexpr(Gate)
                return { log, context.add_normal_effect(discard_hand_card{
                    .definition = context.resolve_id<givm::definition_category::card>("Retained") }) };
            else return { log, {} };
        }
        static normal_effect handle(const definition_type& data, hand_card_discarded& event,
            handle_context<hand_card_view>& context, std::uint32_t = 0)
        {
            if(event.card != context.entity().id()) return {};
            if constexpr(Gate)
            {
                CHECK_FALSE(context.entity().is_valid());
                data.log->order.push_back('G');
                return context.invoke(data.remove);
            }
            else return {};
        }
    };

    struct hand_observer_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { hand_log* log; normal_effect create; };
        hand_log* log;
        std::string_view name() const { return "HandRecordObserver"; }
        auto card_dependencies() const
        {
            return std::array{ std::string_view{ "Gate" }, std::string_view{ "Retained" }, std::string_view{ "Overflow" } };
        }
        definition_type compile(definition_compile_context& context) const
        {
            const auto gate = context.resolve_id<givm::definition_category::card>("Gate");
            return { log, context.add_normal_effect(create_hand_card{ .definition = gate },
                discard_hand_card{ .definition = gate },
                deal_damage{ .target = { relative_player::self, 0 }, .value = 1, .type = damage_type::physical },
                create_hand_card{ .definition = context.resolve_id<givm::definition_category::card>("Retained") },
                create_hand_card{ .definition = context.resolve_id<givm::definition_category::card>("Overflow") },
                heal{ .target = { relative_player::self, 0 }, .value = 1 }) };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static normal_effect handle(const definition_type& data, round_started&,
            handle_context<skill_view>& context, std::uint32_t = 0)
        {
            return context.invoke(data.create);
        }
        static normal_effect handle(const definition_type& data, hand_card_discarded&,
            handle_context<skill_view>&, std::uint32_t = 0)
        {
            data.log->order.push_back('D');
            return {};
        }
        static normal_effect handle(const definition_type& data, after_damage&,
            handle_context<skill_view>&, std::uint32_t = 0)
        {
            data.log->order.push_back('X');
            return {};
        }
        static normal_effect handle(const definition_type& data, healed&,
            handle_context<skill_view>&, std::uint32_t = 0)
        {
            data.log->order.push_back('H');
            return {};
        }
        static normal_effect handle(const definition_type& data, hand_card_added& event,
            handle_context<skill_view>& context, std::uint32_t = 0)
        {
            const auto card = context.table()[event.card];
            data.log->definitions.push_back(card.definition_id());
            data.log->valid.push_back(card.is_valid());
            data.log->overflow.push_back(event.overflow);
            data.log->order.push_back(event.overflow ? 'O' : 'A');
            return {};
        }
    };
}

TEST_CASE("damage records aggregate within a segment and dispatch nonfatal targets before fatal targets", "[settlement][records]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    record_log log{ scenario::aggregate };
    const auto observer = givm::test::with_passive_skill(observer_source{ &log });
    const givm::test::initialized_character_source victim{ "RecordVictim", { .max_health = 10, .health = 10 } };
    const givm::test::initialized_character_source fragile{ "Fragile", { .max_health = 10, .health = 2 } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode, std::tuple{
        deal_damage{ .target = { relative_player::opponent, 0 }, .value = 2, .type = damage_type::physical },
        deal_damage{ .target = { relative_player::opponent, 1 }, .value = 1, .type = damage_type::physical,
            .flags = damage_flag_bits::normal_attack },
        deal_damage{ .target = { relative_player::opponent, 1 }, .value = 1, .type = damage_type::pyro,
            .flags = damage_flag_bits::elemental_skill },
        settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim, fragile);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    const auto id = ids.get_id<givm::definition_category::character>(victim.name());
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } },
        { .characters = { ids.get_id<givm::definition_category::character>(fragile.name()), id, id } });
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    CHECK(log.damage_targets == std::vector<std::size_t>{ 1, 0 });
    CHECK(log.damage_values == std::vector<std::uint32_t>{ 2, 2 });
    CHECK(log.defeated == std::vector<bool>{ false, true });
}

TEST_CASE("individual hits retain defeat ownership and respect the selected notification order", "[settlement][records][dying]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const bool chronological = GENERATE(false, true);
    record_log log{ scenario::individual };
    const auto observer = givm::test::with_passive_skill(observer_source{ &log });
    const givm::test::initialized_character_source victim{ "RecordVictim", { .max_health = 10, .health = 1 } };
    const givm::test::initialized_character_source reserve{ "Reserve", { .max_health = 10, .health = 10 } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        { .mode = mode, .settlement = chronological ? chronological_settlement : unmerged_settlement }, std::tuple{
            deal_damage{ .target = { relative_player::opponent, 0 }, .value = 1, .type = damage_type::physical },
            heal{ .target = { relative_player::self, 0 }, .value = 1 },
            deal_damage{ .target = { relative_player::opponent, 1 }, .value = 2, .type = damage_type::physical },
            deal_damage{ .target = { relative_player::opponent, 0 }, .value = 3, .type = damage_type::physical },
            settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim, reserve);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    load_deck(table, library, { .characters = { ids.get_id<definition_category::character>(observer.name()) } },
        { .characters = { ids.get_id<definition_category::character>(victim.name()),
            ids.get_id<definition_category::character>(reserve.name()) } });
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    CHECK(log.order == (chronological ? std::vector{ 3, 1, 3, 3 } : std::vector{ 1, 3, 3, 3 }));
    CHECK(log.damage_targets == std::vector<std::size_t>{ 0, 1, 0 });
    CHECK(log.damage_values == std::vector<std::uint32_t>{ 1, 2, 3 });
    CHECK(log.defeated == std::vector<bool>{ true, false, false });
    CHECK(table[player_id{ 1 }].state().active_character == target(1));
}

TEST_CASE("damage summaries retain the first recorded source for each target until settlement", "[settlement][records][source]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const damage_source_id first_source = skill_id{ source, 0 };
    const character_id ally{ player_id{ 0 }, 1 };
    const damage_source_id later_source = ally;
    attribution_log log{ .first_segment = {
        damage{ .source = first_source, .target = target(0), .value = 1, .type = damage_type::physical },
        damage{ .source = later_source, .target = target(0), .value = 3, .type = damage_type::physical } } };
    const auto check = [&](std::initializer_list<after_damage> expected, std::uint32_t health = 10,
        settlement_fn settlement = official_settlement)
    {
        const auto observer = givm::test::with_passive_skill(attribution_observer_source{ &log });
        const givm::test::initialized_character_source victim{ "AttributionVictim", { .max_health = 10, .health = health } };
        const auto [library, ids] = givm::test::compile_definitions_with_program({ .mode = mode, .settlement = settlement },
            std::tuple{ start_round{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim);
        givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
        const auto id = ids.get_id<givm::definition_category::character>(victim.name());
        load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()), id } },
            { .characters = { id, id } });
        executor_driver execution;
        execution.start(library, table);
        finish(execution, library, table);
        REQUIRE(log.events.size() == expected.size());
        REQUIRE(log.hits.size() == expected.size());
        std::size_t i = 0;
        for(const auto& summary : expected)
        {
            CAPTURE(i);
            const auto& event = log.events[i++];
            CHECK(event.source == summary.source);
            CHECK(event.target == summary.target);
            CHECK(event.value == summary.value);
            CHECK(event.type == summary.type);
            CHECK(event.flags.value() == summary.flags.value());
            CHECK(event.reaction == summary.reaction);
            CHECK(event.defeated == summary.defeated);
        }
    };

    SECTION("different sources merge into one summary")
    {
        check({ { first_source, target(0), 4, damage_type::physical, {} } });
    }
    SECTION("a zero damage first hit establishes the source")
    {
        log.first_segment[0].value = 0;
        check({ { first_source, target(0), 3, damage_type::physical, {} } });
        REQUIRE(log.hits[0].size() == 2);
        CHECK(log.hits[0][0].value == 0);
        CHECK(log.hits[0][1].source == later_source);
    }
    SECTION("a lethal later hit preserves the first source")
    {
        log.first_segment[1].value = 9;
        check({ { first_source, target(0), 10, damage_type::physical, {}, {}, true } });
    }
    SECTION("each target retains its own first source")
    {
        log.first_segment.insert(log.first_segment.begin() + 1,
            damage{ .source = later_source, .target = target(1), .value = 2, .type = damage_type::physical });
        log.first_segment.push_back(damage{ .source = first_source, .target = target(1), .value = 1, .type = damage_type::physical });
        check({ { first_source, target(0), 4, damage_type::physical, {} },
            { later_source, target(1), 3, damage_type::physical, {} } });
        REQUIRE(log.hits[0].size() == 2);
        REQUIRE(log.hits[1].size() == 2);
        CHECK(log.hits[0][0].value == 1);
        CHECK(log.hits[0][1].value == 3);
        CHECK(log.hits[0][1].source == later_source);
        CHECK(log.hits[1][0].value == 2);
        CHECK(log.hits[1][1].value == 1);
        CHECK(log.hits[1][1].source == first_source);
    }
    SECTION("a settlement point controls the attribution and damage totals of its segments")
    {
        log.first_segment.pop_back();
        log.next_segment = {
            damage{ .source = later_source, .target = target(0), .value = 2, .type = damage_type::physical },
            damage{ .source = first_source, .target = target(0), .value = 1, .type = damage_type::physical } };
        SECTION("end segment")
        {
            const after_damage summary{ first_source, target(0), 4, damage_type::physical, {} };
            check({ summary, summary });
            for(const auto& hits : log.hits)
            {
                REQUIRE(hits.size() == 3);
                CHECK(hits[1].source == later_source);
                CHECK(hits[2].source == first_source);
            }
        }
        SECTION("one settlement with separate segment summaries")
        {
            log.separate_summaries = true;
            check({ { first_source, target(0), 1, damage_type::physical, {} },
                { later_source, target(0), 3, damage_type::physical, {} } });
            CHECK(log.hits[0].size() == 1);
            CHECK(log.hits[1].size() == 2);
        }
        SECTION("a custom summary selects only skill hits across segments")
        {
            log.next_segment[1].value = 3;
            check({ { first_source, target(0), 4, damage_type::physical, {} } }, 10,
                [](settlement_view input, settlement_writer& output)
                {
                    if(input.segment_count() != 2) return official_settlement(input, output);
                    auto hits = input.records() | std::views::filter([](settlement_record record)
                    {
                        return record.holds<damage_hit>() && record.get<damage_hit>().source.holds<skill_id>();
                    });
                    output.broadcast(output.make_after_damage(hits));
                });
            REQUIRE(log.hits[0].size() == 2);
            CHECK(log.hits[0][0].value == 1);
            CHECK(log.hits[0][1].value == 3);
        }
        SECTION("two settlements")
        {
            log.settle_between = true;
            check({ { first_source, target(0), 1, damage_type::physical, {} },
                { later_source, target(0), 3, damage_type::physical, {} } });
        }
    }
    SECTION("two plus one damage shares a total but only the second segment reports defeat")
    {
        log.first_segment = { damage{ .source = first_source, .target = target(0), .value = 2, .type = damage_type::physical } };
        log.next_segment = { damage{ .source = later_source, .target = target(0), .value = 1, .type = damage_type::physical } };
        check({ { first_source, target(0), 3, damage_type::physical, {} },
            { first_source, target(0), 3, damage_type::physical, {}, {}, true } }, 3);
        for(const auto& hits : log.hits)
        {
            REQUIRE(hits.size() == 2);
            CHECK_FALSE(hits[0].defeated);
            CHECK(hits[1].defeated);
        }
    }
    SECTION("custom defeat attribution leaves the original hits intact")
    {
        const after_damage summary{ first_source, target(0), 4, damage_type::physical, {} };
        check({ summary, summary.with_defeated(true) }, 4, [](settlement_view input, settlement_writer& output)
        {
            const auto records = input.records();
            if(records.empty() || !records.front().holds<damage_hit>()) return official_settlement(input, output);
            REQUIRE(records.size() == 2);
            CHECK_FALSE(output.make_after_damage(records.front()).defeated);
            CHECK(output.make_after_damage(records.back()).defeated);
            const auto automatic = output.make_after_damage(records);
            CHECK(automatic.defeated);
            const auto shared = output.make_after_damage_without_defeat(records);
            CHECK_FALSE(shared.defeated);
            const auto lethal = shared.with_defeated(true);
            CHECK_FALSE(shared.defeated);
            output.send(skill_id{ source, 0 }, shared);
            output.broadcast(lethal);
            output.ensure_active_characters_alive();
        });
        for(const auto& hits : log.hits)
        {
            REQUIRE(hits.size() == 2);
            CHECK_FALSE(hits.front().defeated);
            CHECK(hits.back().defeated);
            CHECK(hits.back().source == later_source);
        }
    }
    SECTION("each segment orders both players' targets by first hit with defeated targets last")
    {
        log.first_segment = {
            damage{ .source = first_source, .target = target(0), .value = 1, .type = damage_type::physical },
            damage{ .source = first_source, .target = ally, .value = 1, .type = damage_type::physical },
            damage{ .source = later_source, .target = target(1), .value = 2, .type = damage_type::physical,
                .flags = damage_flag_bits::normal_attack } };
        log.next_segment = {
            damage{ .source = later_source, .target = target(0), .value = 9, .type = damage_type::physical },
            damage{ .source = first_source, .target = target(1), .value = 3, .type = damage_type::pyro,
                .flags = damage_flag_bits::elemental_skill },
            damage{ .source = later_source, .target = ally, .value = 2, .type = damage_type::physical } };
        const after_damage allied{ first_source, ally, 3, damage_type::physical, {} };
        const after_damage mixed{ later_source, target(1), 5, damage_type_mask{ damage_type::physical } | damage_type::pyro,
            damage_flags{ damage_flag_bits::normal_attack } | damage_flag_bits::elemental_skill };
        check({ { first_source, target(0), 10, damage_type::physical, {} }, allied, mixed,
            mixed, allied, { first_source, target(0), 10, damage_type::physical, {}, {}, true } });
    }
}

TEST_CASE("skill damage attribution needs a compatible source and its own flags", "[settlement][records][source]")
{
    constexpr damage_flags flags = damage_flag_bits::skill_damage;
    CHECK(skill_damage_character(source, flags) == source);
    CHECK(skill_damage_character(skill_id{ source, 1 }, flags) == source);
    CHECK(skill_damage_character(attachment_id{ source, 2 }, flags) == source);
    CHECK_FALSE(skill_damage_character(attachment_id{ source, 2 }, {}));
    CHECK_FALSE(skill_damage_character(summon_id{ source.player_id(), 0 }, flags));
}

TEST_CASE("reaction damage uses the owner of a skill hit without changing the original source", "[settlement][records][reaction]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const auto skill_damage = GENERATE(false, true);
    const skill_id skill{ source, 0 };
    const damage_flags flags = skill_damage ? damage_flags{ damage_flag_bits::skill_damage } : damage_flags{};
    attribution_log log{
        .first_segment = { damage{ .source = skill, .target = target(0), .value = 1, .type = damage_type::electro, .flags = flags } },
        .next_segment = { damage{ .source = source, .target = target(0), .value = 1, .type = damage_type::physical,
            .flags = damage_flag_bits::skill_damage } } };
    const auto observer = givm::test::with_passive_skill(attribution_observer_source{ &log });
    const givm::test::initialized_character_source victim{ "Victim", { .max_health = 10, .health = 10, .aura = element_aura::hydro } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ start_round{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    const auto id = ids.get_id<definition_category::character>(victim.name());
    load_deck(table, library, { .characters = { ids.get_id<definition_category::character>(observer.name()) } },
        { .characters = { id, id } });
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    REQUIRE(log.reaction_events.size() == 1);
    const auto& reaction = log.reaction_events.front();
    CHECK(reaction.reaction.slot() == elemental_reaction::electro_charged);
    CHECK(reaction.source == skill);
    CHECK(reaction.source_player() == source.player_id());
    CHECK(reaction.flags.value() == flags.value());
    REQUIRE(log.events.size() == 3);
    for(const auto& event : log.events)
    {
        if(event.target == target(0))
        {
            CHECK(event.source == skill);
            CHECK(event.first_flags.value() == flags.value());
            CHECK(event.flags.contains(damage_flag_bits::skill_damage));
        }
        else
        {
            CHECK(event.target == target(1));
            CHECK(event.source == (skill_damage ? damage_source_id{ source } : damage_source_id{ skill }));
            CHECK(event.first_flags.value() == damage_flags{ damage_flag_bits::reaction_damage }.value());
        }
    }
    CHECK(table[target(1)].state().health == 9);
}

TEST_CASE("copied damage notifications isolate nested damage to the same target", "[settlement][records][nested]")
{
    attribution_log log{ .first_segment = {
        damage{ .source = skill_id{ source, 0 }, .target = target(0), .value = 4, .type = damage_type::physical } } };
    const auto observer = givm::test::with_passive_skill(attribution_observer_source{ &log });
    const givm::test::initialized_character_source victim{ "Victim" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(compile_mode::observed, std::tuple{
        deal_damage{ .target = { relative_player::opponent, 0 }, .value = 2, .type = damage_type::physical },
        end_segment{}, start_round{},
        deal_damage{ .target = { relative_player::opponent, 0 }, .value = 1, .type = damage_type::physical },
        settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    load_deck(table, library, { .characters = { ids.get_id<definition_category::character>(observer.name()) } },
        { .characters = { ids.get_id<definition_category::character>(victim.name()) } });
    executor_driver execution;
    execution.start(library, table);
    for(int i = 0; i != 3; ++i)
        REQUIRE(execution.advance(library, table, zero_random) == execution_state::health_reduced);
    REQUIRE(log.events.size() == 1);
    CHECK(log.events[0].value == 3);
    auto copy = execution;
    auto copy_table = table;
    const auto resume = [&](executor_driver& branch, givm::table& state)
    {
        log.events.clear();
        log.hits.clear();
        finish(branch, library, state);
        REQUIRE(log.events.size() == 2);
        CHECK(log.events[0].value == 4);
        CHECK(log.events[0].source == skill_id{ source, 0 });
        CHECK(log.events[1].value == 3);
        CHECK(log.events[1].source == source);
        REQUIRE(log.hits[0].size() == 1);
        CHECK(log.hits[0][0].value == 4);
        REQUIRE(log.hits[1].size() == 2);
        CHECK(log.hits[1][0].value == 2);
        CHECK(log.hits[1][1].value == 1);
        CHECK(state[target(0)].state().health == 3);
    };
    resume(execution, table);
    resume(copy, copy_table);
}

TEST_CASE("damage notifications share reactions across segments without replaying reaction events", "[settlement][records][reaction]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const auto aura = GENERATE(element_aura::dendro, element_aura::cryo_dendro);
    attribution_log log{
        .first_segment = { damage{ .source = source, .target = target(0), .value = 2, .type = damage_type::pyro } },
        .next_segment = { damage{ .source = source, .target = target(0), .value = 1, .type = damage_type::pyro } } };
    const auto observer = givm::test::with_passive_skill(attribution_observer_source{ &log });
    const givm::test::initialized_character_source victim{ "Victim", { .max_health = 10, .health = 10, .aura = aura } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ start_round{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    load_deck(table, library, { .characters = { ids.get_id<definition_category::character>(observer.name()) } },
        { .characters = { ids.get_id<definition_category::character>(victim.name()) } });
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    const bool melt = aura == element_aura::cryo_dendro;
    CHECK(log.reactions == (melt ? std::vector{ elemental_reaction::melt, elemental_reaction::burning }
        : std::vector{ elemental_reaction::burning }));
    REQUIRE(log.events.size() == 2);
    for(const auto& event : log.events)
    {
        CHECK(event.value == (melt ? 6 : 4));
        CHECK(event.reaction[elemental_reaction::burning]);
        CHECK(event.reaction[elemental_reaction::melt] == melt);
        CHECK(event.reaction.count() == log.reactions.size());
    }
}

TEST_CASE("first elemental hits and swirls use hit order and the source of each swirl", "[settlement][records][reaction]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const deck_card_id card{ player_id{ 0 }, 0 };
    const skill_id skill{ source, 0 };
    attribution_log log{
        .first_segment = { damage{ .source = card, .target = target(0), .value = 1, .type = damage_type::anemo } },
        .next_segment = {
            damage{ .source = card, .target = target(0), .value = 1, .type = damage_type::pyro },
            damage{ .source = skill, .target = target(0), .value = 1, .type = damage_type::anemo },
            damage{ .source = source, .target = target(0), .value = 1, .type = damage_type::cryo },
            damage{ .source = source, .target = target(0), .value = 1, .type = damage_type::anemo } } };
    const auto observer = givm::test::with_passive_skill(attribution_observer_source{ &log });
    const givm::test::initialized_character_source victim{ "Victim", { .max_health = 10, .health = 10, .aura = element_aura::electro } };
    const givm::test::named_definition_source<definition_category::card> trigger{ "Trigger" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ start_round{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim, trigger);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    load_deck(table, library, { .cards = { ids.get_id<definition_category::card>(trigger.name()) },
        .characters = { ids.get_id<definition_category::character>(observer.name()) } },
        { .characters = { ids.get_id<definition_category::character>(victim.name()) } });
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    CHECK(log.reactions == std::vector{ elemental_reaction::swirl_electro, elemental_reaction::swirl_pyro, elemental_reaction::swirl_cryo });
    REQUIRE(log.events.size() == 2);
    for(const auto& hits : log.hits)
    {
        REQUIRE(hits.size() == 5);
        CHECK(hits[0].source == card);
        CHECK(hits[0].type == damage_type::anemo);
        CHECK(hits[1].type == damage_type::pyro);
        CHECK(hits[2].source == skill);
        CHECK(hits[2].type == damage_type::anemo);
        CHECK(hits[3].type == damage_type::cryo);
        CHECK(hits[4].source == source);
        CHECK(hits[4].type == damage_type::anemo);
        CHECK_FALSE(hits[1].reaction);
        CHECK_FALSE(hits[3].reaction);
        for(std::size_t i = 0; i != 3; ++i)
        {
            REQUIRE(hits[2 * i].reaction);
            CHECK((*hits[2 * i].reaction).slot() == log.reactions[i]);
        }
    }
}

TEST_CASE("segment sealing revisits saved characters killed by later dying responses", "[settlement][dying]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const bool merge = GENERATE(false, true);
    record_log log{ scenario::repeat_dying };
    const auto observer = givm::test::with_passive_skill(observer_source{ &log });
    const givm::test::initialized_character_source victim{ "RecordVictim", { .max_health = 10, .health = 1 } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        { .mode = mode, .settlement = merge ? official_settlement : unmerged_settlement }, std::tuple{
            deal_damage{ .target = { relative_player::opponent, 0 }, .value = 1, .type = damage_type::physical },
            deal_damage{ .target = { relative_player::opponent, 1 }, .value = 1, .type = damage_type::physical },
            settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    const auto id = ids.get_id<givm::definition_category::character>(victim.name());
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } },
        { .characters = { id, id, id } });
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    CHECK(log.dying == std::vector<std::size_t>{ 0, 1, 0 });
    if(merge)
    {
        CHECK(log.damage_targets == std::vector<std::size_t>{ 1, 0 });
        CHECK(log.damage_values == std::vector<std::uint32_t>{ 1, 3 });
        CHECK(log.defeated == std::vector<bool>{ false, true });
    }
    else
    {
        CHECK(log.damage_targets == std::vector<std::size_t>{ 0, 1, 0 });
        CHECK(log.damage_values == std::vector<std::uint32_t>{ 1, 1, 2 });
        CHECK(log.defeated == std::vector<bool>{ false, false, true });
    }
    CHECK(log.calculations == 0);
    CHECK(log.healed_values == std::vector<std::uint32_t>{ 2, 1 });
    CHECK_FALSE(table[target(0)].state().alive);
    CHECK(table[target(1)].state().alive);
}

TEST_CASE("characters entering during segment sealing can contribute new pending damage records", "[settlement][dying][enter]")
{
    record_log log{ scenario::enter_dying };
    const auto observer = givm::test::with_passive_skill(observer_source{ &log });
    const givm::test::initialized_character_source victim{ "RecordVictim", { .max_health = 10, .health = 1 } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(compile_mode::normal, std::tuple{
        deal_damage{ .target = { relative_player::opponent, 0 }, .value = 1, .type = damage_type::physical },
        settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    const auto id = ids.get_id<givm::definition_category::character>(victim.name());
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } },
        { .characters = { id, id } });
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    CHECK(table[player_id{ 1 }].characters<false>().size() == 3);
    CHECK(log.dying == std::vector<std::size_t>{ 0, 2 });
    CHECK(log.damage_targets == std::vector<std::size_t>{ 0, 2 });
    CHECK(log.defeated == std::vector<bool>{ false, true });
}

TEST_CASE("revival bypasses healing modifiers and preserves the segment defeat fact", "[settlement][heal][revive]")
{
    record_log log{ scenario::revive };
    const auto observer = givm::test::with_passive_skill(observer_source{ &log });
    const givm::test::initialized_character_source victim{ "RecordVictim", { .max_health = 10, .health = 1 } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(compile_mode::normal, std::tuple{
        deal_damage{ .target = { relative_player::opponent, 0 }, .value = 1, .type = damage_type::physical },
        heal{ .target = { relative_player::self, 0 }, .value = 1 },
        settle{}, end_game{ game_result::both_loss } }, std::tuple{}, observer, victim);
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source }, { .active_character = target(0) } };
    const auto id = ids.get_id<givm::definition_category::character>(victim.name());
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } },
        { .characters = { id, id } });
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    CHECK(log.calculations == 1);
    CHECK(log.healed_values == std::vector<std::uint32_t>{ 0, 2 });
    CHECK(log.healed_kinds == std::vector{ healing_kind::normal, healing_kind::revive });
    CHECK(log.order == std::vector<int>{ 1, 2, 1, 3 });
    CHECK(log.defeated == std::vector<bool>{ true });
    CHECK(table[player_id{ 1 }].state().active_character == target(0));
}

TEST_CASE("hand entry notifications can include removed cards or filter by segment-end presence", "[settlement][hand]")
{
    constexpr settlement_fn present_only = [](settlement_view input, settlement_writer& output)
    {
        for(const auto record : input.records())
        {
            if(record.kind() == settlement_record_kind::hand_entry && !record.in_hand_at_segment_end()) continue;
            if(record.holds<damage_hit>()) output.broadcast(output.make_after_damage(record));
            else if(record.holds<hand_card_discarded>())
            {
                CHECK(record.kind() == settlement_record_kind::broadcast);
                const auto event = record.get<hand_card_discarded>();
                output.dispatch(event, [&](auto& pending)
                {
                    // Only unconditional delivery reaches a card that already left the hand.
                    output.send(event.card, event);
                    output.send(event.card, event, response_filter::valid);
                    output.send(event.card, event, response_filter::unconditional);
                    pending.record_history();
                });
            }
            else output.forward(record);
        }
    };
    const auto settlement = GENERATE_COPY(&official_settlement, &unmerged_settlement, &chronological_settlement, present_only);
    hand_log log;
    const auto observer = givm::test::with_passive_skill(hand_observer_source{ &log });
    const auto [library, ids] = givm::test::compile_definitions_with_program({ .mode = compile_mode::normal, .settlement = settlement },
        std::tuple{ start_round{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{},
        observer, discard_history_source{ &log }, card_source<true>{ "Gate", &log }, card_source<false>{ "Retained", &log },
        card_source<false>{ "Overflow", &log });
    givm::table table{ { .self_player = player_id{ 0 } }, { .active_character = source, .hand_limit = 1 }, {} };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } }, {});
    executor_driver execution;
    execution.start(library, table);
    finish(execution, library, table);
    const auto gate = ids.get_id<definition_category::card>("Gate");
    const auto retained = ids.get_id<definition_category::card>("Retained");
    const auto overflow = ids.get_id<definition_category::card>("Overflow");
    if(settlement == chronological_settlement)
    {
        CHECK(log.definitions == std::vector{ gate, retained, overflow });
        CHECK(log.overflow == std::vector<bool>{ false, false, true });
        CHECK(log.order == std::vector<char>{ 'A', 'R', 'G', 'R', 'D', 'D', 'X', 'A', 'O', 'H' });
    }
    else if(settlement == present_only)
    {
        CHECK(log.definitions == std::vector{ retained });
        CHECK(log.overflow == std::vector<bool>{ false });
        CHECK(log.order == std::vector<char>{ 'G', 'R', 'D', 'R', 'D', 'X', 'A', 'H' });
    }
    else
    {
        CHECK(log.definitions == std::vector{ retained, overflow });
        CHECK(log.overflow == std::vector<bool>{ false, true });
        CHECK(log.order == std::vector<char>{ 'R', 'G', 'R', 'D', 'D', 'H', 'A', 'O', 'X' });
    }
    CHECK(log.valid == std::vector<bool>(log.definitions.size(), false));
    CHECK(table[player_id{ 0 }].hand_card_count() == 0);
}
}
