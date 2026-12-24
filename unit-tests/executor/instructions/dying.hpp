#include <array>
#include <cstdint>
#include <ranges>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::dying
{
namespace
{
    constexpr givm::character_id attacker{ givm::player_id{ 0 }, 0 };
    constexpr givm::character_id victim{ givm::player_id{ 1 }, 0 };

    struct dying_log
    {
        bool revive = false;
        bool pause = false;
        bool pause_defeat = false;
        std::vector<int> order;
        std::vector<int> cleanup;
        std::vector<givm::character_id> defeated;
        std::vector<std::uint32_t> after_health;
        std::vector<givm::character_id> status_hits;
        std::size_t resumed_defeats = 0;
        std::size_t attachment_completions = 0;
    };

    struct defeat_status
    {
        static constexpr auto category = givm::definition_category::combat_status;
        struct definition_type { dying_log* log; };
        dying_log* log;
        std::string_view name() const { return "DefeatStatus"; }
        definition_type compile(givm::definition_compile_context&) const { return { log }; }
        static givm::normal_effect handle(const definition_type& data,
            givm::after_damage& event, givm::handle_context<givm::combat_status_view>&, std::uint32_t = 0)
        {
            data.log->status_hits.push_back(event.target);
            return {};
        }
    };

    struct revival_attachment
    {
        static constexpr auto category = givm::definition_category::attachment;
        struct definition_type
        {
            dying_log* log;
            givm::immediate_effect entry;
            givm::normal_effect on_defeat;
            givm::normal_effect remove;
        };
        dying_log* log;
        std::string_view name() const { return "RevivalAttachment"; }
        auto combat_status_dependencies() const { return std::array{ std::string_view{ "DefeatStatus" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto entry = log->pause
                ? context.add_immediate_effect(std::tuple{ givm::replace_cards{ givm::player_id{ 0 } }, givm::heal{} })
                : context.add_immediate_effect(std::tuple{ givm::heal{} });
            return { log, entry, context.add_normal_effect(
                givm::add_combat_status{ .definition = context.resolve_id<givm::definition_category::combat_status>("DefeatStatus") },
                givm::return_response{ 1 }), context.add_normal_effect(givm::remove_attachment{}) };
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::character_will_be_defeated& event, givm::handle_context<givm::attachment_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            CHECK(self.character().id() == event.target);
            CHECK(self.character().state().health == 0);
            CHECK(self.character().state().energy == 2);
            CHECK(self.is_valid());
            data.log->order.push_back(2);
            if(not data.log->revive) return {};
            return context.invoke(data.entry, givm::heal_input{ std::array{ givm::heal_input::item{ .source = self.id(), .target = event.target, .value = 2 , .kind = givm::healing_kind::prevent_defeat} } });
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::after_damage& event, givm::handle_context<givm::attachment_view>& context, std::uint32_t index = 0)
        {
            const auto self = context.entity();
            CHECK(self.is_valid());
            CHECK(self.character().id() == event.target);
            if(not event.defeated)
            {
                ++data.log->attachment_completions;
                CHECK(self.character().state().health == 2);
                return {};
            }
            CHECK_FALSE(self.character().state().alive);
            CHECK(event.source == attacker);
            CHECK(event.reaction[givm::elemental_reaction::vaporize] == data.log->pause_defeat);
            REQUIRE(event.hits.size() == 1);
            CHECK(event.hits[0].defeated);
            CHECK(event.hits[0].target == victim);
            CHECK(event.hits[0].source == attacker);
            CHECK(event.hits[0].value == event.value);
            data.log->cleanup.push_back(index);
            if(index == 0) return context.invoke(data.on_defeat);
            return context.invoke(data.remove, givm::remove_attachment_input{ self.id() });
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::attachment_removed& event, givm::handle_context<givm::attachment_view>& context, std::uint32_t = 0)
        {
            CHECK(event.attachment == context.entity().id());
            CHECK_FALSE(context.entity().is_valid());
            data.log->cleanup.push_back(2);
            return {};
        }
    };

    struct dying_observer
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            dying_log* log;
            givm::normal_effect attach;
            givm::optional_definition_id<givm::definition_category::attachment> attachment;
            givm::normal_effect defeat;
        };
        dying_log* log;
        std::string_view name() const { return "DyingObserver"; }
        auto attachment_dependencies() const { return std::array{ std::string_view{ "RevivalAttachment" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log, context.add_normal_effect(std::tuple{ givm::attach{} }),
                context.resolve_id<givm::definition_category::attachment>("RevivalAttachment"),
                log->pause_defeat ? context.add_normal_effect(givm::replace_cards{ givm::player_id{ 0 } }, givm::return_response{ 1 })
                    : givm::normal_effect{} };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::round_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            return context.invoke(data.attach, givm::attach_input{
                .target = victim, .definition = data.attachment.get(), .state = { 1 } });
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::character_will_be_defeated& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            CHECK(event.target == victim);
            const auto target = context.table()[event.target];
            CHECK(target.state().health == 0);
            CHECK(target.state().energy == 2);
            CHECK(std::ranges::distance(target.attachments()) == 1);
            data.log->order.push_back(1);
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::attachment_removed&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            data.log->cleanup.push_back(3);
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::after_damage& event, givm::handle_context<givm::skill_view>& context, std::uint32_t index = 0)
        {
            if(index == 1)
            {
                REQUIRE(event.hits.size() == 1);
                const auto& hit = event.hits.front();
                CHECK(hit.defeated);
                CHECK(hit.target == victim);
                CHECK(hit.type == givm::damage_type::pyro);
                REQUIRE(hit.reaction);
                CHECK((*hit.reaction).slot() == givm::elemental_reaction::vaporize);
                ++data.log->resumed_defeats;
                return {};
            }
            data.log->after_health.push_back(context.table()[event.target].state().health);
            if(not event.defeated) return {};
            data.log->cleanup.push_back(4);
            CHECK(event.target == victim);
            const auto target = context.table()[event.target];
            CHECK(target.state().health == 0);
            CHECK(target.state().energy == 0);
            CHECK(target.state().aura == givm::element_aura::none);
            CHECK(target.attachments().empty());

            data.log->defeated.push_back(event.target);
            if(data.log->pause_defeat) return context.invoke(data.defeat);
            return {};
        }

    };

    struct armed_victim
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { dying_log* log; givm::normal_effect setup; givm::normal_effect remove; };
        dying_log* log;
        bool remove_first;
        std::string_view name() const { return "ArmedVictim"; }
        auto attachment_dependencies() const
        {
            return std::array<std::string_view, 2>{ "RevivalAttachment", "Persistent" };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log, context.add_normal_effect(
                givm::add_attachment{ .definition = context.resolve_id<givm::definition_category::attachment>("RevivalAttachment") },
                givm::add_attachment{ .definition = context.resolve_id<givm::definition_category::attachment>("Persistent") }),
                remove_first ? context.add_normal_effect(givm::remove_attachment{}) : givm::normal_effect{} };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 3, .health = 1, .energy = 2 };
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::round_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t)
        {
            return context.invoke(data.setup);
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::after_damage& event, givm::handle_context<givm::skill_view>& context, std::uint32_t)
        {
            const auto character = context.entity().character();
            CHECK(event.defeated);
            CHECK(event.target == character.id());
            CHECK_FALSE(character.state().alive);
            data.log->cleanup.push_back(-1);
            auto attachments = character.attachments();
            REQUIRE(std::ranges::distance(attachments) == 2);
            if(data.remove) return context.invoke(data.remove, givm::remove_attachment_input{ attachments.front().id() });
            return {};
        }
    };

    template<bool CollectFirst>
    void notify_attachments(givm::settlement_view input, givm::settlement_writer& output)
    {
        for(auto record : input.records())
        {
            if(record.holds<givm::attachment_removed>())
            {
                const auto event = record.get<givm::attachment_removed>();
                output.dispatch(event, [&](auto& pending)
                {
                    output.send(event.attachment, event, givm::response_filter::unconditional);
                    pending.record_history();
                });
                continue;
            }
            if(not record.holds<givm::damage_hit>())
            {
                output.forward(record);
                continue;
            }
            const auto damage = output.make_after_damage(record);
            if(not damage.defeated)
            {
                output.broadcast(damage);
                continue;
            }
            if constexpr(CollectFirst)
            {
                output.dispatch(damage, [&](auto& pending)
                {
                    for(auto attachment : input.table()[damage.target].attachments())
                        output.send(attachment.id(), damage, givm::response_filter::valid);
                    pending.record_history();
                });
            }
            else
            {
                output.dispatch(damage, [](auto&) {}, [](givm::responder_collector<givm::after_damage>& collect)
                {
                    REQUIRE(collect.event().hits.size() == 1);
                    CHECK(collect.event().hits.front().defeated);
                    for(auto attachment : collect.table()[collect.event().target].attachments())
                        collect.add(attachment, givm::response_filter::valid);
                });
                output.broadcast(damage);
            }
            output.ensure_active_characters_alive();
        }
    }

    struct zero_random { std::uint32_t operator()() const { return 0; } };
}

