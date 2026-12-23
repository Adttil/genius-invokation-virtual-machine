#include <array>
#include <string>
#include <tuple>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::card_operations
{
namespace
{
    using namespace givm;
    constexpr player_id owner{ 0 }, opponent{ 1 };
    constexpr character_id first{ owner, 0 }, second{ opponent, 0 };

    enum class operation
    {
        trigger, move, swap, overflow, fixed, no_targets, explicit_targets, random_targets, repeated_target,
        removed, no_handler, cancel
    };

    template<class TContext>
    concept can_sample_targets = requires(const TContext& context,
        hand_card_view card, skill_view skill, attachment_view technique, action_targets& result)
    {
        { context.random_targets(card, result) } -> std::same_as<bool>;
        { context.random_targets(skill, result) } -> std::same_as<bool>;
        { context.random_targets(technique, result) } -> std::same_as<bool>;
    };

    static_assert(can_sample_targets<normal_handle_context<skill_view>>);
    static_assert(can_sample_targets<immediate_handle_context<skill_view>>);
    static_assert(not can_sample_targets<preview_handle_context<skill_view>>);

    struct test_log
    {
        operation op;
        std::string events;
        action_targets targets{};
        std::size_t rng = 0;
        optional_deck_card_id before_draw{};
    };

    struct card_source
    {
        static constexpr auto category = definition_category::card;
        struct definition_type { test_log* log; };
        test_log* log;
        std::string_view name() const { return "OperationCard"; }
        definition_type compile(definition_compile_context&) const { return { log }; }
        static card_state query(const definition_type&, const card_initial_state&)
        {
            return { .cost = { .dice_requirement = { .any = 6 }, .speed = action_speed::combat } };
        }
        static target_validation query(const definition_type& data, const card_target_validation& query)
        {
            CHECK(data.log->op == operation::random_targets);
            CHECK(query.card.is_valid());
            if(query.target_count() == 0) return target_validation::valid_incomplete;
            if(not query.targets[0].holds<character_id>()) return target_validation::invalid;
            if(query.target_count() == 1) return target_validation::valid_incomplete;
            return query.targets[1].holds<character_id>() && query.targets[0] != query.targets[1]
                ? target_validation::valid_complete : target_validation::invalid;
        }
        static normal_effect handle(const definition_type& data, this_card_play& event,
            handle_context<hand_card_view>& context, std::uint32_t)
        {
            CHECK_FALSE(context.entity().is_valid());
            CHECK(event.card == context.entity().id());
            data.log->events += 'E';
            data.log->targets = event.targets;
            return {};
        }
    };

    struct status_source
    {
        static constexpr auto category = definition_category::card_status;
        struct definition_type {};
        std::string_view name() const { return "OperationStatus"; }
        definition_type compile(definition_compile_context&) const { return {}; }
        static void query(const definition_type&, const card_state_modification& query)
        {
            query.state.cost.dice_requirement.any += static_cast<std::uint8_t>(query.status.count);
            query.state.effect_cancelled = true;
            query.state.tuning_target = tuning_target::omni;
        }
    };

    struct summon_source
    {
        static constexpr auto category = definition_category::summon;
        struct definition_type { test_log* log; };
        test_log* log;
        std::string_view name() const { return "OperationSummon"; }
        definition_type compile(definition_compile_context&) const { return { log }; }
        static summon_state query(const definition_type&, const summon_state_limit&) { return { 2, 2 }; }
        static normal_effect handle(const definition_type& data, round_ended&,
            handle_context<summon_view>& context, std::uint32_t)
        {
            data.log->events += context.entity().id().player_id() == owner ? '0' : '1';
            return {};
        }
    };

    struct technique_source
    {
        static constexpr auto category = definition_category::attachment;
        struct definition_type {};
        std::string_view name() const { return "OperationTechnique"; }
        auto tags() const { return std::array{ std::string_view{ "technique" } }; }
        definition_type compile(definition_compile_context&) const { return {}; }
        static target_validation query(const definition_type&, const technique_target_validation& query)
        {
            CHECK(query.technique.character().id() == first);
            return query.target_count() == 0 ? target_validation::valid_incomplete : target_validation::invalid;
        }
    };

    struct driver_source
    {
        static constexpr auto category = definition_category::character;
        struct definition_type
        {
            test_log* log;
            card_status_definition_id status;
            normal_effect setup, act, update, finish;
        };
        test_log* log;
        std::string_view name() const { return "OperationDriver"; }
        auto card_dependencies() const { return std::array{ std::string_view{ "OperationCard" } }; }
        auto status_dependencies() const { return std::array{ std::string_view{ "OperationStatus" } }; }
        auto summon_dependencies() const { return std::array{ std::string_view{ "OperationSummon" } }; }
        auto support_dependencies() const { return std::array{ std::string_view{ "OperationSupport" } }; }
        auto attachment_dependencies() const { return std::array{ std::string_view{ "OperationTechnique" } }; }
        definition_type compile(definition_compile_context& context) const
        {
            const auto card = context.resolve_id<definition_category::card>("OperationCard");
            const auto status = context.resolve_id<definition_category::card_status>("OperationStatus").get();
            const auto summon = context.resolve_id<definition_category::summon>("OperationSummon");
            const auto next = return_response{ 1 };
            if(log->op == operation::trigger)
                return { log, status, context.add_normal_effect(
                    add_summon{ .definition = summon },
                    add_summon{ .player = relative_player::opponent, .definition = summon },
                    trigger_end_phase{ .definition = summon }, next),
                    context.add_normal_effect(trigger_end_phase{}) };
            const auto draw = draw_cards{ .position = 0 };
            const auto setup = context.add_normal_effect(draw, next);
            switch(log->op)
            {
            case operation::move:
                return { log, status, setup,
                    context.add_normal_effect(set_card_count{}, add_card_status{}, add_card_status{},
                        return_hand_card{}, return_response{ 2 }),
                    context.add_normal_effect(add_card_status{}, set_card_status_state{}, modify_card_status_state{},
                        draw, transfer_hand_card{ .definition = card }, return_response{ 3 }),
                    context.add_normal_effect(remove_card_status{}) };
            case operation::overflow:
                return { log, status, setup, context.add_normal_effect(transfer_hand_card{}) };
            case operation::swap:
                return { log, status, context.add_normal_effect(draw,
                    draw_cards{ .player = relative_player::opponent, .position = 0 },
                    set_card_count{}, swap_hand_cards{}, next),
                    context.add_normal_effect(remove_hand_card{}, return_hand_card{ .definition = card }) };
            case operation::fixed:
                return { log, status, setup, context.add_normal_effect(
                    play_card{ .definition = card }, play_card{ .definition = card }) };
            case operation::random_targets:
                return { log, status, context.add_normal_effect(draw, add_summon{ .definition = summon },
                    add_support{ .definition = context.resolve_id<definition_category::support>("OperationSupport") },
                    add_attachment{ .definition = context.resolve_id<definition_category::attachment>("OperationTechnique") },
                    next), context.add_normal_effect(play_card{}) };
            case operation::removed:
                return { log, status, setup, context.add_normal_effect(remove_hand_card{}, play_card{}) };
            case operation::cancel:
                return { log, status, setup, context.add_normal_effect(add_card_status{}, play_card{}) };
            default:
                return { log, status, setup, context.add_normal_effect(play_card{}) };
            }
        }
        static character_state query(const definition_type&, const character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static target_validation query(const definition_type&, const skill_target_validation& query)
        {
            CHECK(query.skill.character().id() == first);
            if(query.target_count() == 0) return target_validation::valid_complete_or_continue;
            if(not query.targets[0].holds<support_id>()) return target_validation::invalid;
            if(query.target_count() == 1) return target_validation::valid_complete_or_continue;
            return query.targets[1].holds<summon_id>() ? target_validation::valid_complete : target_validation::invalid;
        }
        static normal_effect handle(const definition_type& data, round_started&,
            handle_context<skill_view>& context, std::uint32_t index)
        {
            const auto& table = context.table();
            if(index == 0)
            {
                if(data.log->op == operation::swap)
                    return context.invoke(data.setup, set_card_count_input{ hand_card_id{ owner, 0 }, 17 });
                return context.invoke(data.setup);
            }
            if(data.log->op == operation::trigger)
            {
                CHECK(data.log->events == "0");
                const std::array ids{ (*table[opponent].summons().begin()).id(), (*table[owner].summons().begin()).id() };
                return context.invoke(data.act, trigger_end_phase_input{ ids });
            }
            if(index == 2)
            {
                const auto card = *table[owner].deck_cards().begin();
                CHECK(card.state().cost.dice_requirement.any == 9);
                CHECK(card.state().count == 17);
                auto it = card.statuses().begin();
                REQUIRE(it != card.statuses().end());
                CHECK(++it == card.statuses().end());
                const auto status = *card.statuses().begin();
                CHECK(status.state().count == 3);
                data.log->before_draw = card.id();
                return context.invoke(data.update, add_card_status_input{ card.id(), data.status },
                    set_card_status_state_input{ status.id(), { 5 } },
                    modify_card_status_state_input{ status.id(), -1 });
            }
            if(index == 3)
            {
                const auto card = *table[opponent].hand_cards().begin();
                const auto previous = table[*data.log->before_draw];
                CHECK_FALSE(previous.is_valid());
                CHECK(previous.definition_id() == card.definition_id());
                CHECK(previous.state().count == 17);
                CHECK(previous.statuses().begin() == previous.statuses().end());
                CHECK(card.state().count == 17);
                CHECK(card.state().cost.dice_requirement.any == 10);
                CHECK(card.state().tuning_target == tuning_target::omni);
                const auto status = *card.statuses().begin();
                CHECK(status.state().count == 4);
                return context.invoke(data.finish, remove_card_status_input{ status.id() });
            }
            const auto id = (*table[owner].hand_cards().begin()).id();
            const std::array cards{ id };
            switch(data.log->op)
            {
            case operation::move:
                return context.invoke(data.act, set_card_count_input{ id, 17 },
                    add_card_status_input{ id, data.status }, add_card_status_input{ id, data.status, { 2 } },
                    return_hand_card_input{ cards });
            case operation::swap:
            {
                const auto other = *table[opponent].hand_cards().begin();
                CHECK(other.state().count == 17);
                CHECK(table[id].state().count == 0);
                const std::array moved{ other.id() };
                return context.invoke(data.act, remove_hand_card_input{ moved });
            }
            case operation::overflow:
                return context.invoke(data.act, transfer_hand_card_input{ cards });
            case operation::fixed:
                return context.invoke(data.act);
            case operation::cancel:
                return context.invoke(data.act, add_card_status_input{ id, data.status }, play_card_input{ id });
            case operation::explicit_targets:
                return context.invoke(data.act, play_card_input{ id, action_targets{ first, second } });
            case operation::repeated_target:
                return context.invoke(data.act, play_card_input{ id, action_targets{ first, first } });
            case operation::random_targets:
            case operation::no_handler:
            {
                action_targets targets{ first, second };
                REQUIRE(context.random_targets(table[id], targets));
                if(data.log->op == operation::no_handler) CHECK(targets == action_targets{});
                return context.invoke(data.act, play_card_input{ id, targets });
            }
            case operation::removed:
                return context.invoke(data.act, remove_hand_card_input{ cards }, play_card_input{ id });
            default:
                return context.invoke(data.act, play_card_input{ id });
            }
        }
        static immediate_effect handle(const definition_type& data, card_will_be_played& event,
            handle_context<skill_view, event_category::immediate>& context, std::uint32_t)
        {
            CHECK(event.effect_cancelled == (data.log->op == operation::cancel));
            CHECK_FALSE(context.table()[event.card].is_valid());
            if(data.log->op == operation::random_targets)
            {
                action_targets targets{};
                REQUIRE(context.random_targets(context.entity(), targets));
                CHECK(targets == action_targets{ support_id{ owner, 0 }, summon_id{ owner, 0 } });
                const auto technique = context.table()[first].get(equipment_type::technique);
                CHECK_FALSE(context.random_targets(technique, targets));
                CHECK(targets == action_targets{ support_id{ owner, 0 }, summon_id{ owner, 0 } });
            }
            data.log->events += 'W';
            return {};
        }
        template<class E> requires (std::same_as<E, round_ended> || std::same_as<E, card_played>
            || std::same_as<E, hand_card_added> || std::same_as<E, card_drawn>
            || std::same_as<E, card_status_added> || std::same_as<E, hand_card_discarded>)
        static normal_effect handle(const definition_type& data, E& event, handle_context<skill_view>&, std::uint32_t)
        {
            if constexpr(std::same_as<E, hand_card_added>) data.log->events += event.overflow ? 'O' : 'A';
            if constexpr(std::same_as<E, card_drawn>) data.log->events += 'D';
            if constexpr(std::same_as<E, card_played>)
            {
                CHECK(event.targets == data.log->targets);
                data.log->events += 'P';
            }
            if constexpr(std::same_as<E, card_status_added>)
            {
                CHECK(event.definition_id == data.status);
                if(event.card.template holds<deck_card_id>())
                {
                    REQUIRE(data.log->before_draw);
                    CHECK(event.card.template get<deck_card_id>() == *data.log->before_draw);
                }
                data.log->events += 'S';
            }
            if constexpr(std::same_as<E, hand_card_discarded> || std::same_as<E, round_ended>) FAIL("unexpected broadcast");
            return {};
        }
    };
}

TEST_CASE("targeted end phase, automatic play and card zone changes", "[card_operations]")
{
    test_log log{ GENERATE(operation::trigger, operation::move, operation::swap, operation::overflow,
        operation::fixed, operation::no_targets, operation::explicit_targets, operation::random_targets,
        operation::repeated_target, operation::removed, operation::no_handler, operation::cancel) };
    CAPTURE(static_cast<int>(log.op));
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const auto [library, ids] = test::compile_definitions_with_program(mode,
        std::tuple{ start_round{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{},
        test::with_passive_skill(driver_source{ &log }), card_source{ &log }, summon_source{ &log },
        status_source{}, technique_source{}, test::named_definition_source<definition_category::support>{ "OperationSupport" },
        test::named_definition_source<definition_category::card>{ "NoPlay" },
        test::initialized_character_source{ "OperationOpponent" });
    const auto card = ids.get_id<definition_category::card>(log.op == operation::no_handler ? "NoPlay" : "OperationCard");
    givm::table board{ { .self_player = owner }, { .active_character = first, .hand_limit = 1 },
        { .active_character = second, .hand_limit = log.op == operation::overflow ? 0u : 1u } };
    load_deck(board, library, { .cards = { card }, .characters = { ids.get_id<definition_category::character>("OperationDriver") } },
        { .cards = { card }, .characters = { ids.get_id<definition_category::character>("OperationOpponent") } });
    executor_driver execution;
    execution.start(library, board);
    auto random = [&] { ++log.rng; return std::uint32_t{ 0 }; };
    while(execution.advance(library, board, random) != execution_state::finished) {}
    CHECK(log.rng == (log.op == operation::random_targets ? 3 : 0));
    switch(log.op)
    {
    case operation::trigger:
        CHECK(log.events == "010");
        break;
    case operation::move:
    {
        CHECK(log.events == "DSSSA");
        REQUIRE(board[opponent].hand_card_count() == 1);
        const auto moved = *board[opponent].hand_cards().begin();
        CHECK(moved.state().count == 17);
        CHECK(moved.state().cost.dice_requirement.any == 6);
        CHECK_FALSE(moved.state().effect_cancelled);
        CHECK(moved.state().tuning_target == tuning_target::active_character);
        CHECK(moved.statuses().begin() == moved.statuses().end());
        break;
    }
    case operation::swap:
        CHECK(log.events == "AA");
        CHECK(board[owner].deck_card_count() == 1);
        CHECK(board[owner].hand_card_count() == 0);
        CHECK(board[opponent].hand_card_count() == 0);
        break;
    case operation::overflow:
        CHECK(log.events == "DO");
        CHECK(board[opponent].hand_card_count() == 0);
        break;
    case operation::removed:
        CHECK(log.events == "D");
        CHECK(board[owner].hand_card_count() == 0);
        break;
    case operation::no_handler:
        CHECK(log.events == "D");
        CHECK(board[owner].hand_card_count() == 1);
        break;
    case operation::cancel:
        CHECK(log.events == "DWSP");
        CHECK(board[owner].hand_card_count() == 0);
        break;
    default:
        CHECK(log.events == "DWEP");
        CHECK(board[owner].hand_card_count() == 0);
        if(log.op == operation::fixed || log.op == operation::no_targets) CHECK(log.targets == action_targets{});
        if(log.op == operation::explicit_targets) CHECK(log.targets == action_targets{ first, second });
        if(log.op == operation::repeated_target) CHECK(log.targets == action_targets{ first, first });
        if(log.op == operation::random_targets) CHECK(log.targets == action_targets{ second, first });
        break;
    }
}
}
