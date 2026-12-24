#include <array>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../table/test_definition_library.hpp"
#include "test_character_source.hpp"

namespace givm_test::executor::settlement
{
namespace
{
    constexpr givm::character_id own{ givm::player_id{ 0 }, 0 };
    constexpr givm::character_id opponent{ givm::player_id{ 1 }, 0 };
    constexpr std::array own_targets{ own };

    template<class T>
    concept dice_recipient = requires(givm::settlement_writer& output, T id, givm::dice_added event)
    {
        output.send(id, event);
    };

    template<class T>
    concept record_recipient = requires(givm::settlement_record record) { record.recipient<T>(); };

    static_assert(dice_recipient<givm::skill_id> && record_recipient<givm::skill_id>);
    static_assert(!dice_recipient<givm::skill_view> && !record_recipient<givm::skill_view>);
    static_assert(!dice_recipient<givm::player_id>);

    enum class scenario { multiple, checkpoints, nested_pause, root_inline, forbid_segment, forbid_settle, reuse, truncate, dispatch };
    struct dice_response
    {
        std::uint32_t amount;
        givm::player_id responder;
        std::uint32_t history;
        bool operator==(const dice_response&) const = default;
    };

    struct log_state
    {
        std::vector<std::uint32_t> responses;
        std::vector<std::uint32_t> energy;
        std::vector<std::uint32_t> at_response;
        givm::history_value_key<std::uint32_t> dice_history;
        std::vector<dice_response> dice_responses;
    };

    struct dice_history_source
    {
        static constexpr auto category = givm::definition_category::history_summary;
        struct definition_type { givm::history_field_key<std::uint32_t> digits; };
        std::string_view name() const { return "SettlementDiceHistory"; }
        auto layout(const givm::definition_compile_context&) const
        {
            return givm::history_summary_layout{ givm::history_field<std::uint32_t>("digits") };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.history_field<std::uint32_t>("digits") };
        }
        static void handle(const definition_type& data, givm::history_summary_state state,
            const givm::history_summary_initialization&, const givm::table&, const givm::definition_library&)
        {
            state[data.digits] = 0;
        }
        static void handle(const definition_type& data, givm::history_summary_state state,
            const givm::dice_added& event, const givm::table&, const givm::definition_library&)
        {
            auto& digits = state[data.digits];
            digits = digits * 10 + event.dice.total();
        }
    };

    struct skill_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type
        {
            scenario kind;
            log_state* log;
            givm::normal_effect main;
            givm::immediate_effect immediate;
            givm::normal_effect leaf;
            givm::normal_effect relay;
        };
        scenario kind;
        log_state* log;
        std::string_view name() const { return "SettlementSkill"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            using namespace givm;
            const auto leaf = kind == scenario::nested_pause
                ? context.add_normal_effect(replace_cards{ .player = player_id{ 0 } }, modify_energy{},
                    return_response{ .index = 5 })
                : context.add_normal_effect(modify_energy{}, return_response{ .index = 5 });
            const auto relay = context.add_normal_effect(defer_effect{}, return_response{ .index = 27 });
            dice_counts dice;
            dice[elemental_dice::omni] = 1;
            const add_dice observe{ .player = relative_player::self, .dice = dice };
            normal_effect main;
            immediate_effect immediate;
            switch(kind)
            {
            case scenario::dispatch:
                main = context.add_normal_effect(replace_cards{ .player = own.player_id() });
                break;
            case scenario::checkpoints:
                main = context.add_normal_effect(modify_energy{}, defer_effect{}, end_segment{}, modify_energy{},
                    settle{}, observe, modify_energy{}, defer_effect{ fixed_defer_invoke(leaf, modify_energy_input{ own_targets, 16 }) },
                    settle{}, observe, return_response{});
                break;
            case scenario::nested_pause:
            {
                const auto tail = context.add_normal_effect(
                    modify_energy{ .target = { relative_player::self, 0 }, .delta = -4 });
                main = context.add_normal_effect(end_segment{}, settle{}, settle{},
                    defer_effect{}, end_segment{}, end_segment{},
                    defer_effect{ fixed_defer_invoke(tail) }, end_segment{}, settle{},
                    modify_energy{ .target = { relative_player::self, 0 }, .delta = 16 },
                    defer_effect{ fixed_defer_invoke(tail) }, settle{}, end_segment{}, settle{}, return_response{});
                break;
            }
            case scenario::forbid_segment:
                immediate = context.add_immediate_effect(end_segment{});
                break;
            case scenario::forbid_settle:
                immediate = context.add_immediate_effect(settle{});
                break;
            case scenario::truncate:
                main = context.add_normal_effect(return_response{ .index = 9 },
                    set_energy{ .target = { static_cast<relative_player>(99), 0 } }, defer_effect{});
                break;
            default:
                main = context.add_normal_effect(defer_effect{}, return_response{});
                break;
            }
            if(kind == scenario::root_inline) immediate = context.add_immediate_effect(defer_effect{}, return_response{});
            return { kind, log, main, immediate, leaf, relay };
        }

