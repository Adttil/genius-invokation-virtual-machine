#include <array>
#include <cstdint>
#include <ranges>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::transfer_support
{
namespace
{
    using namespace givm;
    constexpr player_id owner{ 0 }, recipient{ 1 };

    struct support_source
    {
        static constexpr auto category = definition_category::support;
        struct definition_type
        {
            std::vector<support_id>* calls;
            bool dynamic;
            normal_effect move;
        };
        std::vector<support_id>* calls;
        bool dynamic;

        std::string_view name() const { return "MovingSupport"; }
        auto support_dependencies() const { return std::array{ name() }; }
        definition_type compile(definition_compile_context& context) const
        {
            const auto id = context.resolve_id<definition_category::support>(name());
            return { calls, dynamic, context.add_normal_effect(dynamic
                ? givm::transfer_support{} : givm::transfer_support{ .definition = id }) };
        }
        static normal_effect handle(const definition_type& data, round_started&,
            handle_context<support_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity().id();
            data.calls->push_back(self);
            if(self != support_id{ owner, data.dynamic ? 1u : 0u }) return {};
            if(data.dynamic) return context.invoke(data.move, transfer_support_input{ self });
            return context.invoke(data.move);
        }
        static normal_effect handle(const definition_type&, this_support_remove&,
            handle_context<support_view>&, std::uint32_t = 0)
        {
            FAIL("transferring a support must not run its removal effect");
            return {};
        }
        static normal_effect handle(const definition_type&, support_removed&,
            handle_context<support_view>&, std::uint32_t = 0)
        {
            FAIL("transferring a support must not broadcast a removal");
            return {};
        }
    };
}

TEST_CASE("support transfer preserves state and the current broadcast", "[support][transfer_support]")
{
    const bool dynamic = GENERATE(false, true);
    const bool full = GENERATE(false, true);
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    std::vector<support_id> calls;
    const support_source source{ &calls, dynamic };
    const std::array names{ source.name() };
    const test::initialization_skill_source setup{
        [&](definition_compile_context& context)
        {
            const auto id = context.resolve_id<definition_category::support>(source.name());
            return std::tuple{ add_support{ relative_player::self, id, { 7, 1 }, true },
                add_support{ relative_player::self, id, { 11, 3 }, true },
                add_support{ relative_player::opponent, id, { 4, 2 }, true } };
        }, {}, names };
    const test::initialization_character_source character;
    const auto [library, ids] = test::compile_definitions_with_program(mode,
        std::tuple{ start_battle{}, settle{}, start_round{}, settle{}, end_game{ game_result::both_loss } },
        std::tuple{}, source, setup, character);
    givm::table board{ { .round_number = 1, .self_player = owner }, {}, { .support_limit = full ? 1u : 2u } };
    load_deck(board, library, { .characters = { ids.get_id<definition_category::character>(character.name()) } }, {});
    executor_driver execution;
    execution.start(library, board);
    while(execution.advance(library, board, zero_random) != execution_state::finished) {}

    CHECK(calls == std::vector<support_id>{ { owner, 0 }, { owner, 1 }, { recipient, 0 } });
    const support_id original{ owner, dynamic ? 1u : 0u };
    CHECK(board[original].is_valid() == full);
    CHECK(std::ranges::distance(board[owner].supports()) == (full ? 2 : 1));
    REQUIRE(std::ranges::distance(board[recipient].supports()) == (full ? 1 : 2));
    const auto support = board[full ? original : support_id{ recipient, 1 }];
    CHECK(support.definition_id() == ids.get_id<definition_category::support>(source.name()));
    CHECK(support.state().count == (dynamic ? 11 : 7));
    CHECK(support.state().round_usages == (dynamic ? 3 : 1));
}

TEST_CASE("support transfer validates the root command and fixed target", "[transfer_support][command_check]")
{
    const auto sources = make_source_library();
    const auto commands = std::tuple{
        givm::transfer_support{},
        givm::transfer_support{ static_cast<relative_player>(255), support_definition_id{ 99 } } };
    const auto result = compile(sources, basic_sources, commands, std::tuple{}, { .mode = compile_mode::normal });
    REQUIRE_FALSE(result);
    const auto& errors = result.error();
    REQUIRE(errors.size() == 3);
    using reason = transfer_support_error::reason;
    CHECK(std::get<transfer_support_error>(errors[0].reason).cause == reason::dynamic_input_in_root);
    CHECK(std::get<transfer_support_error>(errors[1].reason).cause == reason::invalid_player);
    CHECK(std::get<transfer_support_error>(errors[2].reason).cause == reason::invalid_definition);
}
}
