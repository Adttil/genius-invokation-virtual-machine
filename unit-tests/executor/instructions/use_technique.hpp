#include <array>
#include <cstdint>
#include <string_view>
#include <string>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::use_technique
{
namespace
{
    struct technique_log
    {
        std::vector<std::string> events;
        bool cancelled = false;
    };

    struct technique_source
    {
        static constexpr auto category = givm::definition_category::attachment;
        struct definition_type
        {
            technique_log* log;
            givm::normal_effect pause;
            givm::preview_effect payment;
        };
        technique_log* log;
        constexpr std::string_view name() const { return "Technique"; }
        constexpr auto tags() const { return std::array{ std::string_view{ "technique" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log,
                context.add_normal_effect(std::tuple{ givm::replace_cards{ .player = givm::player_id{ 0 } } }),
                context.add_preview_effect(std::tuple{ givm::modify_attachment_state{} }) };
        }
        static constexpr givm::attachment_state query(const definition_type&, const givm::attachment_state_limit&)
        {
            return { .count = 2 };
        }
        static givm::action_cost_requirement query(const definition_type&, const givm::technique_initial_cost&)
        {
            return { .dice_requirement = { .any = 2 }, .energy = 1 };
        }
        static givm::target_validation query(const definition_type&, const givm::technique_target_validation& query)
        {
            if(query.target_count() == 0) return givm::target_validation::valid_incomplete;
            const auto target = query.targets[0].template get_if<givm::entity_category::character>();
            return target && target.get().player_id() != query.technique.player().id()
                ? givm::target_validation::valid_complete : givm::target_validation::invalid;
        }
        static givm::preview_effect handle(const definition_type& data,
                                         givm::cost_of_technique& event, givm::handle_context<givm::attachment_view, givm::event_category::preview>& context)
        {
            const auto self = context.entity();
            --event.requirement.dice_requirement.any;
            data.log->events.push_back("quote");
            return context.invoke(data.payment,
                givm::modify_attachment_state_input{ .attachment = self.id(), .count = -1 });
        }
        static givm::immediate_effect handle(const definition_type& data,
                                         givm::technique_will_be_used& event, givm::handle_context<givm::attachment_view, givm::event_category::immediate>&, std::uint32_t = 0)
        {
            data.log->events.push_back("before");
            event.effect_cancelled = data.log->cancelled;
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
                                         givm::this_technique_use& event, givm::handle_context<givm::attachment_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            CHECK(event.technique == self.id());
            CHECK(event.targets[0].template get<givm::entity_category::character>().player_id() == givm::player_id{ 1 });
            CHECK(self.state().count == 1);
            CHECK(context.table()[self.character().id()].state().energy == 2);
            data.log->events.push_back("effect");
            return context.invoke(data.pause);
        }
        static givm::normal_effect handle(const definition_type& data,
                                         givm::technique_used& event, givm::handle_context<givm::attachment_view>&, std::uint32_t = 0)
        {
            CHECK(event.effect_cancelled == data.log->cancelled);
            data.log->events.push_back("after");
            return {};
        }
    };

    struct technique_owner
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { givm::normal_effect equip; };
        constexpr std::string_view name() const { return "TechniqueOwner"; }
        constexpr auto attachment_dependencies() const { return std::array{ std::string_view{ "Technique" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.add_normal_effect(std::tuple{ givm::add_attachment{
                .definition = context.resolve_id<givm::definition_category::attachment>("Technique"), .state = { 2 }
            } }) };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 3, .health = 10, .energy = 3 };
        }
        static givm::normal_effect handle(const definition_type& data,
                                         givm::action_phase_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            return context.invoke(data.equip);
        }
    };

    inline givm::execution_state advance(givm_test::executor_driver& executor, const givm::definition_library& library, givm::table& table)
    {
        auto random = []() -> std::uint32_t { return std::to_underlying(givm::elemental_dice::omni); };
        auto state = executor.advance(library, table, random);
        while(state == givm::execution_state::active_character_changed || state == givm::execution_state::action_started)
            state = executor.advance(library, table, random);
        return state;
    }
}

TEST_CASE("technique selection pays cached costs and resumes effect and notification independently", "[technique][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const bool cancelled = GENERATE(false, true);
    technique_log log{ .cancelled = cancelled };
    const auto owner = givm::test::with_passive_skill(technique_owner{});
    const givm::test::initialized_character_source plain;
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{
            givm::start_dice_roll_phase{ .count = 4, .reroll_count = { 0, 0 } }, givm::begin_action{}
        }, std::tuple{}, owner, plain, technique_source{ &log });
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(owner.name()) } },
        { .characters = { ids.get_id<givm::definition_category::character>(plain.name()) } });
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    const auto action = executor.view_in<givm::execution_state::action_selection0>();
    REQUIRE(action.has_technique());
    CHECK_FALSE(action.is_controlled(library, table));
    const auto technique = action.technique_id();
    CHECK(table[technique].character().get(givm::equipment_type::technique).id() == technique);
    const std::array<givm::action_target_id, 1> targets{ givm::character_id{ givm::player_id{ 1 }, 0 } };
    const auto quote_1 = action.calculate_technique_cost(library, table, targets);
    const auto& cost = action.technique_cost(quote_1);
    CHECK(cost.requirement.dice_requirement.any == 1);
    CHECK(cost.requirement.energy == 1);
    CHECK(action.technique_cost(quote_1).technique == technique);
    CHECK(table[technique].state().count == 2);
    CHECK(log.events == std::vector<std::string>{ "quote" });
    givm::dice_counts payment;
    payment[givm::elemental_dice::omni] = 1;
    CHECK(action.technique_payment_validate(table, quote_1, {}) == givm::technique_payment_validation::requirement_mismatch);
    CHECK(action.technique_payment_validate(table, quote_1, payment) == givm::technique_payment_validation::valid);
    CHECK(action.technique_targets_validate(library, table) == givm::target_validation::valid_incomplete);
    CHECK(action.technique_targets_validate(library, table, targets) == givm::target_validation::valid_complete);
    executor.submitted(action.use_technique_with_cached_cost(library, table, givm_test::zero_random, quote_1, payment));
    if(not cancelled)
    {
        REQUIRE(givm_test::is_card_selection(advance(executor, library, table)));
        auto branch = executor;
        auto branch_table = table;
        branch.submitted(branch.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, branch_table, givm_test::zero_random, {}); }));
        REQUIRE(givm_test::is_action_selection(advance(branch, library, branch_table)));
        CHECK_FALSE(branch.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.has_technique(); }));
        log.events.pop_back();
        executor.submitted(executor.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, givm_test::zero_random, {}); }));
    }
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    CHECK(table[technique].state().count == 1);
    CHECK(table[givm::player_id{ 0 }].state().dice.total() == 3);
    CHECK(table[technique.character_id()].state().energy == 2);
    CHECK(log.events == (cancelled ? std::vector<std::string>{ "quote", "before", "after" }
        : std::vector<std::string>{ "quote", "before", "effect", "after" }));
    CHECK_FALSE(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.has_technique(); }));
}
}
