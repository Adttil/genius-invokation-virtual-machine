#include "test_source_library.hpp"

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <tuple>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <givm/givm.hpp>

namespace givm_test::root::game_flow
{
constexpr std::array<std::size_t, 2> draw_positions_2{ 0, 1 };
constexpr std::array<std::size_t, 5> draw_positions_5{ 0, 1, 2, 3, 4 };

namespace
{
    struct test_card_definition_source
    {
        static constexpr auto category = givm::definition_category::card;

        struct definition_type{};

        constexpr std::string_view name() const noexcept
        {
            return "SmokeCard";
        }

        constexpr definition_type compile(givm::definition_compile_context&) const noexcept
        {
            return {};
        }
    };

    struct test_character_definition_source
    {
        static constexpr auto category = givm::definition_category::character;

        struct definition_type{};

        constexpr std::string_view name() const noexcept
        {
            return "SmokeCharacter";
        }

        constexpr definition_type compile(givm::definition_compile_context&) const noexcept
        {
            return {};
        }

        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return {
                .max_health = 10,
                .max_energy = 3,
                .health = 10,
                .energy = 0
            };
        }
    };

    struct increasing_random
    {
        std::uint32_t value = 0;

        std::uint32_t operator()() noexcept
        {
            return value++;
        }
    };

    givm::dice_counts select_one_available_dice(const givm::table& table, givm::player_id player)
    {
        givm::dice_counts result;
        const auto& dice = table[player].state().dice;
        for(std::size_t dice_index = 0; dice_index < 8; ++dice_index)
        {
            const auto dice_kind = static_cast<givm::elemental_dice>(dice_index);
            if(dice[dice_kind] != 0)
            {
                ++result[dice_kind];
                break;
            }
        }
        return result;
    }

    template<class TRandom>
    bool perform_first_available_switch(
        const givm::definition_library& library,
        givm_test::executor_driver& target,
        givm::table& table,
        TRandom& random,
        givm::execution_state& state
    )
    {
        if(!givm_test::is_action_selection(state))
        {
            return false;
        }

        const auto acting_player = table.state().active_player;
        const auto active_before = table[acting_player].state().active_character;
        if(not active_before.has_value())
        {
            return false;
        }

        const auto paid = select_one_available_dice(table, acting_player);
        if(paid.total() != 1)
        {
            return false;
        }

        return target.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto current)
        {
            if(current.switch_target_count() == 0)
            {
                return false;
            }
            const auto dice_before = table[acting_player].state().dice.total();
            target.submitted(current.switch_active_character(library, table, random, 0, paid));
            state = target.advance(library, table, random);

            const auto active_after = table[acting_player].state().active_character;
            return active_after.has_value()
                && *active_after != *active_before
                && table[acting_player].state().dice.total() == dice_before - 1
                && table.state().active_player == other_player(acting_player)
                && givm_test::is_action_selection(state);
        });
    }

    template<class TRandom>
    bool submit_round_end(
        const givm::definition_library& library,
        givm_test::executor_driver& target, givm::table& table, TRandom& random, givm::execution_state& state
    )
    {
        if(!givm_test::is_action_selection(state))
        {
            return false;
        }
        target.submitted(target.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.declare_round_end(library, table, random); }));
        state = target.advance(library, table, random);
        return true;
    }

}