TEST_CASE("the defeated skill acts before attachments and may remove a pending responder", "[dying][defeat]")
{
    const auto settlement = GENERATE(&givm::official_settlement, &givm::unmerged_settlement, &givm::chronological_settlement);
    const bool remove_first = GENERATE(false, true);
    dying_log log;
    const auto target = givm::test::with_passive_skill(armed_victim{ &log, remove_first });
    const givm::test::initialized_character_source other{ "Other" };
    const givm::test::named_definition_source<givm::definition_category::attachment> persistent{ "Persistent" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        { .mode = givm::compile_mode::normal, .settlement = settlement }, std::tuple{
            givm::start_round{}, givm::settle{},
            givm::deal_damage{ .target = { givm::relative_player::opponent, 0 }, .value = 1, .type = givm::damage_type::physical },
            givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        target, other, revival_attachment{ &log }, defeat_status{ &log }, persistent);
    const auto other_id = ids.get_id<givm::definition_category::character>(other.name());
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = attacker }, { .active_character = victim } };
    load_deck(table, library, { .characters = { other_id } },
        { .characters = { ids.get_id<givm::definition_category::character>(target.name()), other_id } });
    givm_test::executor_driver execution;
    execution.start(library, table);
    zero_random random;
    REQUIRE(givm_test::advance_selecting_first_alive(execution, library, table, random) == givm::execution_state::finished);
    CHECK(log.cleanup == (remove_first ? std::vector{ -1, 2 } : std::vector{ -1, 0, 1, 2 }));
    auto remaining = table[victim].attachments();
    REQUIRE(std::ranges::distance(remaining) == 1);
    CHECK(remaining.front().definition_id() == ids.get_id<givm::definition_category::attachment>(persistent.name()));
}