        static givm::normal_effect handle(const definition_type& data, givm::round_started&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t index = 0)
        {
            using namespace givm;
            data.log->responses.push_back(index);
            data.log->at_response.push_back(context.table()[own].state().energy);
            CHECK(&context.entity().table() == &context.table());
            if(data.kind == scenario::truncate)
                return index == 0 ? context.invoke(data.main) : normal_effect{};
            if(data.kind == scenario::reuse && index == 0)
                return context.invoke(data.leaf, modify_energy_input{ own_targets, 1 });
            if(index != (data.kind == scenario::reuse ? 5u : 0u)) return {};

            const auto first = defer_invoke(data.leaf, modify_energy_input{ own_targets, 2 });
            if(data.kind == scenario::checkpoints)
            {
                return context.invoke(data.main,
                    modify_energy_input{ own_targets, 1 }, first,
                    modify_energy_input{ own_targets, 4 }, modify_energy_input{ own_targets, 8 },
                    return_response_input{ 6 });
            }
            if(data.kind == scenario::nested_pause)
            {
                const std::vector<character_id> targets(4096, own);
                return context.invoke(data.main,
                    defer_invoke(data.relay, defer_invoke(data.leaf, modify_energy_input{ targets, 1 })),
                    return_response_input{ 4 });
            }
            return context.invoke(data.main, first,
                return_response_input{ data.kind == scenario::reuse ? 10u : 4u });
        }

        static givm::immediate_effect handle(const definition_type& data, givm::damage_calculation&,
            givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            using namespace givm;
            if(data.kind == scenario::forbid_segment || data.kind == scenario::forbid_settle)
                return context.invoke(data.immediate);
            if(data.kind != scenario::root_inline) return {};
            return context.invoke(data.immediate, defer_invoke(data.leaf, modify_energy_input{ own_targets, -1 }),
                return_response_input{});
        }

        static givm::normal_effect handle(const definition_type& data, givm::dice_added& event,
            givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            if(data.kind == scenario::dispatch)
            {
                data.log->dice_responses.push_back({ event.dice.total(), context.entity().id().player_id(),
                    context.table()[data.log->dice_history] });
                if(event.dice.total() == 2 && context.entity().id().player_id() == opponent.player_id())
                    return context.invoke(data.main);
            }
            else if(event.player == own.player_id()) data.log->energy.push_back(context.table()[own].state().energy);
            return {};
        }

        static givm::normal_effect handle(const definition_type& data, givm::round_end_declared&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t index = 0)
        {
            if(data.kind != scenario::root_inline) return {};
            data.log->at_response.push_back(context.table()[own].state().energy);
            if(index != 0) return {};
            return context.invoke(data.main, givm::defer_invoke(data.leaf, givm::modify_energy_input{ own_targets, 0 }),
                givm::return_response_input{ 7 });
        }
    };

    struct character_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { givm::optional_definition_id<givm::definition_category::skill> skill; };
        std::string_view name() const { return "SettlementCharacter"; }
        auto skill_dependencies() const { return std::array{ std::string_view{ "SettlementSkill" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.resolve_id<givm::definition_category::skill>("SettlementSkill") };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 10000, .health = 10 };
        }
        static givm::optional_definition_id<givm::definition_category::skill> query(const definition_type& data, const givm::character_initial_skill& query)
        {
            return query.skill_index == 0 ? data.skill : givm::optional_definition_id<givm::definition_category::skill>{};
        }
    };

    givm::table make_table(const givm::definition_library& library, const givm::issued_id_map& ids)
    {
        givm::table result{ { .self_player = givm::player_id{ 0 } },
            { .active_character = own }, {} };
        const auto id = ids.get_id<givm::definition_category::character>("SettlementCharacter");
        load_deck(result, library, { .characters = { id } }, {});
        return result;
    }
}