TEST_CASE("minimal game reaches the max-round result", "[game-flow]")
{
    const test_card_definition_source card_source;
    const test_character_definition_source character_source;

    auto source_library = givm_test::make_source_library();
    REQUIRE(source_library.add(card_source, character_source));

    constexpr std::uint32_t max_rounds = 2;
    const auto initialization = std::tuple{
        givm::shuffle_deck{ .player = givm::player_id{ 0 } },
        givm::shuffle_deck{ .player = givm::player_id{ 1 } },
        givm::draw_cards{ .player = givm::relative_player::self, .position = 0, .count = 5 },
        givm::draw_cards{ .player = givm::relative_player::opponent, .position = 0, .count = 5 },
        givm::replace_cards_both{},
        givm::select_active_character_both{}
    };
    const auto round = std::tuple{
        givm::start_dice_roll_phase{ .count = 8, .reroll_count = { 1, 1 } },
        givm::start_battle{},
        givm::start_round{},
        givm::begin_action{},
        givm::end_round{},
        givm::draw_cards{ .player = givm::relative_player::self, .position = 0, .count = 2 },
        givm::draw_cards{ .player = givm::relative_player::opponent, .position = 0, .count = 2 }
    };
    const auto [library, id_map] = givm_test::require_success(compile(source_library, givm_test::basic_sources, initialization, round, { .mode = givm::compile_mode::normal }));
    std::array<std::string_view, 10> card_names;
    card_names.fill(card_source.name());
    std::array<std::string_view, 3> character_names;
    character_names.fill(character_source.name());
    const auto deck = givm_test::require_success(link_deck(id_map, card_names, character_names));

    givm::table table{
        givm::table_state{ .max_rounds = max_rounds, .self_player = givm::player_id{ 0 } }
    };
    load_deck(table, library, deck, deck);
    givm_test::executor_driver target;
    target.start(library, table);
    increasing_random random;


    auto state = target.advance(library, table, random);
    REQUIRE(state == givm::execution_state::initial_card_selection);
    REQUIRE(table[givm::player_id{ 0 }].hand_card_count() == 5);
    REQUIRE(table[givm::player_id{ 1 }].hand_card_count() == 5);

    const auto first_selection_player = GENERATE(givm::player_id{ 0 }, givm::player_id{ 1 });
    const auto second_selection_player = other_player(first_selection_player);
    target.submitted(target.view_in<givm::execution_state::initial_card_selection>().select(library, table, random, first_selection_player, std::bitset<givm::selection_capacity>{ 0b11 }));
    state = target.advance(library, table, random);
    REQUIRE(givm_test::is_card_selection(state));
    REQUIRE(target.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.player(); }) == second_selection_player);
    target.submitted(target.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, random, {}); }));
    state = target.advance(library, table, random);

    REQUIRE(table[givm::player_id{ 0 }].hand_card_count() == 5);
    REQUIRE(table[givm::player_id{ 0 }].deck_card_count() == 5);
    REQUIRE(table[givm::player_id{ 1 }].hand_card_count() == 5);
    REQUIRE(table[givm::player_id{ 1 }].deck_card_count() == 5);

    REQUIRE(state == givm::execution_state::initial_active_character_selection);
    target.submitted(target.view_in<givm::execution_state::initial_active_character_selection>().select(library, table, random, givm::character_id{ first_selection_player, 0  }));
    state = target.advance(library, table, random);

    REQUIRE(givm_test::is_remaining_active_character_selection(state));
    target.with_view<givm::execution_state::remaining_active_character_selection0, givm::execution_state::remaining_active_character_selection1>([&](auto remaining)
    {
        REQUIRE(remaining.player() == second_selection_player);
        CHECK(remaining.first_selected_character() == givm::character_id{ first_selection_player, 0  });
        target.submitted(remaining.select(library, table, random, givm::character_id{ second_selection_player, 0  }));
    });
    state = target.advance(library, table, random);

    REQUIRE(table[givm::player_id{ 0 }].state().active_character.has_value());
    REQUIRE(table[givm::player_id{ 1 }].state().active_character.has_value());

    for(std::uint32_t round = 1; round <= max_rounds; ++round)
    {
        CAPTURE(round);

        REQUIRE(givm_test::is_dice_selection(state));
        REQUIRE(table.state().round_number == round);
        REQUIRE(table[givm::player_id{ 0 }].state().dice.total() == 8);
        REQUIRE(table[givm::player_id{ 1 }].state().dice.total() == 8);

        const auto prepared_random_count = random.value;
        REQUIRE(target.view_in<givm::execution_state::dice_selection_both>().remaining(first_selection_player) == 1);
        givm::dice_counts rerolled;
        rerolled[givm::elemental_dice::omni] = 1;
        target.submitted(target.view_in<givm::execution_state::dice_selection_both>().select(library, table, random, first_selection_player, rerolled));
        state = target.advance(library, table, random);
        REQUIRE(givm_test::is_dice_selection(state));

        target.with_view<givm::execution_state::dice_selection0, givm::execution_state::dice_selection1>([&](auto remaining_dice)
        {
            REQUIRE(remaining_dice.player() == second_selection_player);
            REQUIRE(remaining_dice.remaining(first_selection_player) == 0);
            CHECK(random.value == prepared_random_count);
            target.submitted(remaining_dice.select(library, table, random, {}));
        });
        state = target.advance(library, table, random);
        CHECK(random.value == prepared_random_count);
        REQUIRE(givm_test::is_action_selection(state));
        REQUIRE(table.state().active_player == givm::player_id{ 0 });

        REQUIRE(perform_first_available_switch(library, target, table, random, state));
        REQUIRE(perform_first_available_switch(library, target, table, random, state));
        REQUIRE(table.state().active_player == givm::player_id{ 0 });

        REQUIRE(submit_round_end(library, target, table, random, state));
        REQUIRE(state != givm::execution_state::finished);
        REQUIRE(table.state().first_ended);
        REQUIRE(table.state().active_player == givm::player_id{ 1 });

        REQUIRE(submit_round_end(library, target, table, random, state));
        REQUIRE(table[givm::player_id{ 0 }].hand_card_count() == 5 + round * 2);
        REQUIRE(table[givm::player_id{ 1 }].hand_card_count() == 5 + round * 2);
        if(round < max_rounds)
        {
            REQUIRE(state != givm::execution_state::finished);
        }
    }

    REQUIRE(state == givm::execution_state::finished);
    REQUIRE(table.state().round_number == max_rounds + 1);
    REQUIRE(target.view_in<givm::execution_state::finished>().result() == givm::game_result::both_loss);
}

