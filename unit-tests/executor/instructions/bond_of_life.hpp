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

namespace givm_test::executor_instructions::bond_of_life
{
namespace
{
    enum class scenario { flask, flask_with_directive, reaction, discard };

    struct bond
    {
        static constexpr auto category = givm::definition_category::attachment;
        struct definition_type { givm::normal_effect remove; };
        std::string_view name() const { return "Bond"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.add_normal_effect(givm::remove_attachment{}) };
        }
        static givm::attachment_state query(const definition_type&, const givm::attachment_state_limit&)
        {
            return { .count = UINT32_MAX };
        }
        static givm::normal_effect handle(const definition_type& data, givm::this_attachment_state_change& event,
            givm::handle_context<givm::attachment_view>& context, std::uint32_t)
        {
            if(event.current.count) return {};
            return context.invoke(data.remove, givm::remove_attachment_input{ context.entity().id() });
        }
    };

    struct talent
    {
        static constexpr auto category = givm::definition_category::attachment;
        struct definition_type { givm::attachment_definition_id bond; givm::normal_effect consume; };
        std::string_view name() const { return "Talent"; }
        auto tags() const { return std::array<std::string_view, 1>{ "talent" }; }
        auto attachment_dependencies() const { return std::array<std::string_view, 1>{ "Bond" }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { *context.resolve_id<givm::definition_category::attachment>("Bond"),
                context.add_normal_effect(givm::modify_attachment_state{}) };
        }
        static givm::normal_effect handle(const definition_type& data, givm::this_attachment_state_change& event,
            givm::handle_context<givm::attachment_view>& context, std::uint32_t)
        {
            // A later hit may already have increased the live counter before this notification.
            if(event.current.count <= event.previous.count) return {};
            for(const auto current : context.entity().character().attachments())
                if(current.definition_id() == data.bond)
                    return context.invoke(data.consume, givm::modify_attachment_state_input{ current.id(), -1 });
            return {};
        }
    };

    struct directive
    {
        static constexpr auto category = givm::definition_category::combat_status;
        struct definition_type { givm::normal_effect reapply; };
        std::string_view name() const { return "Directive"; }
        auto attachment_dependencies() const { return std::array<std::string_view, 1>{ "Bond" }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.add_normal_effect(givm::attach{
                .definition = context.resolve_id<givm::definition_category::attachment>("Bond"), .state = { 2 } },
                givm::remove_combat_status{}) };
        }
        static givm::normal_effect handle(const definition_type& data, givm::after_damage&,
            givm::handle_context<givm::combat_status_view>& context, std::uint32_t)
        {
            return context.invoke(data.reapply, givm::remove_combat_status_input{ context.entity().id() });
        }
    };

    struct defender
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            scenario test;
            givm::attachment_definition_id bond;
            givm::immediate_effect record;
            givm::normal_effect follow_up;
        };
        scenario test;
        std::string_view name() const { return "Defender"; }
        auto attachment_dependencies() const { return std::array<std::string_view, 1>{ "Bond" }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { test, *context.resolve_id<givm::definition_category::attachment>("Bond"),
                context.add_immediate_effect(givm::modify_attachment_state{ .ignore_limit = true }),
                context.add_normal_effect(givm::deal_damage{ .source = { givm::relative_player::opponent },
                    .target = { givm::relative_player::self }, .value = 1, .type = givm::damage_type::hydro }) };
        }
        static givm::character_state query(const definition_type& data, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10, .aura = data.test == scenario::reaction || data.test == scenario::discard
                ? givm::element_aura::hydro : givm::element_aura::none };
        }
        static givm::immediate_effect handle(const definition_type& data, givm::damage_effect& event,
            givm::immediate_handle_context<givm::skill_view>& context, std::uint32_t)
        {
            const auto character = context.entity().character();
            if(event.target != character.id() || !event.value || !character.has(givm::equipment_type::talent)) return {};
            for(const auto current : character.attachments())
            {
                if(current.definition_id() != data.bond || !current.state().count) continue;
                --event.value;
                const auto id = character.get(givm::equipment_type::talent).id();
                return context.invoke(data.record, givm::modify_attachment_state_input{ id, 1 });
            }
            return {};
        }
        static givm::normal_effect handle(const definition_type& data, givm::after_elemental_reaction&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t)
        {
            return data.test == scenario::reaction ? context.invoke(data.follow_up) : givm::normal_effect{};
        }
        static givm::normal_effect handle(const definition_type& data, givm::hand_card_discarded&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t)
        {
            return context.invoke(data.follow_up);
        }
    };
}