TEST_CASE("a custom settlement can emit on empty input, grow both stacks and discard a batch", "[settlement]")
{
    using namespace givm;
    static unsigned calls;
    calls = 0;
    const auto arrange = [](settlement_view input, settlement_writer& output)
    {
        const auto records = input.records();
        const auto call = ++calls;
        if(call == 1 || call == 4)
        {
            CHECK(input.segment_count() == 0);
            CHECK(records.empty());
            CHECK(input.damage_scope() == damage_summary_scope::settlement);
            output.broadcast(dice_added{ own.player_id(), {} });
            return;
        }
        if(call == 3)
        {
            REQUIRE(records.size() == 1);
            CHECK(records.front().segment() == 0);
            CHECK(records.front().get<energy_changed>().current == 3);
            return;
        }
        REQUIRE(call == 2);
        REQUIRE(records.size() == 2);
        CHECK(input.segment_count() == 2);
        CHECK(input.damage_scope() == damage_summary_scope::segment);
        CHECK(input.table()[own].state().energy == 2);
        const auto first = records.front();
        for(int n = 0; n < 128; ++n)
            output.send(skill_id{ own, 0 }, dice_added{ own.player_id(), {} });
        CHECK(first.get<energy_changed>().current == 1);
        CHECK(records[1].segment() == 1);
        CHECK(records[1].get<energy_changed>().current == 2);
        output.forward(first);
        output.forward(records[1]);
    };
    log_state log;
    skill_source skill{ scenario::multiple, &log };
    character_source character;
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        { .mode = compile_mode::normal, .settlement = arrange }, std::tuple{
            settle{}, set_energy{ .target = { relative_player::self, 0 }, .value = 1 }, end_segment{},
            set_energy{ .target = { relative_player::self, 0 }, .value = 2 }, settle{ .damage = damage_summary_scope::segment },
            set_energy{ .target = { relative_player::self, 0 }, .value = 3 }, settle{}, settle{},
            end_game{ game_result::both_loss } }, std::tuple{}, skill, character);
    auto table = make_table(library, ids);
    givm::executor execution;
    REQUIRE(execution.start(library, table).resume(library, table, givm_test::zero_random) == execution_state::finished);
    CHECK(calls == 4);
    REQUIRE(log.energy.size() == 130);
    CHECK(log.energy.front() == 0);
    CHECK(std::ranges::count(log.energy, 2u) == 128);
    CHECK(log.energy.back() == 3);
}

TEST_CASE("nested dispatch preserves responder order and history across a copied pause", "[settlement][history_summary][copy]")
{
    using namespace givm;
    const auto arrange = [](settlement_view input, settlement_writer& output)
    {
        if(input.records().empty()) return;
        const auto event = [](std::uint8_t amount)
        {
            dice_counts dice;
            dice[elemental_dice::omni] = amount;
            return dice_added{ own.player_id(), dice };
        };
        const auto none = [](responder_collector<dice_added>&) {};
        output.dispatch(event(1), [&](auto& outer)
        {
            output.dispatch(event(2), [&](auto& inner)
            {
                output.record_history(event(3));
                inner.record_history();
            }, [](responder_collector<dice_added>& collect)
            {
                CHECK(collect.event().dice.total() == 2);
                const auto skill = collect.table()[skill_id{ own, 0 }];
                CHECK((collect.library()[skill.definition_id()].name() == "SettlementSkill"));
                collect.add(skill_id{ opponent, 0 });
                collect.add(skill);
            });
            output.broadcast(event(4), none);
            output.send(skill_id{ own, 0 }, event(5));
            outer.record_history();
        }, [](responder_collector<dice_added>& collect) { collect.add_default(collect.event().player); });
        output.dispatch(event(6), [](auto&) {}, [](responder_collector<dice_added>& collect) { collect.add_default(); });
        output.dispatch(event(7), [](auto& pending) { pending.record_history(); }, none);
        output.broadcast(event(8), [](responder_collector<dice_added>& collect) { collect.add_default(opponent.player_id()); });
    };
    log_state log;
    const dice_history_source history;
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        { .mode = compile_mode::normal, .settlement = arrange },
        std::tuple{ set_energy{ .target = { relative_player::self, 0 }, .value = 1 }, settle{},
            end_game{ game_result::both_loss } }, std::tuple{},
        skill_source{ scenario::dispatch, &log }, character_source{}, history);
    log.dice_history = library.history_field<std::uint32_t>(ids.get_id<definition_category::history_summary>(history.name()), "digits");
    const auto id = ids.get_id<definition_category::character>("SettlementCharacter");
    givm::table table{ { .self_player = own.player_id() }, { .active_character = own }, { .active_character = opponent } };
    load_deck(table, library, { .characters = { id } }, { .characters = { id } });
    givm::executor execution;
    REQUIRE(execution.start(library, table).resume(library, table, givm_test::zero_random) == execution_state::card_selection0);
    CHECK(log.dice_responses == std::vector<dice_response>{ { 2, opponent.player_id(), 32 } });
    auto copy = execution;
    auto copy_table = table;
    const auto resume = [&](givm::executor& branch, givm::table& state)
    {
        log.dice_responses.clear();
        CHECK(state[log.dice_history] == 32);
        REQUIRE(branch.view_in<execution_state::card_selection0>().select(library, state, givm_test::zero_random, {})
            == execution_state::finished);
        CHECK(log.dice_responses == std::vector<dice_response>{
            { 2, own.player_id(), 32 }, { 5, own.player_id(), 324 }, { 1, own.player_id(), 3241 },
            { 6, own.player_id(), 3241 }, { 6, opponent.player_id(), 3241 },
            { 8, opponent.player_id(), 324178 } });
        CHECK(state[log.dice_history] == 324178);
    };
    resume(execution, table);
    resume(copy, copy_table);
}

