#include <optional>
#include <cstddef>
#include <array>
#include <concepts>
#include <cstdint>
#include <string_view>
#include <tuple>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"

namespace givm_test::executor_instructions::elemental_tuning
{
constexpr std::array<std::size_t, 1> draw_positions_1{ 0 };
constexpr std::array<std::size_t, 2> draw_positions_2{ 0, 1 };

namespace
{
    struct tuning_opponent_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type {};

        std::string_view name() const noexcept { return "TuningOpponent"; }
        definition_type compile(givm::definition_compile_context&) const { return {}; }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
    };

    struct tuning_log
    {
        std::uint32_t quotes = 0;
        std::uint32_t modifications = 0;
        std::uint32_t completions = 0;
        std::uint32_t resource_events = 0;
        std::uint32_t removed_card_responses = 0;
        givm::elemental_dice result = givm::elemental_dice::pyro;
        bool nested = false;
    };

    struct tuning_card_source
    {
        static constexpr auto category = givm::definition_category::card;
        struct definition_type { tuning_log* log; bool allowed; bool empowered; givm::tuning_target target; };
        tuning_log* log;
        std::string_view source_name;
        bool allowed = true;
        bool empowered = false;
        givm::tuning_target target = givm::tuning_target::active_character;

        std::string_view name() const noexcept { return source_name; }
        definition_type compile(givm::definition_compile_context&) const { return { log, allowed, empowered, target }; }
        static givm::card_state query(const definition_type& data, const givm::card_initial_state&)
        {
            return { .cost = { .dice_requirement = { .any = 2 }, .speed = givm::action_speed::fast },
                .elemental_tuning_allowed = data.allowed, .tuning_target = data.target };
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::elemental_tuning_modification& event, givm::handle_context<givm::hand_card_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            if(event.card == self.id())
            {
                REQUIRE(self.is_valid());
                CHECK(self.state().cost.dice_requirement.any == 2);
                if(data.empowered) event.to = givm::elemental_dice::omni;
            }
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::elemental_tuning_completed& event, givm::handle_context<givm::hand_card_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            if(event.card == self.id()) ++data.log->removed_card_responses;
            return {};
        }
    };

    struct tuning_character_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            tuning_log* log;
            givm::element element;
            givm::normal_effect pause;
            givm::immediate_effect immediate_pause;
            givm::preview_effect payment;
        };
        tuning_log* log;
        givm::element element = givm::element::pyro;

        std::string_view name() const noexcept { return "TuningCharacter"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log, element,
                context.add_normal_effect(std::tuple{ givm::replace_cards{ .player = givm::player_id{ 0 } } }),
                context.add_immediate_effect(std::tuple{ givm::replace_cards{ .player = givm::player_id{ 0 } } }),
                context.add_preview_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }) };
        }
        static givm::character_state query(const definition_type& data, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10, .element = data.element };
        }
        static givm::immediate_effect handle(const definition_type&,
            givm::dice_roll_preparation& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>&, std::uint32_t = 0)
        {
            for(auto& dice : event.fixed_dice)
            {
                dice[givm::elemental_dice::cryo] = 1;
                dice[givm::elemental_dice::pyro] = 1;
                dice[givm::elemental_dice::omni] = 1;
            }
            return {};
        }
        static givm::preview_effect handle(const definition_type& data,
            givm::cost_of_card& event, givm::handle_context<givm::skill_view, givm::event_category::preview>& context)
        {
            ++data.log->quotes;
            --event.requirement.dice_requirement.any;
            return context.invoke(data.payment);
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::elemental_tuning_modification& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            ++data.log->modifications;
            CHECK(context.table()[event.card].is_valid());
            CHECK(event.from == givm::elemental_dice::cryo);
            CHECK(context.table()[event.card.player_id()].state().dice[givm::elemental_dice::cryo] == 1);
            return data.log->nested ? context.invoke(data.immediate_pause) : givm::immediate_effect{};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::elemental_tuning_completed& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            ++data.log->completions;
            data.log->result = event.to;
            const auto card = context.table()[event.card];
            CHECK_FALSE(card.is_valid());
            CHECK(card.state().cost.dice_requirement.any == 2);
            CHECK(context.table()[event.card.player_id()].state().dice[givm::elemental_dice::cryo] == 0);
            return data.log->nested ? context.invoke(data.pause) : givm::normal_effect{};
        }
        template<class TEvent>
            requires(std::same_as<TEvent, givm::dice_added> || std::same_as<TEvent, givm::dice_removed>
                || std::same_as<TEvent, givm::card_played>
                || std::same_as<TEvent, givm::hand_card_discarded>
                || std::same_as<TEvent, givm::deck_card_discarded>)
        static givm::normal_effect handle(const definition_type& data,
            TEvent&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            ++data.log->resource_events;
            return {};
        }
    };

    auto setup()
    {
        return std::tuple{
            givm::draw_cards{ .position = 0, .count = 2 },
            givm::start_dice_roll_phase{ .count = 3, .reroll_count = { 0, 0 } },
            givm::begin_action{}
        };
    }

    givm::execution_state advance(givm_test::executor_driver& execution, const givm::definition_library& library, givm::table& table)
    {
        auto random = []() -> std::uint32_t { return 0; };
        auto state = execution.advance(library, table, random);
        while(state == givm::execution_state::active_character_changed || state == givm::execution_state::action_started)
            state = execution.advance(library, table, random);
        return state;
    }
}

