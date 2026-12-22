#include <array>
#include <cstdint>
#include <tuple>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::enter_character
{
TEST_CASE("character positions follow deck order, insertion and swaps independently of IDs", "[enter_character]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    constexpr givm::player_id player{ 1 };
    constexpr givm::character_id active{ player, 1 };
    const givm::test::initialized_character_source source{ "Character", { .max_health = 10, .health = 10, .position = 99 } };
    constexpr givm::character_definition_id definition{ 0 };
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{
            givm::swap_character_positions{ .second = { givm::relative_player::self, 1 } },
            givm::enter_character{ player, definition, 0 },
            givm::enter_character{ player, definition, 2 },
            givm::enter_character{ player, definition, 5 },
            givm::enter_character{ player, definition },
            givm::end_game{ givm::game_result::both_loss }
        }, std::tuple{}, source);
    REQUIRE(ids.get_id<givm::definition_category::character>(source.name()) == definition);
    givm::table board{ { .self_player = player }, {}, { .active_character = active } };
    load_deck(board, library, {}, { .characters = { definition, definition, definition } });

    const auto check = [&](const givm::table& table, auto expected)
    {
        CHECK(table[player].state().active_character == active);
        const auto characters = table[player].characters<false>();
        REQUIRE(characters.size() == expected.size());
        for(std::uint32_t position = 0; position != expected.size(); ++position)
        {
            const givm::character_id id{ player, expected[position] };
            CHECK(characters[position].id() == id);
            CHECK(table[id].state().position == position);
        }
    };
    check(board, std::array{ 0u, 1u, 2u });
    givm_test::executor_driver execution;
    execution.start(library, board);
    REQUIRE(execution.advance(library, board, zero_random) == givm::execution_state::finished);
    constexpr std::array expected{ 3u, 0u, 4u, 2u, 1u, 5u, 6u };
    check(board, expected);
    auto copy = board;
    copy.clean_up();
    check(copy, expected);
}

#ifndef NDEBUG
TEST_CASE("enter_character checks the insertion position against the current lineup", "[enter_character]")
{
    constexpr givm::player_id player{ 0 };
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::enter_character{ player, givm::character_definition_id{ 0 }, 1 },
            givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, givm::test::initialized_character_source{});
    givm::table board;
    load_deck(board, library, {}, {});
    givm_test::executor_driver execution;
    execution.start(library, board);
    REQUIRE_THROWS_AS(execution.advance(library, board, zero_random), givm::command_input_error);
    CHECK(board[player].characters<false>().empty());
}
#endif
}