TEST_CASE("invalid damage summary scopes are diagnosed when compiling a settlement", "[settlement][compile]")
{
    using namespace givm;
    const auto invalid = static_cast<damage_summary_scope>(99);
    const auto result = compile(givm_test::make_source_library(), givm_test::basic_sources,
        std::tuple{ settle{ .damage = invalid } }, std::tuple{}, { .mode = compile_mode::normal });
    REQUIRE_FALSE(result);
    REQUIRE(result.error().size() == 1);
    const auto* error = std::get_if<settle_error>(&result.error().front().reason);
    REQUIRE(error);
    CHECK(error->value == invalid);
}

TEST_CASE("response continuation waits for deferred effects and ignores their return values", "[settlement]")
{
    log_state log;
    skill_source skill{ scenario::multiple, &log };
    character_source character;
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{}, skill, character);
    auto table = make_table(library, ids);
    givm::executor execution;
    REQUIRE(execution.start(library, table).resume(library, table, givm_test::zero_random) == givm::execution_state::finished);
    CHECK(log.responses == std::vector<std::uint32_t>{ 0, 4 });
    CHECK(log.at_response == std::vector<std::uint32_t>{ 0, 2 });
    CHECK(table[own].state().energy == 2);
}

TEST_CASE("explicit settlement preserves later inputs and separates multiple batches", "[settlement]")
{
    log_state log;
    skill_source skill{ scenario::checkpoints, &log };
    character_source character;
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{}, skill, character);
    auto table = make_table(library, ids);
    givm::executor execution;
    REQUIRE(execution.start(library, table).resume(library, table, givm_test::zero_random) == givm::execution_state::finished);
    CHECK(log.responses == std::vector<std::uint32_t>{ 0, 6 });
    CHECK(log.energy == std::vector<std::uint32_t>{ 15, 31 });
    CHECK(table[own].state().energy == 31);
}

TEST_CASE("nested deferred scopes restore parent segments and rebuild after copied pauses", "[settlement]")
{
    log_state log;
    skill_source skill{ scenario::nested_pause, &log };
    character_source character;
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{}, skill, character);
    auto table = make_table(library, ids);
    givm::executor execution;
    REQUIRE(givm_test::is_card_selection(execution.start(library, table).resume(library, table, givm_test::zero_random)));
    CHECK(table[own].state().energy == 0);
    CHECK(log.responses == std::vector<std::uint32_t>{ 0 });
    auto branch = execution;
    auto branch_table = table;
    REQUIRE(execution.view_in<givm::execution_state::card_selection0>().select(library, table, givm_test::zero_random, {})
        == givm::execution_state::finished);
    REQUIRE(branch.view_in<givm::execution_state::card_selection0>().select(library, branch_table, givm_test::zero_random, {})
        == givm::execution_state::finished);
    // Both queued segments finish in order, then the parent continues after settle
    // and appends another child to the rebuilt domain: 4096 - 4 + 16 - 4.
    CHECK(table[own].state().energy == 4104);
    CHECK(branch_table[own].state().energy == 4104);
    CHECK(log.responses == std::vector<std::uint32_t>{ 0, 4, 4 });
    CHECK(log.at_response == std::vector<std::uint32_t>{ 0, 4104, 4104 });
}