TEST_CASE("talent mitigation consumes the bond present when each notification resolves", "[deal_damage][reaction][attachment]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto test = GENERATE(scenario::flask, scenario::flask_with_directive, scenario::reaction, scenario::discard);
    constexpr auto opponent = givm::relative_player::opponent;
    constexpr givm::character_id victim{ givm::player_id{ 1 }, 0 };
    constexpr std::array<std::string_view, 2> attachments{ "Bond", "Talent" };
    constexpr std::array<std::string_view, 1> statuses{ "Directive" };
    constexpr std::array<std::string_view, 1> cards{ "Discard" };
    const givm::test::initialization_skill_source initialization{
        [&](givm::definition_compile_context& context)
        {
            const auto card = context.resolve_id<givm::definition_category::card>("Discard");
            std::vector<givm::any_command> commands{
                givm::add_attachment{ .player = opponent, .definition = context.resolve_id<givm::definition_category::attachment>("Bond"), .state = { 1 } },
                givm::add_attachment{ .player = opponent, .definition = context.resolve_id<givm::definition_category::attachment>("Talent") } };
            if(test == scenario::flask_with_directive)
                commands.emplace_back(givm::add_combat_status{ .player = opponent,
                    .definition = context.resolve_id<givm::definition_category::combat_status>("Directive") });
            if(test == scenario::discard) commands.emplace_back(givm::create_hand_card{ .definition = card });
            commands.emplace_back(givm::settle{});
            if(test == scenario::flask || test == scenario::flask_with_directive)
            {
                commands.emplace_back(givm::deal_damage{ .target = { opponent }, .value = 2, .type = givm::damage_type::anemo });
                commands.emplace_back(givm::end_segment{});
                commands.emplace_back(givm::deal_damage{ .target = { opponent }, .value = 1, .type = givm::damage_type::anemo });
            }
            else
            {
                commands.emplace_back(givm::deal_damage{ .target = { opponent }, .value = 2, .type = givm::damage_type::pyro });
                if(test == scenario::discard) commands.emplace_back(givm::discard_hand_card{ .definition = card });
            }
            return commands;
        }, cards, {}, attachments, statuses };
    const givm::test::initialization_character_source attacker;
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_battle{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, attacker, initialization, givm::test::with_passive_skill(defender{ test }),
        bond{}, talent{}, directive{}, givm::test::named_definition_source<givm::definition_category::card>{ "Discard" });
    givm::table table{ { .round_number = 1, .self_player = givm::player_id{ 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } }, { .active_character = victim } };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(attacker.name()) } },
        { .characters = { ids.get_id<givm::definition_category::character>("Defender") } });
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = []() -> std::uint32_t { return 0; };
    auto state = executor.advance(library, table, random);
    while(state == givm::execution_state::health_reduced) state = executor.advance(library, table, random);
    REQUIRE(state == givm::execution_state::finished);

    const auto character = table[victim];
    CHECK(character.state().health == (test == scenario::reaction ? 7 : test == scenario::discard ? 6 : 9));
    const auto all = character.attachments<false>();
    REQUIRE(all.size() == (test == scenario::flask_with_directive ? 3 : 2));
    CHECK_FALSE(all[0].is_valid());
    CHECK(all[0].state().count == 0);
    CHECK(all[1].id() == character.get(givm::equipment_type::talent).id());
    CHECK(all[1].state().count == (test == scenario::discard ? 1 : 2));
    if(test == scenario::flask_with_directive)
    {
        CHECK(std::ranges::empty(table[victim.player_id()].combat_statuses()));
        CHECK(all[2].definition_id() == all[0].definition_id());
        CHECK(all[2].id() != all[0].id());
        CHECK(all[2].is_valid());
        CHECK(all[2].state().count == 1);
    }
}
}