TEST_CASE("elemental tuning shares card candidates and validates card attributes and individual dice", "[elemental_tuning]")
{
    const auto element = GENERATE(givm::element::pyro, givm::element::none);
    tuning_log log;
    const auto character = givm::test::with_passive_skill(tuning_character_source{ &log, element });
    const bool override_target = GENERATE(false, true);
    const tuning_card_source allowed{ &log, "TunableCard", true, true,
        override_target ? givm::tuning_target::omni : givm::tuning_target::active_character };
    const tuning_card_source blocked{ &log, "UntunableCard", false };
    const tuning_opponent_source opponent;
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        givm::compile_mode::normal, setup(), std::tuple{}, character, allowed, blocked, opponent);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, {
        .cards = { ids.get_id<givm::definition_category::card>(blocked.name()), ids.get_id<givm::definition_category::card>(allowed.name()) },
        .characters = { ids.get_id<givm::definition_category::character>(character.name()) }
    }, { .characters = { ids.get_id<givm::definition_category::character>(opponent.name()) } });
    givm_test::executor_driver execution;
    execution.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(execution, library, table)));
    const auto action = execution.view_in<givm::execution_state::action_selection0>();
    REQUIRE(action.card_count() == 2);
    CHECK(action.elemental_tuning_card_validate(table, 0));
    CHECK_FALSE(action.elemental_tuning_card_validate(table, 1));
    using result = givm::elemental_tuning_dice_validation;
    CHECK(action.elemental_tuning_dice_validate(table, 0, givm::elemental_dice::omni) == result::omni_not_allowed);
    if(override_target)
    {
        CHECK(action.elemental_tuning_dice_validate(table, 0, givm::elemental_dice::pyro) == result::valid);
    }
    else if(element == givm::element::none)
    {
        CHECK(action.elemental_tuning_dice_validate(table, 0, givm::elemental_dice::cryo) == result::missing_character_element);
    }
    else
    {
        CHECK(action.elemental_tuning_dice_validate(table, 0, givm::elemental_dice::pyro) == result::same_element);
        CHECK(action.elemental_tuning_dice_validate(table, 0, givm::elemental_dice::hydro) == result::insufficient_dice);
        CHECK(action.elemental_tuning_dice_validate(table, 0, givm::elemental_dice::cryo) == result::valid);
    }
    CHECK(log.quotes == 0);
    CHECK(log.modifications == 0);
}

TEST_CASE("elemental tuning converts one die and resumes both broadcasts without paying cached card costs", "[elemental_tuning][compile-mode]")
{
    std::optional<givm::card_cost_id> quote_1;
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const auto tuning = GENERATE(0, 1, 2);
    const bool empowered = tuning != 0;
    const bool nested = GENERATE(false, true);
    const bool quoted = GENERATE(false, true);
    tuning_log log{ .nested = nested };
    const auto character = givm::test::with_passive_skill(tuning_character_source{ &log });
    const tuning_card_source card{ &log, "SelectedTuningCard", true, tuning == 1,
        tuning == 2 ? givm::tuning_target::omni : givm::tuning_target::active_character };
    const givm::test::named_definition_source<givm::definition_category::card> filler{ "TuningFiller" };
    const tuning_opponent_source opponent;
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        mode, setup(), std::tuple{}, character, card, filler, opponent);
    const auto card_definition = ids.get_id<givm::definition_category::card>(card.name());
    const auto filler_definition = ids.get_id<givm::definition_category::card>(filler.name());
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, {
        .cards = { filler_definition, filler_definition, card_definition },
        .characters = { ids.get_id<givm::definition_category::character>(character.name()) }
    }, { .characters = { ids.get_id<givm::definition_category::character>(opponent.name()) } });
    givm_test::executor_driver execution;
    execution.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(execution, library, table)));
    const auto action = execution.view_in<givm::execution_state::action_selection0>();
    const auto selected_card = action.card_id(0);
    if(quoted)
    {
        quote_1 = action.calculate_card_cost(library, table, 0);
        CHECK(action.card_cost(*quote_1).requirement.dice_requirement.any == 1);
        CHECK(table[selected_card].state().cost.dice_requirement.any == 2);
    }
    execution.submitted(action.elemental_tuning(library, table, givm_test::zero_random, 0, givm::elemental_dice::cryo));
    if(nested)
    {
        REQUIRE(givm_test::is_card_selection(advance(execution, library, table)));
        CHECK(table[selected_card].is_valid());
        CHECK(log.modifications == 1);
        CHECK(log.completions == 0);
        execution.submitted(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, givm_test::zero_random, {}); }));
        REQUIRE(givm_test::is_card_selection(advance(execution, library, table)));
        CHECK_FALSE(table[selected_card].is_valid());
        CHECK(log.completions == 1);
        execution.submitted(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, givm_test::zero_random, {}); }));
    }
    REQUIRE(givm_test::is_action_selection(advance(execution, library, table)));
    CHECK(table.state().active_player == givm::player_id{ 0 });
    CHECK_FALSE(table[selected_card].is_valid());
    CHECK(table[selected_card].definition_id() == card_definition);
    CHECK(table[selected_card].state().cost.dice_requirement.any == 2);
    CHECK(log.quotes == (quoted ? 1 : 0));
    CHECK(log.modifications == 1);
    CHECK(log.completions == 1);
    CHECK(log.resource_events == 0);
    CHECK(log.removed_card_responses == 0);
    CHECK(log.result == (empowered ? givm::elemental_dice::omni : givm::elemental_dice::pyro));
    const auto& dice = table[givm::player_id{ 0 }].state().dice;
    CHECK(dice.total() == 3);
    CHECK(dice[givm::elemental_dice::cryo] == 0);
    CHECK(dice[givm::elemental_dice::pyro] == (empowered ? 1 : 2));
    CHECK(dice[givm::elemental_dice::omni] == (empowered ? 2 : 1));
    const auto next = execution.view_in<givm::execution_state::action_selection0>();
    REQUIRE(next.card_count() == 1);
    CHECK(table[next.card_id(0)].definition_id() == filler_definition);
}
}
