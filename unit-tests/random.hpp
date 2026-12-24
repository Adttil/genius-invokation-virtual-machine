#include "test_source_library.hpp"

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <tuple>
#include <utility>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include <givm/givm.hpp>

#include "table/test_definition_library.hpp"

namespace givm_test::root::random
{
constexpr std::array<std::size_t, 3> draw_positions_3{ 0, 1, 2 };
constexpr std::array<std::size_t, 4> draw_positions_4{ 0, 1, 2, 3 };

namespace
{
    struct random_tape
    {
        std::vector<std::uint32_t> values;
        std::size_t consumed = 0;

        std::uint32_t operator()()
        {
            const auto value = values.at(consumed);
            ++consumed;
            return value;
        }
    };

    std::vector<givm::definition_id<givm::definition_category::card>> deck_definitions(givm::player_view player)
    {
        std::vector<givm::definition_id<givm::definition_category::card>> result;
        for(const auto card : player.deck_cards())
        {
            result.push_back(card.definition_id());
        }
        return result;
    }
}

TEST_CASE("shuffle maps the two halves of a random value to the two card positions", "[random][deck]")
{
    const givm::test::named_definition_source<givm::definition_category::card> alpha{ "Alpha" };
    const givm::test::named_definition_source<givm::definition_category::card> beta{ "Beta" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        givm::compile_mode::normal,
        std::tuple{ givm::shuffle_deck{ givm::player_id{ 0 } }, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, alpha, beta
    );
    const auto a = ids.get_id<givm::definition_category::card>(alpha.name());
    const auto b = ids.get_id<givm::definition_category::card>(beta.name());

    for(const auto [value, changes_order] : std::array{
        std::pair{ 0u, true }, std::pair{ 0x7fffffffu, true },
        std::pair{ 0x80000000u, false }, std::pair{ 0xffffffffu, false }
    })
    {
        INFO(value);
        givm::table table{ { .self_player = givm::player_id{ 0 } } };
        load_deck(table, library, givm::linked_deck{ .cards = { a, b } }, {});
        givm_test::executor_driver execution;
        execution.start(library, table);
        random_tape random{ { value } };
        REQUIRE(execution.advance(library, table, random) == givm::execution_state::finished);
        CHECK(random.consumed == 1);
        CHECK(deck_definitions(table[givm::player_id{ 0 }])
            == (changes_order ? std::vector{ b, a } : std::vector{ a, b }));
    }

    for(const auto cards : { std::vector<givm::definition_id<givm::definition_category::card>>{}, std::vector{ a } })
    {
        givm::table table{ { .self_player = givm::player_id{ 0 } } };
        load_deck(table, library, givm::linked_deck{ .cards = cards }, {});
        givm_test::executor_driver execution;
        execution.start(library, table);
        random_tape random;
        REQUIRE(execution.advance(library, table, random) == givm::execution_state::finished);
        CHECK(random.consumed == 0);
        CHECK(deck_definitions(table[givm::player_id{ 0 }]) == cards);
    }
}

TEST_CASE("initial replacements assign random values by player and selected card order", "[random][selection]")
{
    const givm::test::named_definition_source<givm::definition_category::card> alpha{ "Alpha" };
    const givm::test::named_definition_source<givm::definition_category::card> beta{ "Beta" };
    const givm::test::named_definition_source<givm::definition_category::card> gamma{ "Gamma" };
    const givm::test::named_definition_source<givm::definition_category::card> delta{ "Delta" };
    const givm::test::named_definition_source<givm::definition_category::card> epsilon{ "Epsilon" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        givm::compile_mode::normal,
        std::tuple{
            givm::draw_cards{ .position = 0, .count = 3 },
            givm::draw_cards{ .player = givm::relative_player::opponent, .position = 0, .count = 3 },
            givm::replace_cards_both{}, givm::end_game{ givm::game_result::both_loss }
        },
        std::tuple{}, alpha, beta, gamma, delta, epsilon
    );
    const auto a = ids.get_id<givm::definition_category::card>(alpha.name());
    const auto b = ids.get_id<givm::definition_category::card>(beta.name());
    const auto c = ids.get_id<givm::definition_category::card>(gamma.name());
    const auto d = ids.get_id<givm::definition_category::card>(delta.name());
    const auto e = ids.get_id<givm::definition_category::card>(epsilon.name());
    givm::table initial_table{ { .self_player = givm::player_id{ 0 } } };
    const givm::linked_deck deck{ .cards = { a, b, c, d, e } };
    load_deck(initial_table, library, deck, deck);
    givm_test::executor_driver initial_execution;
    initial_execution.start(library, initial_table);
    random_tape random{ { 0u, 0xaaaaaaaau, 0xffffffffu, 0xffffffffu, 0x55555555u, 0u } };
    REQUIRE(initial_execution.advance(library, initial_table, random) == givm::execution_state::initial_card_selection);
    REQUIRE(random.consumed == 6);

    for(const givm::player_id first_player : { givm::player_id{ 0 }, givm::player_id{ 1 } })
    {
        auto table = initial_table;
        auto execution = initial_execution;
        random_tape later_random;
        const auto selected = std::bitset<givm::selection_capacity>{ 1u << 2 };
        execution.submitted(execution.view_in<givm::execution_state::initial_card_selection>().select(library, table, later_random, first_player, selected));
        REQUIRE(givm_test::is_card_selection(execution.advance(library, table, later_random)));
        REQUIRE(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.player(); }) == other_player(first_player));
        execution.submitted(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, later_random, selected); }));
        REQUIRE(execution.advance(library, table, later_random) == givm::execution_state::finished);
        CHECK(later_random.consumed == 0);
        CHECK(deck_definitions(table[givm::player_id{ 0 }]) == std::vector{ c, a });
        CHECK(deck_definitions(table[givm::player_id{ 1 }]) == std::vector{ a, c });
        for(const givm::player_id player : { givm::player_id{ 0 }, givm::player_id{ 1 } })
        {
            std::vector<givm::definition_id<givm::definition_category::card>> hand;
            for(const auto card : table[player].hand_cards())
            {
                hand.push_back(card.definition_id());
            }
            CHECK(hand == std::vector{ e, d, b });
        }
    }
}

