#include <cstdint>
#include <string_view>
#include <tuple>
#include <variant>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"

namespace givm_test::executor_instructions::convert_dice
{
namespace
{
    constexpr givm::player_id self{ 0 }, opponent{ 1 };

    struct conversion_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            givm::normal_effect effect;
            givm::convert_dice_input input;
        };
        givm::convert_dice_input input;

        std::string_view name() const { return "Conversion"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            givm::dice_counts selected;
            selected[givm::elemental_dice::geo] = 1;
            selected[givm::elemental_dice::hydro] = 2;
            return { context.add_normal_effect(givm::convert_dice{},
                givm::convert_dice{ givm::relative_player::opponent, selected, givm::elemental_dice::cryo }), input };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static givm::normal_effect handle(const definition_type& data, givm::round_started&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t)
        {
            return context.invoke(data.effect, data.input);
        }
        static givm::normal_effect handle(const definition_type&, givm::dice_added&,
            givm::handle_context<givm::skill_view>&, std::uint32_t)
        {
            FAIL("conversion must not generate dice");
            return {};
        }
        static givm::normal_effect handle(const definition_type&, givm::dice_removed&,
            givm::handle_context<givm::skill_view>&, std::uint32_t)
        {
            FAIL("conversion must not consume dice");
            return {};
        }
    };
}

TEST_CASE("converting all or selected dice keeps the pool size without addition or removal events", "[convert_dice]")
{
    using enum givm::elemental_dice;
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    givm::dice_counts ours, theirs;
    ours[pyro] = 2;
    ours[electro] = 3;
    ours[omni] = 1;
    theirs[hydro] = 4;
    theirs[geo] = 1;
    theirs[cryo] = 1;
    theirs[omni] = 2;
    givm::convert_dice_input input{ self, ours };
    SECTION("include existing target dice in the selection") {}
    SECTION("empty selection") { input.dice = {}; }
#ifndef NDEBUG
    bool invalid = false;
    SECTION("insufficient dice") { ++input.dice[pyro]; invalid = true; }
    SECTION("unknown target") { input.target = static_cast<givm::elemental_dice>(8); invalid = true; }
    SECTION("target overflow") { ours[omni] = 255; invalid = true; }
#endif
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        givm::test::with_passive_skill(conversion_source{ input }));
    givm::table table{ {}, { .dice = ours }, { .dice = theirs } };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>("Conversion") } }, {});
    givm_test::executor_driver executor;
    executor.start(library, table);
#ifndef NDEBUG
    if(invalid)
    {
        REQUIRE_THROWS_AS(executor.advance(library, table, zero_random), givm::command_input_error);
        CHECK(table[self].state().dice == ours);
        CHECK(table[opponent].state().dice == theirs);
        return;
    }
#endif
    REQUIRE(executor.advance(library, table, zero_random) == givm::execution_state::finished);
    givm::dice_counts converted;
    converted[omni] = 6;
    CHECK(table[self].state().dice == (input.dice.total() == 0 ? ours : converted));
    theirs[hydro] = 2;
    theirs[geo] = 0;
    theirs[cryo] = 4;
    CHECK(table[opponent].state().dice == theirs);
}

TEST_CASE("convert_dice rejects dynamic root commands and invalid fixed conversions", "[convert_dice][command_check]")
{
    using error = givm::convert_dice_error;
    givm::dice_counts dice;
    dice[givm::elemental_dice::pyro] = 255;
    dice[givm::elemental_dice::geo] = 1;
    const auto result = givm::compile(givm_test::make_source_library(), givm_test::basic_sources,
        std::tuple{ givm::convert_dice{}, givm::convert_dice{
            static_cast<givm::relative_player>(9), dice, static_cast<givm::elemental_dice>(8) } },
        std::tuple{}, { .mode = givm::compile_mode::normal });
    REQUIRE_FALSE(result);
    const auto& errors = result.error();
    REQUIRE(errors.size() == 4);
    CHECK(std::get<error>(errors[0].reason).cause == error::reason::dynamic_input_in_root);
    CHECK(std::get<error>(errors[1].reason).cause == error::reason::invalid_player);
    CHECK(std::get<error>(errors[2].reason).cause == error::reason::invalid_target);
    CHECK(std::get<error>(errors[3].reason).cause == error::reason::too_many_dice);
}
}
