#include <array>
#include <cstdint>
#include <span>
#include <string_view>
#include <tuple>
#include <variant>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"

namespace givm_test::executor_instructions::insert_deck_card
{
namespace
{
    struct driver_source
    {
        static constexpr auto category = givm::definition_category::card;
        struct definition_type
        {
            givm::normal_effect insert;
            givm::card_definition_id first, second;
        };

        std::string_view name() const { return "InsertionDriver"; }
        auto card_dependencies() const
        {
            return std::array{ std::string_view{ "First" }, std::string_view{ "Second" } };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto first = context.resolve_id<givm::definition_category::card>("First");
            const auto second = context.resolve_id<givm::definition_category::card>("Second");
            return { context.add_normal_effect(givm::insert_deck_card{}, givm::insert_deck_card{},
                givm::insert_deck_card{ givm::player_id{ 0 }, second }, givm::insert_deck_card{}),
                *first, *second };
        }
        static givm::normal_effect handle(const definition_type& data, givm::round_started&,
            givm::handle_context<givm::deck_card_view>& context, std::uint32_t)
        {
            const std::array cards{
                givm::deck_card_insertion{ data.first },
                givm::deck_card_insertion{ data.second, 0 },
                givm::deck_card_insertion{ data.first, 2 },
                givm::deck_card_insertion{ data.second, -2 }
            };
            return context.invoke(data.insert,
                givm::insert_deck_card_input{ givm::player_id{ 1 }, cards },
                givm::insert_deck_card_input{ givm::player_id{ 1 }, {} },
                givm::insert_deck_card_input{ givm::player_id{ 0 }, std::span{ cards }.first(1) });
        }
    };

    struct random_driver_source : driver_source
    {
        struct definition_type
        {
            givm::normal_effect setup, insert;
            givm::card_definition_id first, second;
        };

        definition_type compile(givm::definition_compile_context& context) const
        {
            const auto first = context.resolve_id<givm::definition_category::card>("First");
            const auto second = context.resolve_id<givm::definition_category::card>("Second");
            const auto setup = context.add_normal_effect(
                givm::insert_deck_card{ givm::player_id{ 1 }, second, givm::random_deck_position },
                givm::return_hand_card{ .definition = first, .position = givm::random_deck_position },
                givm::create_hand_card{ .definition = first },
                givm::create_hand_card{ .definition = second },
                givm::create_hand_card{ .definition = first },
                givm::return_hand_card{ .definition = first, .position = givm::random_deck_position },
                givm::return_response{ 1 });
            return { setup, context.add_normal_effect(givm::insert_deck_card{}, givm::return_hand_card{}),
                *first, *second };
        }
        static givm::normal_effect handle(const definition_type& data, givm::round_started&,
            givm::handle_context<givm::deck_card_view>& context, std::uint32_t index)
        {
            if(index == 0) return context.invoke(data.setup);
            const auto player = context.table()[givm::player_id{ 0 }];
            REQUIRE(player.hand_card_count() == 2);
            auto hand = player.hand_cards();
            auto it = hand.begin();
            const std::array cards{ (*it).id(), (*++it).id() };
            const std::array insertions{
                givm::deck_card_insertion{ data.first, givm::random_deck_position },
                givm::deck_card_insertion{ data.second, 0 },
                givm::deck_card_insertion{ data.first, givm::random_deck_position }
            };
            return context.invoke(data.insert,
                givm::insert_deck_card_input{ givm::player_id{ 1 }, insertions },
                givm::return_hand_card_input{ cards, givm::random_deck_position });
        }
    };
}

TEST_CASE("dynamic deck insertions use the evolving deck and one player per input", "[insert_deck_card]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const givm::test::named_definition_source<givm::definition_category::card> first{ "First" }, second{ "Second" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, driver_source{}, first, second);
    const auto first_id = ids.get_id<givm::definition_category::card>("First");
    const auto second_id = ids.get_id<givm::definition_category::card>("Second");
    const auto driver = ids.get_id<givm::definition_category::card>("InsertionDriver");
    givm::table table{};
    load_deck(table, library, { .cards = { driver } }, {});
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(executor.advance(library, table, givm_test::zero_random) == givm::execution_state::finished);
    const auto owner = table[givm::player_id{ 0 }];
    REQUIRE(owner.deck_card_count() == 3);
    CHECK(owner.deck_card_definition(0) == driver);
    CHECK(owner.deck_card_definition(1) == second_id);
    CHECK(owner.deck_card_definition(2) == first_id);
    const auto opponent = table[givm::player_id{ 1 }];
    REQUIRE(opponent.deck_card_count() == 4);
    CHECK(opponent.deck_card_definition(0) == second_id);
    CHECK(opponent.deck_card_definition(1) == first_id);
    CHECK(opponent.deck_card_definition(2) == second_id);
    CHECK(opponent.deck_card_definition(3) == first_id);
}

TEST_CASE("random deck positions draw once per actual insertion at the current deck size",
    "[insert_deck_card][return_hand_card]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const givm::test::named_definition_source<givm::definition_category::card> first{ "First" }, second{ "Second" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, random_driver_source{}, first, second);
    const auto first_id = ids.get_id<givm::definition_category::card>("First");
    const auto second_id = ids.get_id<givm::definition_category::card>("Second");
    const auto driver = ids.get_id<givm::definition_category::card>("InsertionDriver");
    givm::table table{};
    load_deck(table, library, { .cards = { driver } }, {});
    constexpr std::array rolls{ 0u, 0xffffffffu, 0u, 0xffffffffu, 0x80000000u, 0x80000000u };
    std::size_t calls = 0;
    auto random = [&] { return rolls.at(calls++); };
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(executor.advance(library, table, random) == givm::execution_state::finished);
    CHECK(calls == rolls.size());
    const auto owner = table[givm::player_id{ 0 }];
    CHECK(owner.hand_card_count() == 0);
    REQUIRE(owner.deck_card_count() == 4);
    CHECK(owner.deck_card_definition(0) == driver);
    CHECK(owner.deck_card_definition(1) == second_id);
    CHECK(owner.deck_card_definition(2) == first_id);
    CHECK(owner.deck_card_definition(3) == first_id);
    const auto opponent = table[givm::player_id{ 1 }];
    REQUIRE(opponent.deck_card_count() == 4);
    CHECK(opponent.deck_card_definition(0) == second_id);
    CHECK(opponent.deck_card_definition(1) == first_id);
    CHECK(opponent.deck_card_definition(2) == second_id);
    CHECK(opponent.deck_card_definition(3) == first_id);
}

TEST_CASE("root programs reject dynamic deck insertions", "[insert_deck_card][compile]")
{
    auto sources = givm_test::make_source_library();
    const auto result = givm::compile(sources, givm_test::basic_sources, std::tuple{ givm::insert_deck_card{} },
        std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE_FALSE(result);
    REQUIRE(result.error().size() == 1);
    const auto* error = std::get_if<givm::insert_deck_card_error>(&result.error()[0].reason);
    REQUIRE(error);
    CHECK(error->cause == givm::insert_deck_card_error::reason::dynamic_input_in_root);
}
}