TEST_CASE("step skips replacements and observes simultaneous initial active choices", "[game-flow][execution-view]")
{
    const test_card_definition_source card_source;
    const test_character_definition_source character_source;
    auto sources = givm_test::make_source_library();
    REQUIRE(sources.add(card_source, character_source));
    const auto [library, id_map] = givm_test::require_success(compile(sources, givm_test::basic_sources,
        std::tuple{
            givm::draw_cards{ .player = givm::relative_player::self, .position = 0, .count = 5 },
            givm::draw_cards{ .player = givm::relative_player::opponent, .position = 0, .count = 5 },
            givm::replace_cards_both{},
            givm::select_active_character_both{},
            givm::begin_action{}
        },
        std::tuple{}, { .mode = givm::compile_mode::observed }
    ));
    std::array<std::string_view, 10> cards;
    cards.fill(card_source.name());
    std::array<std::string_view, 3> characters;
    characters.fill(character_source.name());
    const auto deck = givm_test::require_success(link_deck(id_map, cards, characters));
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .hand_limit = 10 }, { .hand_limit = 10 } };
    load_deck(table, library, deck, deck);
    givm_test::executor_driver target;
    target.start(library, table);
    increasing_random random;

    REQUIRE(target.advance(library, table, random) == givm::execution_state::initial_card_selection);
    const auto prepared_random_count = random.value;
    const std::bitset<givm::selection_capacity> replaced{ 0b11 };
    target.submitted(target.view_in<givm::execution_state::initial_card_selection>().select(library, table, random, givm::player_id{ 1 }, replaced));
    REQUIRE(givm_test::is_card_selection(target.advance(library, table, random)));
    CHECK(table[givm::player_id{ 1 }].hand_card_count() == 5);
    CHECK(table[givm::player_id{ 1 }].deck_card_count() == 5);
    CHECK(random.value == prepared_random_count);

    REQUIRE(target.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.player(); }) == givm::player_id{ 0 });
    target.submitted(target.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, random, {}); }));
    REQUIRE(target.advance(library, table, random) == givm::execution_state::initial_active_character_selection);
    CHECK(random.value == prepared_random_count);

    const givm::character_id player1_choice{ givm::player_id{ 1 }, 1 };
    const givm::character_id player0_choice{ givm::player_id{ 0 }, 2 };
    target.submitted(target.view_in<givm::execution_state::initial_active_character_selection>().select(library, table, random, player1_choice));
    CHECK_FALSE(table[givm::player_id{ 0 }].state().active_character.has_value());
    CHECK_FALSE(table[givm::player_id{ 1 }].state().active_character.has_value());
    REQUIRE(givm_test::is_remaining_active_character_selection(target.advance(library, table, random)));
    CHECK_FALSE(table[givm::player_id{ 0 }].state().active_character.has_value());
    CHECK_FALSE(table[givm::player_id{ 1 }].state().active_character.has_value());
    const auto remaining = target.view_in<givm::execution_state::remaining_active_character_selection0>();
    CHECK(remaining.first_selected_character() == player1_choice);
    CHECK(remaining.player() == givm::player_id{ 0 });
    CHECK(remaining.first_selected_character() == player1_choice);
    CHECK(remaining.player() == givm::player_id{ 0 });
    CHECK_FALSE(table[givm::player_id{ 0 }].state().active_character.has_value());
    CHECK_FALSE(table[givm::player_id{ 1 }].state().active_character.has_value());
    target.submitted(remaining.select(library, table, random, player0_choice));
    REQUIRE(target.advance(library, table, random) == givm::execution_state::initial_active_characters_selected);

    CHECK(table[givm::player_id{ 0 }].state().active_character == player0_choice);
    CHECK(table[givm::player_id{ 1 }].state().active_character == player1_choice);
    REQUIRE(target.advance(library, table, random) == givm::execution_state::action_started);
    REQUIRE(givm_test::is_action_selection(target.advance(library, table, random)));
}
}