TEST_CASE("dying broadcasts allow the target's attachment to revive before defeat and cleanup", "[dying]")
{
    const bool observed = GENERATE(false, true);
    const bool revive = GENERATE(false, true);
    const bool has_reserve = GENERATE(false, true);
    dying_log log{ .revive = revive };
    const revival_attachment attachment{ &log };
    const auto observer = givm::test::with_passive_skill(dying_observer{ &log });
    const givm::test::initialized_character_source target{ "DyingTarget",
        { .max_health = 10, .max_energy = 3, .health = 1, .energy = 2 } };
    const std::array damages{ givm::deal_damage{ .source = givm::relative_character_target{ givm::relative_player::self, 0 }, .target = givm::relative_character_target{ givm::relative_player::opponent, 0 },
        .value = 1, .type = givm::damage_type::physical } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        observed ? givm::compile_mode::observed : givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, damages[0],
            givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        observer, target, attachment, defeat_status{ &log });
    const auto target_id = ids.get_id<givm::definition_category::character>(target.name());
    givm::linked_deck defenders{ .characters = { target_id } };
    if(has_reserve) defenders.characters.push_back(target_id);
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } }, defenders);
    givm_test::executor_driver executor;
    executor.start(library, table);
    zero_random random;
    auto state = executor.advance(library, table, random);
    if(observed)
    {
        REQUIRE(state == givm::execution_state::health_reduced);
        CHECK(log.order.empty());
        CHECK(table[victim].state().health == 0);
        CHECK(table[victim].state().energy == 2);
        CHECK(std::ranges::distance(table[victim].attachments()) == 1);
        state = executor.advance(library, table, random);
    }
    if(not revive && has_reserve)
    {
        REQUIRE(givm_test::is_active_character_selection(state));
        const auto view = executor.view_in<givm::execution_state::active_character_selection1>();
        CHECK(view.player() == victim.player_id());
        CHECK(view.selection_validate(table, victim) == givm::active_character_selection_validation::defeated_character);
        executor.submitted(view.select(library, table, random, { victim.player_id(), 1 }));
        state = executor.advance(library, table, random);
    }
    REQUIRE(state == givm::execution_state::finished);
    CHECK(log.order == std::vector<int>{ 1, 2 });
    const bool terminated = not revive && not has_reserve;
    CHECK(executor.view_in<givm::execution_state::finished>().result()
        == (terminated ? givm::game_result::player_0_win : givm::game_result::both_loss));
    CHECK(table[victim].state().health == (revive ? 2 : 0));
    CHECK(table[victim].state().energy == (revive ? 2 : 0));
    CHECK(std::ranges::distance(table[victim].attachments()) == (revive || terminated ? 1 : 0));
    CHECK(log.attachment_completions == (revive ? 1 : 0));
    CHECK(log.cleanup == (not revive && has_reserve ? std::vector{ 0, 1, 2, 3, 4 } : std::vector<int>{}));
    CHECK(log.defeated == (not revive && has_reserve ? std::vector{ victim } : std::vector<givm::character_id>{}));
    CHECK(log.after_health == (terminated ? std::vector<std::uint32_t>{} : std::vector<std::uint32_t>{ revive ? 2u : 0u }));
}