TEST_CASE("replacements fill a blacklist shortfall in deck order and preserve the remaining cards", "[random][selection][replace_cards]")
{
    const givm::test::named_definition_source<givm::definition_category::card> alpha{ "Alpha" };
    const givm::test::named_definition_source<givm::definition_category::card> beta{ "Beta" };
    const givm::test::named_definition_source<givm::definition_category::card> gamma{ "Gamma" };
    const givm::test::named_definition_source<givm::definition_category::card> delta{ "Delta" };
    const givm::test::named_definition_source<givm::definition_category::card> epsilon{ "Epsilon" };
    for(const auto mode : { givm::compile_mode::normal, givm::compile_mode::observed })
    {
        const auto [library, ids] = givm::test::compile_definitions_with_program(
            mode,
            std::tuple{
                givm::draw_cards{ .position = 0, .count = 4 },
                givm::replace_cards{ .player = givm::player_id{ 0 } },
                givm::end_game{ givm::game_result::both_loss }
            },
            std::tuple{}, alpha, beta, gamma, delta, epsilon
        );
        const auto a = ids.get_id<givm::definition_category::card>(alpha.name());
        const auto b = ids.get_id<givm::definition_category::card>(beta.name());
        const auto c = ids.get_id<givm::definition_category::card>(gamma.name());
        const auto d = ids.get_id<givm::definition_category::card>(delta.name());
        const auto e = ids.get_id<givm::definition_category::card>(epsilon.name());
        givm::table table{ { .self_player = givm::player_id{ 0 } } };
        load_deck(table, library, { .cards = { a, d, c, e, c, b, a } }, {});
        givm_test::executor_driver execution;
        execution.start(library, table);
        random_tape random{ { 0u, 0xffffffffu, 0x80000000u } };
        REQUIRE(givm_test::is_card_selection(execution.advance(library, table, random)));
        CHECK(random.consumed == 0);
        execution.submitted(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, random, std::bitset<givm::selection_capacity>{ 0b0111 }); }));
        REQUIRE(execution.advance(library, table, random) == givm::execution_state::finished);
        CHECK(random.consumed == 3);

        // A, B and C return at the bottom, top and middle. Only D avoids the
        // blacklist, so the top B and C also return to the hand before D.
        std::vector<givm::definition_id<givm::definition_category::card>> hand;
        for(const auto card : table[givm::player_id{ 0 }].hand_cards())
            hand.push_back(card.definition_id());
        CHECK(hand == std::vector{ e, b, c, d });
        CHECK(deck_definitions(table[givm::player_id{ 0 }]) == std::vector{ a, a, c });
    }
}

