#include <cstdint>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/executor.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::skip_action
{
namespace
{
    using namespace givm;
    constexpr player_id owner{ 0 }, opponent{ 1 };
    constexpr givm::deal_damage hit{ .target = { relative_player::opponent, 0 },
        .value = 1, .type = damage_type::physical };

    struct action_log
    {
        std::vector<player_id> before;
        std::vector<bool> defeat_switch;
        bool resumed = false;
    };

    struct action_source
    {
        static constexpr auto category = definition_category::character;
        struct definition_type
        {
            action_log* log;
            normal_effect again, skip, skip_both;
        };
        action_log* log;

        std::string_view name() const { return "ExtraAction"; }
        definition_type compile(definition_compile_context& context) const
        {
            return { log, context.add_normal_effect(hit, return_response{ 1 }),
                context.add_normal_effect(givm::skip_action{}, givm::skip_action{}),
                context.add_normal_effect(givm::skip_action{ relative_player::self }, givm::skip_action{}) };
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static normal_effect handle(const definition_type& data, before_action&,
            handle_context<skill_view>& context, std::uint32_t)
        {
            data.log->before.push_back(context.table().state().active_player);
            return {};
        }
        static normal_effect handle(const definition_type& data, round_end_declared&,
            handle_context<skill_view>& context, std::uint32_t)
        {
            if(context.table().state().active_player == owner) return context.invoke(data.skip_both);
            return {};
        }
        static preview_effect handle(const definition_type& data, cost_of_switch& event,
            preview_handle_context<skill_view>&)
        {
            event.requirement.dice_requirement.any = 0;
            event.requirement.speed = data.log->before.size() == 1 ? action_speed::fast : action_speed::combat;
            return {};
        }
        static normal_effect handle(const definition_type& data, active_character_changed& event,
            handle_context<skill_view>& context, std::uint32_t index)
        {
            const bool selecting = context.table().state().resolving_defeat_switch;
            if(event.current.player_id() == owner)
            {
                CHECK_FALSE(selecting);
                if(data.log->before.size() == 1) return context.invoke(data.skip);
                return {};
            }
            CHECK(selecting);
            if(event.current.index() == 1 && index == 0) return context.invoke(data.again);
            if(index == 1) data.log->resumed = true;
            return {};
        }
        static normal_effect handle(const definition_type& data, after_damage& event,
            handle_context<skill_view>& context, std::uint32_t)
        {
            if(not event.defeated) return {};
            const bool selecting = context.table().state().resolving_defeat_switch;
            data.log->defeat_switch.push_back(selecting);
            if(selecting) return context.invoke(data.skip);
            return {};
        }
    };
}

TEST_CASE("a fast switch preserves the opponent's pending skip until control passes", "[skip_action][begin_action]")
{
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    action_log log;
    const auto source = test::with_passive_skill(action_source{ &log });
    const test::initialized_character_source plain;
    const auto [library, ids] = test::compile_definitions_with_program(mode,
        std::tuple{ givm::begin_action{} }, std::tuple{}, source, plain);
    const auto id = ids.get_id<definition_category::character>(plain.name());
    givm::table board{ {}, { .active_character = character_id{ owner, 0 } },
        { .active_character = character_id{ opponent, 0 } } };
    load_deck(board, library, { .characters = { ids.get_id<definition_category::character>(source.name()), id } },
        { .characters = { id } });
    executor_driver execution;
    execution.start(library, board);
    const auto advance = [&] { return execution.advance(library, board, zero_random); };
    if(mode == compile_mode::observed) REQUIRE(advance() == execution_state::action_started);
    REQUIRE(advance() == execution_state::action_selection0);
    for(unsigned i = 0; i < 3; ++i)
    {
        const auto view = execution.view_in<execution_state::action_selection0>();
        execution.submitted(view.switch_active_character(library, board, zero_random, 0, {}));
        if(mode == compile_mode::observed)
        {
            REQUIRE(advance() == execution_state::active_character_changed);
            if(i != 0) REQUIRE(advance() == execution_state::action_started);
            CHECK(log.before.size() == i + 1);
        }
        CHECK(board.state().active_player == (i == 2 ? opponent : owner));
        REQUIRE(advance() == (i == 2 ? execution_state::action_selection1 : execution_state::action_selection0));
        CHECK(board.view_for<role::player0>().player<1>().skip_action() == (i == 0));
        CHECK(board.view_for<role::spectator>().player<1>().skip_action() == (i == 0));
        if(i == 1) CHECK_FALSE(board[opponent].state().can_charge);
    }
    CHECK(log.before == std::vector{ owner, owner, owner, opponent });
}

TEST_CASE("defeat selection covers nested switching effects and restores the enclosing state", "[skip_action][dying]")
{
    const bool terminal = GENERATE(false, true);
    action_log log;
    const auto source = test::with_passive_skill(action_source{ &log });
    const test::initialized_character_source defender{ "Defender", { .max_health = 1, .health = 1 } };
    const auto [library, ids] = test::compile_definitions_with_program(compile_mode::normal,
        std::tuple{ hit, settle{}, hit, settle{}, givm::begin_action{} }, std::tuple{}, source, defender);
    const auto id = ids.get_id<definition_category::character>(defender.name());
    givm::table board{ { .self_player = owner }, { .active_character = character_id{ owner, 0 } },
        { .active_character = character_id{ opponent, 0 } } };
    linked_deck defenders{ .characters = { id, id } };
    if(not terminal) defenders.characters.insert(defenders.characters.end(), { id, id });
    load_deck(board, library, { .characters = { ids.get_id<definition_category::character>(source.name()) } }, defenders);
    givm::executor execution;
    auto state = execution.start(library, board).resume(library, board, zero_random);
    for(std::uint32_t index = 1; index <= (terminal ? 1u : 3u); ++index)
    {
        REQUIRE(state == execution_state::active_character_selection1);
        CHECK(board.state().resolving_defeat_switch);
        state = execution.view_in<execution_state::active_character_selection1>().select(
            library, board, zero_random, { opponent, index });
    }
    CHECK_FALSE(board.state().resolving_defeat_switch);
    if(terminal)
    {
        REQUIRE(state == execution_state::finished);
        CHECK(execution.view_in<execution_state::finished>().result() == game_result::player_0_win);
    }
    else
    {
        REQUIRE(state == execution_state::action_selection0);
        CHECK(log.resumed);
        CHECK(log.defeat_switch == std::vector{ false, true, false });
        CHECK(board[opponent].state().skip_action);
    }
}

TEST_CASE("an ended player keeps a skip for the next round", "[skip_action][begin_action]")
{
    action_log log;
    const auto source = test::with_passive_skill(action_source{ &log });
    const test::initialized_character_source plain;
    const auto [library, ids] = test::compile_definitions_with_program(compile_mode::normal,
        std::tuple{}, std::tuple{ start_round{}, settle{}, givm::begin_action{}, end_round{}, settle{} },
        source, plain);
    const auto id = ids.get_id<definition_category::character>(plain.name());
    givm::table board{ {}, { .active_character = character_id{ owner, 0 } },
        { .active_character = character_id{ opponent, 0 } } };
    load_deck(board, library, { .characters = { ids.get_id<definition_category::character>(source.name()) } },
        { .characters = { id } });
    givm::executor execution;
    REQUIRE(execution.start(library, board).resume(library, board, zero_random) == execution_state::action_selection0);
    REQUIRE(execution.view_in<execution_state::action_selection0>().declare_round_end(library, board, zero_random)
        == execution_state::action_selection1);
    CHECK(board[owner].state().skip_action);
    CHECK_FALSE(board[opponent].state().skip_action);
    REQUIRE(execution.view_in<execution_state::action_selection1>().declare_round_end(library, board, zero_random)
        == execution_state::action_selection1);
    CHECK(board.state().round_number == 2);
    CHECK_FALSE(board[owner].state().skip_action);
    CHECK(log.before == std::vector{ owner, opponent, opponent });
}

TEST_CASE("invalid skip action players are rejected during compilation", "[skip_action][command_check]")
{
    const auto result = givm::compile(make_source_library(), basic_sources,
        std::tuple{ givm::skip_action{ static_cast<relative_player>(2) } }, std::tuple{}, { .mode = compile_mode::normal });
    REQUIRE_FALSE(result);
    REQUIRE(result.error().size() == 1);
    CHECK(std::get<skip_action_error>(result.error()[0].reason).cause == skip_action_error::reason::invalid_player);
}
}