TEST_CASE("dying response inputs survive suspension and independent executor copies", "[dying][copy]")
{
    const bool observed = GENERATE(false, true);
    dying_log log{ .revive = true, .pause = true };
    const revival_attachment attachment{ &log };
    const auto observer = givm::test::with_passive_skill(dying_observer{ &log });
    const givm::test::initialized_character_source target{ "DyingTarget",
        { .max_health = 10, .max_energy = 3, .health = 1, .energy = 2 } };
    const std::array damages{ givm::deal_damage{ .source = givm::relative_character_target{ givm::relative_player::self, 0 }, .target = givm::relative_character_target{ givm::relative_player::opponent, 0 },
        .value = 1, .type = givm::damage_type::physical } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        observed ? givm::compile_mode::observed : givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, damages[0],
            givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        observer, target, attachment, defeat_status{ &log });
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } },
        { .characters = { ids.get_id<givm::definition_category::character>(target.name()) } });
    givm_test::executor_driver executor;
    executor.start(library, table);
    zero_random random;
    auto state = executor.advance(library, table, random);
    if(observed)
    {
        REQUIRE(state == givm::execution_state::health_reduced);
        state = executor.advance(library, table, random);
    }
    REQUIRE(givm_test::is_card_selection(state));
    CHECK(log.order == std::vector<int>{ 1, 2 });
    CHECK(log.after_health.empty());
    CHECK(table[victim].state().health == 0);
    auto copied_executor = executor;
    auto copied_table = table;
    executor.submitted(executor.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, random, {}); }));
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    CHECK(table[victim].state().health == 2);
    CHECK(copied_table[victim].state().health == 0);
    copied_executor.submitted(copied_executor.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, copied_table, random, {}); }));
    REQUIRE(copied_executor.advance(library, copied_table, random) == givm::execution_state::finished);
    CHECK(copied_table[victim].state().health == 2);
    CHECK(copied_table[victim].state().energy == 2);
    CHECK(log.order == std::vector<int>{ 1, 2 });
    CHECK(log.after_health == std::vector<std::uint32_t>{ 2, 2 });
    CHECK(log.attachment_completions == 2);
    CHECK(log.defeated.empty());
}