TEST_CASE("starting an executor replaces paused domains without changing an existing copy", "[settlement]")
{
    log_state suspended_log;
    skill_source suspended_skill{ scenario::nested_pause, &suspended_log };
    character_source character;
    const auto [suspended_library, suspended_ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{},
        suspended_skill, character);
    auto suspended_table = make_table(suspended_library, suspended_ids);
    givm::executor execution;
    REQUIRE(givm_test::is_card_selection(execution.start(suspended_library, suspended_table).resume(
        suspended_library, suspended_table, givm_test::zero_random)));
    auto preserved = execution;
    auto preserved_table = suspended_table;

    log_state restarted_log;
    skill_source restarted_skill{ scenario::multiple, &restarted_log };
    const auto [restarted_library, restarted_ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::settle{}, givm::end_segment{}, givm::settle{}, givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{}, restarted_skill, character);
    auto restarted_table = make_table(restarted_library, restarted_ids);
    REQUIRE(execution.start(restarted_library, restarted_table).resume(
        restarted_library, restarted_table, givm_test::zero_random) == givm::execution_state::finished);
    CHECK(restarted_table[own].state().energy == 2);
    CHECK(restarted_log.responses == std::vector<std::uint32_t>{ 0, 4 });
    CHECK(suspended_table[own].state().energy == 0);
    CHECK(suspended_log.responses == std::vector<std::uint32_t>{ 0 });

    REQUIRE(preserved.view_in<givm::execution_state::card_selection0>().select(
        suspended_library, preserved_table, givm_test::zero_random, {}) == givm::execution_state::finished);
    CHECK(preserved_table[own].state().energy == 4104);
    CHECK(suspended_log.responses == std::vector<std::uint32_t>{ 0, 4 });
    CHECK(restarted_table[own].state().energy == 2);
    CHECK(restarted_log.responses == std::vector<std::uint32_t>{ 0, 4 });
}

TEST_CASE("ordinary and deferred execution share a compiled entry but not response continuation", "[settlement]")
{
    log_state log;
    skill_source skill{ scenario::reuse, &log };
    character_source character;
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{}, skill, character);
    auto table = make_table(library, ids);
    givm::executor execution;
    REQUIRE(execution.start(library, table).resume(library, table, givm_test::zero_random) == givm::execution_state::finished);
    CHECK(log.responses == std::vector<std::uint32_t>{ 0, 5, 10 });
    CHECK(log.at_response == std::vector<std::uint32_t>{ 0, 1, 3 });
}

TEST_CASE("return truncates later invalid commands and dynamic input requirements", "[settlement]")
{
    log_state log;
    skill_source skill{ scenario::truncate, &log };
    character_source character;
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } }, std::tuple{}, skill, character);
    auto table = make_table(library, ids);
    givm::executor execution;
    REQUIRE(execution.start(library, table).resume(library, table, givm_test::zero_random) == givm::execution_state::finished);
    CHECK(log.responses == std::vector<std::uint32_t>{ 0, 9 });
    CHECK(table[own].state().energy == 0);
}

TEST_CASE("root explicit settlement controls deferred inline work across segment ends", "[settlement]")
{
    const bool settle_before_increment = GENERATE(false, true);
    log_state log;
    skill_source skill{ scenario::root_inline, &log };
    character_source character;
    givm::test::initialized_character_source victim{ .source_name = "Victim" };
    const std::array damages{ givm::deal_damage{
        .source = { givm::relative_player::self, 0 }, .target = { givm::relative_player::opponent, 0 },
        .value = 1, .type = givm::damage_type::physical } };
    std::vector<givm::any_command> commands{
        damages[0], givm::end_segment{} };
    if(settle_before_increment) commands.emplace_back(givm::settle{});
    commands.emplace_back(givm::modify_energy{ .target = { givm::relative_player::self, 0 }, .delta = 1 });
    commands.emplace_back(givm::end_segment{});
    commands.emplace_back(givm::settle{});
    commands.emplace_back(givm::settle{});
    commands.emplace_back(givm::end_game{ givm::game_result::both_loss });
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        commands, std::tuple{}, skill, character, victim);
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = own }, { .active_character = opponent } };
    load_deck(table, library,
        { .characters = { ids.get_id<givm::definition_category::character>(character.name()) } },
        { .characters = { ids.get_id<givm::definition_category::character>(victim.name()) } });
    givm::executor execution;
    REQUIRE(execution.start(library, table).resume(library, table, givm_test::zero_random) == givm::execution_state::finished);
    CHECK(table[own].state().energy == (settle_before_increment ? 1u : 0u));
    CHECK(table[opponent].state().health == 9);
}