TEST_CASE("rerolls continue each player's random dice sequence across partial selections", "[random][dice]")
{
    auto sources = givm_test::make_source_library();
    const auto [library, ids] = givm_test::require_success(compile(sources, givm_test::basic_sources,
        std::tuple{ givm::start_dice_roll_phase{ .count = 6, .reroll_count = { 3, 1 } },
                    givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, { .mode = givm::compile_mode::normal }
    ));
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    givm_test::executor_driver execution;
    execution.start(library, table);
    // Player 0 receives dice 1,2,3,4,5,6,7,0,1,2, then 3,4,... .
    // The high two bits do not represent a die; player 1 starts its own sequence.
    random_tape random{ std::vector<std::uint32_t>(12, 0u) };
    random.values.push_back(0xc0000000u | 1u | (2u << 3) | (3u << 6) | (4u << 9)
        | (5u << 12) | (6u << 15) | (7u << 18) | (1u << 24) | (2u << 27));
    random.values.push_back(3u | (4u << 3));
    random.values.push_back(0x3fffffffu);
    REQUIRE(givm_test::is_dice_selection(execution.advance(library, table, random)));
    REQUIRE(random.consumed == 15);
    CHECK(table[givm::player_id{ 0 }].state().dice[givm::elemental_dice::cryo] == 6);
    CHECK(table[givm::player_id{ 1 }].state().dice[givm::elemental_dice::cryo] == 6);

    random_tape later_random;
    givm::dice_counts player1_selection;
    player1_selection[givm::elemental_dice::cryo] = 2;
    execution.submitted(execution.view_in<givm::execution_state::dice_selection_both>().select(library, table, later_random, givm::player_id{ 1 }, player1_selection));
    REQUIRE(givm_test::is_dice_selection(execution.advance(library, table, later_random)));
    CHECK(table[givm::player_id{ 1 }].state().dice[givm::elemental_dice::cryo] == 4);
    CHECK(table[givm::player_id{ 1 }].state().dice[givm::elemental_dice::omni] == 2);

    std::array<givm::dice_counts, 3> player0_selections;
    player0_selections[0][givm::elemental_dice::cryo] = 4;
    player0_selections[1][givm::elemental_dice::cryo] = 2;
    player0_selections[1][givm::elemental_dice::hydro] = 1;
    player0_selections[1][givm::elemental_dice::pyro] = 1;
    player0_selections[2][givm::elemental_dice::cryo] = 1;
    player0_selections[2][givm::elemental_dice::electro] = 1;
    player0_selections[2][givm::elemental_dice::geo] = 1;
    for(std::size_t index = 0; index < 2; ++index)
    {
        execution.submitted(execution.view_in<givm::execution_state::dice_selection0>().select(library, table, later_random, givm::player_id{ 0 }, player0_selections[index]));
        REQUIRE(givm_test::is_dice_selection(execution.advance(library, table, later_random)));
    }
    REQUIRE(execution.view_in<givm::execution_state::dice_selection0>().remaining(givm::player_id{ 0 }) == 1);
    execution.submitted(execution.view_in<givm::execution_state::dice_selection0>().select(library, table, later_random, givm::player_id{ 0 }, player0_selections[2]));
    REQUIRE(execution.advance(library, table, later_random) == givm::execution_state::finished);
    CHECK(later_random.consumed == 0);
    givm::dice_counts expected;
    for(givm::elemental_dice dice : { givm::elemental_dice::hydro, givm::elemental_dice::pyro, givm::elemental_dice::electro,
                               givm::elemental_dice::dendro, givm::elemental_dice::anemo, givm::elemental_dice::omni })
    {
        ++expected[dice];
    }
    CHECK(table[givm::player_id{ 0 }].state().dice == expected);
}
}