TEST_CASE("defeat can collect responders before or after cleanup and resume with the original hits", "[dying][defeat][copy]")
{
    const bool observed = GENERATE(false, true);
    const auto settlement = GENERATE(&givm::official_settlement, &notify_attachments<false>, &notify_attachments<true>);
    dying_log log{ .pause_defeat = true };
    const revival_attachment attachment{ &log };
    const auto observer = givm::test::with_passive_skill(dying_observer{ &log });
    const givm::test::initialized_character_source target{ "DyingTarget",
        { .max_health = 10, .max_energy = 3, .health = 1, .energy = 2, .aura = givm::element_aura::hydro } };
    const std::array damages{ givm::deal_damage{
        .source = givm::relative_character_target{ givm::relative_player::self, 0 },
        .target = givm::relative_character_target{ givm::relative_player::opponent, 0 },
        .value = 1, .type = givm::damage_type::pyro } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        { .mode = observed ? givm::compile_mode::observed : givm::compile_mode::normal,
          .settlement = settlement },
        std::tuple{ givm::start_round{}, givm::settle{}, damages[0], givm::settle{},
            givm::deal_damage{ .target = { givm::relative_player::self, 0 }, .value = 1, .type = givm::damage_type::physical },
            givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        observer, target, attachment, defeat_status{ &log });
    const auto target_id = ids.get_id<givm::definition_category::character>(target.name());
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = attacker }, { .active_character = victim } };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(observer.name()) } },
        { .characters = { target_id, target_id } });
    givm_test::executor_driver executor;
    executor.start(library, table);
    zero_random random;
    auto state = executor.advance(library, table, random);
    if(observed)
    {
        REQUIRE(state == givm::execution_state::health_reduced);
        CHECK(log.defeated.empty());
        CHECK(table[victim].state().aura == givm::element_aura::hydro);
        state = executor.advance(library, table, random);
    }
    REQUIRE(state == givm::execution_state::card_selection0);
    CHECK(log.order == std::vector<int>{ 1, 2 });
    CHECK(log.defeated == std::vector{ victim });
    CHECK(log.cleanup == std::vector{ 0, 1, 2, 3, 4 });
    CHECK(log.after_health == std::vector<std::uint32_t>{ 0 });
    CHECK(table[victim].state().energy == 0);
    CHECK(table[victim].state().aura == givm::element_aura::none);
    CHECK(table[victim].attachments().empty());
    REQUIRE(std::ranges::distance(table[victim.player_id()].combat_statuses()) == 1);
    CHECK(log.status_hits.empty());
    auto copied_executor = executor;
    auto copied_table = table;
    const auto resume = [&](givm_test::executor_driver& branch, givm::table& branch_table)
    {
        branch.submitted(branch.view_in<givm::execution_state::card_selection0>().select(library, branch_table, random, {}));
        auto next = givm_test::advance_selecting_first_alive(branch, library, branch_table, random);
        if(observed)
        {
            REQUIRE(next == givm::execution_state::health_reduced);
            next = branch.advance(library, branch_table, random);
        }
        REQUIRE(next == givm::execution_state::finished);
        CHECK(branch_table[victim.player_id()].state().active_character == givm::character_id{ victim.player_id(), 1 });
        CHECK(log.status_hits == (settlement == notify_attachments<false> ? std::vector{ victim, attacker } : std::vector{ attacker }));
        log.status_hits.clear();
    };
    resume(executor, table);
    CHECK(log.resumed_defeats == 1);
    resume(copied_executor, copied_table);
    CHECK(log.resumed_defeats == 2);
    CHECK(log.after_health == std::vector<std::uint32_t>{ 0, 9, 9 });
    CHECK(log.defeated == std::vector{ victim });
    CHECK(log.attachment_completions == 0);
}
}