TEST_CASE("root deferred records survive action windows independent settlements and executor copies", "[settlement]")
{
    log_state log;
    skill_source skill{ scenario::root_inline, &log };
    character_source character;
    givm::test::initialized_character_source victim{ .source_name = "Victim" };
    const std::array damages{ givm::deal_damage{
        .source = { givm::relative_player::self, 0 }, .target = { givm::relative_player::opponent, 0 },
        .value = 1, .type = givm::damage_type::physical } };
    const auto [library, ids] = givm::test::compile_definitions_with_program(givm::compile_mode::normal,
        std::tuple{
            givm::set_energy{ .target = { givm::relative_player::self, 0 }, .value = 1 },
            damages[0], givm::end_segment{}, givm::begin_action{},
            givm::replace_cards{ .player = givm::player_id{ 0 } }, givm::settle{}, givm::end_game{ givm::game_result::both_loss }
        }, std::tuple{}, skill, character, victim);
    givm::table table{ { .self_player = givm::player_id{ 0 } },
        { .active_character = own }, { .active_character = opponent } };
    load_deck(table, library,
        { .characters = { ids.get_id<givm::definition_category::character>(character.name()) } },
        { .characters = { ids.get_id<givm::definition_category::character>(victim.name()) } });
    givm::executor execution;
    REQUIRE(givm_test::is_action_selection(execution.start(library, table).resume(library, table, givm_test::zero_random)));
    CHECK(table[own].state().energy == 1);
    CHECK(table[opponent].state().health == 9);
    CHECK(log.at_response.empty());
    auto copied = execution;
    auto copied_table = table;

    const auto finish = [&](givm::executor& current, givm::table& current_table)
    {
        log.at_response.clear();
        REQUIRE(givm_test::is_action_selection(current.view_in<givm::execution_state::action_selection0>().declare_round_end(
            library, current_table, givm_test::zero_random)));
        CHECK(current_table[own].state().energy == 1);
        CHECK(log.at_response == std::vector<std::uint32_t>{ 1, 1 });
        REQUIRE(givm_test::is_card_selection(current.view_in<givm::execution_state::action_selection1>().declare_round_end(
            library, current_table, givm_test::zero_random)));
        // This root pause is after begin_action has returned and before its explicit settle.
        CHECK(current_table[own].state().energy == 1);
        CHECK(log.at_response == std::vector<std::uint32_t>{ 1, 1, 1, 1 });
        REQUIRE(current.view_in<givm::execution_state::card_selection0>().select(
            library, current_table, givm_test::zero_random, {}) == givm::execution_state::finished);
        CHECK(current_table[own].state().energy == 0);
        CHECK(current_table[opponent].state().health == 9);
        CHECK(log.at_response == std::vector<std::uint32_t>{ 1, 1, 1, 1 });
    };
    finish(execution, table);
    finish(copied, copied_table);
}

TEST_CASE("immediate effects reject segment ends and settlement during compilation", "[settlement][effect][compile]")
{
    const auto kind = GENERATE(scenario::forbid_segment, scenario::forbid_settle);
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    log_state log;
    skill_source skill{ kind, &log };
    auto sources = givm_test::make_source_library();
    REQUIRE(sources.add(skill));
    const auto result = givm::compile(sources, givm_test::basic_sources, std::tuple{}, std::tuple{}, { .mode = mode });
    REQUIRE_FALSE(result);
    REQUIRE(result.error().size() == 1);
    const auto* error = std::get_if<givm::effect_command_not_allowed>(&result.error().front().reason);
    REQUIRE(error);
    CHECK(error->category == givm::event_category::immediate);
    CHECK(std::string{ error->command } == (kind == scenario::forbid_segment ? "end_segment" : "settle"));
}
}
