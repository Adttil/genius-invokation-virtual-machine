#include <cstddef>
#include <array>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"

namespace givm_test::executor_instructions::attack_flags
{
constexpr std::array<std::size_t, 1> draw_positions_1{ 0 };

namespace
{
    constexpr auto combined_flags = givm::skill_flag_bits::charged_attack | givm::skill_flag_bits::plunging_attack;
    static_assert(combined_flags.contains(givm::skill_flag_bits::charged_attack));
    static_assert(combined_flags.to_damage_flags().contains(givm::damage_flag_bits::plunging_attack));
    constexpr auto combined_damage = givm::damage_flag_bits::skill_damage | givm::damage_flag_bits::normal_attack;
    static_assert(combined_damage.contains(givm::damage_flag_bits::skill_damage));
    static_assert(combined_damage.contains(givm::damage_flag_bits::normal_attack));

    static_assert([]
    {
        using skill = givm::skill_flag_bits;
        using damage = givm::damage_flag_bits;
        constexpr std::array properties{ skill::normal_attack, skill::elemental_skill,
            skill::elemental_burst, skill::charged_attack, skill::plunging_attack };
        constexpr std::array effects{ damage::normal_attack, damage::elemental_skill,
            damage::elemental_burst, damage::charged_attack, damage::plunging_attack };
        for(unsigned mask = 0; mask < (1u << properties.size()); ++mask)
        {
            givm::skill_flags flags;
            givm::damage_flags expected{ damage::skill_damage };
            for(std::size_t i = 0; i != properties.size(); ++i)
                if(mask & (1u << i))
                {
                    flags.set(properties[i]);
                    expected.set(effects[i]);
                }
            if(flags.to_damage_flags().value() != expected.value()) return false;
        }
        return true;
    }());

    struct burst_attachment : givm::test::named_definition_source<givm::definition_category::attachment>
    {
        auto tags() const { return std::array{ "elemental_burst", "always_charged", "always_plunging" }; }
    };

    struct attack_log
    {
        std::vector<givm::skill_flags> costs;
        std::vector<givm::skill_flags> effects;
        std::vector<givm::skill_flags> used;
        std::vector<givm::damage_flags> damage;
        bool fast_skill = false;
        std::size_t switches = 0;
    };

    struct attack_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type { attack_log* log; givm::normal_effect effect; };
        attack_log* log;
        bool normal;
        bool hidden = false;
        std::string_view name() const { return normal ? "Normal" : "Elemental"; }
        auto tags() const
        {
            if(hidden) return std::vector<std::string_view>{ "normal_attack", "hidden_skill", "always_charged", "always_plunging" };
            return std::vector<std::string_view>{ normal ? "normal_attack" : "elemental_skill" };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            if(log->switches)
            {
                const givm::set_active_character next{ .target = { givm::relative_player::self, 1 } };
                return { log, context.add_normal_effect(std::vector(log->switches, next)) };
            }
            return { log, context.add_normal_effect(std::tuple{ givm::deal_damage{} }) };
        }
        static givm::action_cost_requirement query(const definition_type&, const givm::skill_initial_cost&)
        {
            return { .dice_requirement = { .any = 3 } };
        }
        static givm::preview_effect handle(const definition_type& data,
                                         givm::cost_of_skill& event, givm::handle_context<givm::skill_view, givm::event_category::preview>& context)
        {
            const auto self = context.entity();
            if(self.id() != event.skill) return {};
            data.log->costs.push_back(event.flags);
            if(event.flags.contains(givm::skill_flag_bits::charged_attack)) --event.requirement.dice_requirement.any;
            return {};
        }
        static givm::immediate_effect handle(const definition_type& data,
                                         givm::skill_will_be_used& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            if(self.id() == event.skill && data.log->fast_skill) event.speed = givm::action_speed::fast;
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
                                         givm::this_skill_use& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            data.log->effects.push_back(event.flags);
            if(data.log->switches) return context.invoke(data.effect);
            return context.invoke(data.effect, givm::deal_damage_input{ std::array{ givm::damage{
                .source = self.id(), .target = givm::relative_character_target{ givm::relative_player::opponent },
                .value = 1, .type = givm::damage_type::physical, .flags = event.flags.to_damage_flags()
            } } });
        }
        static givm::immediate_effect handle(const definition_type& data,
                                         givm::damage_effect& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            if(const auto id = event.source.template get_if<givm::entity_category::skill>(); id && *id == self.id())
                data.log->damage.push_back(event.flags);
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
                                         givm::skill_used& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            if(self.id() == event.skill) data.log->used.push_back(context.library().used_skill_flags(event, context.table()));
            return {};
        }
    };

    struct plunge_attachment
    {
        static constexpr auto category = givm::definition_category::attachment;
        struct definition_type { attack_log* log; givm::normal_effect remove; };
        attack_log* log;
        bool grants_plunge;
        bool controlled = false;
        std::string_view name() const { return grants_plunge ? "Plunge" : "Listener"; }
        auto tags() const
        {
            return std::array<std::string_view, 1>{ grants_plunge ? "normal_as_plunging" : controlled ? "control" : "listener" };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log, grants_plunge ? context.add_normal_effect(givm::remove_attachment{}) : givm::normal_effect{} };
        }
        static givm::normal_effect handle(const definition_type& data, givm::skill_used& event,
            givm::handle_context<givm::attachment_view>& context, std::uint32_t)
        {
            data.log->used.push_back(context.library().used_skill_flags(event, context.table()));
            if(data.remove) return context.invoke(data.remove, givm::remove_attachment_input{ context.entity().id() });
            return {};
        }
    };

    struct attack_setup
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { givm::normal_effect body; };
        std::string_view name() const { return "AttackSetup"; }
        auto attachment_dependencies() const { return std::array<std::string_view, 2>{ "Listener", "Plunge" }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            using namespace givm;
            const auto use = context.add_normal_effect(use_skill{ .normal_attack = true });
            return { context.add_normal_effect(
                add_attachment{ .definition = context.resolve_id<definition_category::attachment>("Plunge") },
                defer_program{ fixed_defer_invoke(use) },
                add_attachment{ .definition = context.resolve_id<definition_category::attachment>("Listener") }) };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static givm::normal_effect handle(const definition_type& data, givm::battle_started&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t)
        {
            return context.invoke(data.body);
        }
    };

    struct attack_character
    {
        static constexpr auto category = givm::definition_category::character;
        using definition_type = std::array<givm::optional_definition_id<givm::definition_category::skill>, 2>;
        constexpr std::string_view name() const { return "AttackCharacter"; }
        constexpr auto skill_dependencies() const { return std::array<std::string_view, 2>{ "Normal", "Elemental" }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.resolve_id<givm::definition_category::skill>("Normal"), context.resolve_id<givm::definition_category::skill>("Elemental") };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static givm::optional_definition_id<givm::definition_category::skill> query(const definition_type& data, const givm::character_initial_skill& query)
        {
            return query.skill_index < data.size() ? data[query.skill_index] : givm::optional_definition_id<givm::definition_category::skill>{};
        }
    };

    struct attack_card
    {
        static constexpr auto category = givm::definition_category::card;
        struct definition_type { givm::card_state state; givm::normal_effect effect; };
        bool fast = true;
        bool switch_character = false;
        std::int32_t switch_offset = 1;
        constexpr std::string_view name() const { return "AttackCard"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { { .cost = { .speed = fast ? givm::action_speed::fast : givm::action_speed::combat } },
                switch_character ? context.add_normal_effect(std::tuple{
                    givm::set_active_character{ givm::relative_character_target{ givm::relative_player::self, switch_offset } }
                }) : givm::normal_effect{} };
        }
        static givm::card_state query(const definition_type& data, const givm::card_initial_state&) { return data.state; }
        static givm::normal_effect handle(const definition_type& data,
                                         givm::this_card_play&, givm::handle_context<givm::hand_card_view>& context, std::uint32_t = 0)
        {
            return data.effect ? context.invoke(data.effect) : givm::normal_effect{};
        }
    };

    inline auto compile_attacks(givm::compile_mode mode, attack_log& log, std::uint32_t dice = 6, attack_card card = {})
    {
        return givm::test::compile_definitions_with_program(mode, std::tuple{
            givm::select_active_character_both{},
            givm::start_dice_roll_phase{ .count = dice, .reroll_count = { 0, 0 } },
            givm::draw_cards{ .position = 0, .count = 1 }, givm::begin_action{}
        }, std::tuple{}, attack_source{ &log, true }, attack_source{ &log, false }, attack_character{}, card);
    }

    inline givm::table attack_table(const givm::definition_library& library, const givm::issued_id_map& ids)
    {
        givm::table table{ { .self_player = givm::player_id{ 0 } } };
        const auto character = ids.get_id<givm::definition_category::character>("AttackCharacter");
        load_deck(table, library, { .cards = { ids.get_id<givm::definition_category::card>("AttackCard") },
            .characters = { character, character } }, { .characters = { character } });
        return table;
    }

    inline givm::execution_state advance(givm_test::executor_driver& executor, const givm::definition_library& library, givm::table& table, bool select_initial = true)
    {
        auto random = []() -> std::uint32_t { return std::to_underlying(givm::elemental_dice::omni); };
        auto state = executor.advance(library, table, random);
        if(select_initial && state == givm::execution_state::initial_active_character_selection)
        {
            executor.submitted(executor.view_in<givm::execution_state::initial_active_character_selection>().select(library, table, givm_test::omni_random, { givm::player_id{ 0 }, 0 }));
            REQUIRE(givm_test::is_remaining_active_character_selection(executor.advance(library, table, random)));
            executor.submitted(executor.with_view<givm::execution_state::remaining_active_character_selection1, givm::execution_state::remaining_active_character_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, givm_test::omni_random, { givm::player_id{ 1 }, 0 }); }));
            state = executor.advance(library, table, random);
        }
        while(state == givm::execution_state::active_character_changed || state == givm::execution_state::action_started
            || state == givm::execution_state::initial_active_characters_selected
            || state == givm::execution_state::health_reduced || state == givm::execution_state::round_end_declared)
            state = executor.advance(library, table, random);
        return state;
    }

    inline void return_to_player_zero(givm_test::executor_driver& executor, const givm::definition_library& library, givm::table& table)
    {
        if(table.state().active_player == givm::player_id{ 1 })
        {
            executor.submitted(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.declare_round_end(library, table, givm_test::omni_random); }));
            REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
        }
    }
}

TEST_CASE("skill and attachment definitions keep distinct skill properties", "[attack-flags][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    attack_log log;
    const auto [original, ids] = givm::test::compile_definitions_with_program(mode, std::tuple{}, std::tuple{},
        attack_source{ &log, false }, burst_attachment{ { "Burst" } },
        givm::test::named_definition_source<givm::definition_category::attachment>{ "Plain" });
    const auto library = original;
    using enum givm::definition_category;
    using flag = givm::skill_flag_bits;
    CHECK(library.skill_flags(ids.get_id<skill>("Elemental")).value() == givm::skill_flags{ flag::elemental_skill }.value());
    CHECK(library.skill_flags(ids.get_id<attachment>("Burst")).value() ==
        (flag::elemental_burst | flag::charged_attack | flag::plunging_attack).value());
    CHECK(library.skill_flags(ids.get_id<attachment>("Plain")).value() == 0);
}

TEST_CASE("normal attack previews preserve prepayment charged and plunging flags through damage", "[attack-flags][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    attack_log log;
    const auto [library, ids] = compile_attacks(mode, log);
    auto table = attack_table(library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    auto action = executor.view_in<givm::execution_state::action_selection0>();
    const auto quote_1 = action.calculate_skill_cost(library, table, 0);
    const auto flags = action.skill_cost(quote_1).flags;
    CHECK(flags.contains(givm::skill_flag_bits::normal_attack));
    CHECK(flags.contains(givm::skill_flag_bits::charged_attack));
    CHECK(flags.contains(givm::skill_flag_bits::plunging_attack));
    CHECK(action.skill_cost(quote_1).requirement.dice_requirement.any == 2);
    givm::dice_counts payment;
    payment[givm::elemental_dice::omni] = 2;
    REQUIRE(action.skill_payment_validate(table, quote_1, payment) == givm::skill_payment_validation::valid);
    executor.submitted(action.use_skill_with_cached_cost(library, table, givm_test::omni_random, quote_1, payment));
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    CHECK(table[givm::player_id{ 0 }].state().dice.total() == 4);
    CHECK(table[givm::player_id{ 0 }].state().plunging == givm::plunging_status::none);
    REQUIRE(log.effects.size() == 1);
    REQUIRE(log.used.size() == 1);
    REQUIRE(log.damage.size() == 1);
    CHECK(log.effects[0].value() == flags.value());
    CHECK(log.used[0].value() == flags.value());
    CHECK(log.damage[0].contains(givm::damage_flag_bits::charged_attack));
    CHECK(log.damage[0].contains(givm::damage_flag_bits::plunging_attack));
    return_to_player_zero(executor, library, table);
    const auto quote_2 = executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.calculate_skill_cost(library, table, 0); });
    const auto next = executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.skill_cost(quote_2); }).flags;
    CHECK(next.contains(givm::skill_flag_bits::charged_attack));
    CHECK_FALSE(next.contains(givm::skill_flag_bits::plunging_attack));
}

TEST_CASE("charged attack uses even dice counts including zero and ignores non-normal skills", "[attack-flags]")
{
    const auto dice = GENERATE(0u, 5u, 6u);
    attack_log log;
    const auto [library, ids] = compile_attacks(givm::compile_mode::normal, log, dice);
    auto table = attack_table(library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    const auto action = executor.view_in<givm::execution_state::action_selection0>();
    const auto quote_1 = action.calculate_skill_cost(library, table, 0);
    CHECK(action.skill_cost(quote_1).flags.contains(givm::skill_flag_bits::charged_attack) == (dice % 2 == 0));
    const auto quote_2 = action.calculate_skill_cost(library, table, 1);
    const auto flags = action.skill_cost(quote_2).flags;
    CHECK(flags.contains(givm::skill_flag_bits::elemental_skill));
    CHECK_FALSE(flags.contains(givm::skill_flag_bits::charged_attack));
    CHECK_FALSE(flags.contains(givm::skill_flag_bits::plunging_attack));
}

TEST_CASE("playing a card of either speed preserves plunging eligibility", "[attack-flags][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const bool fast = GENERATE(false, true);
    const bool switch_character = GENERATE(false, true);
    attack_log log;
    const auto [library, ids] = compile_attacks(mode, log, 6, attack_card{ fast, switch_character });
    auto table = attack_table(library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    executor.submitted(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.play_card(library, table, givm_test::omni_random, 0, {}); }));
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    return_to_player_zero(executor, library, table);
    CHECK(table[givm::player_id{ 0 }].state().plunging == givm::plunging_status::eligible);
    const auto quote_1 = executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.calculate_skill_cost(library, table, 0); });
    const auto flags = executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.skill_cost(quote_1); }).flags;
    CHECK(flags.contains(givm::skill_flag_bits::plunging_attack));
}

TEST_CASE("a character skill consumes plunging eligibility at either speed", "[attack-flags][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const bool fast = GENERATE(false, true);
    attack_log log{ .fast_skill = fast };
    const auto [library, ids] = compile_attacks(mode, log);
    auto table = attack_table(library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    givm::dice_counts payment;
    payment[givm::elemental_dice::omni] = 3;
    executor.submitted(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.use_skill(library, table, givm_test::omni_random, 1, payment); }));
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    CHECK(table[givm::player_id{ 0 }].state().plunging == givm::plunging_status::none);
}

TEST_CASE("switches during a skill reserve plunge eligibility for the next attack", "[attack-flags][compile-mode]")
{
    using namespace givm;
    const auto mode = GENERATE(compile_mode::normal, compile_mode::observed);
    const bool full_cycle = GENERATE(false, true);
    attack_log log{ .fast_skill = true, .switches = full_cycle ? 3uz : 1uz };
    const auto [library, ids] = compile_attacks(mode, log);
    const auto id = ids.get_id<definition_category::character>("AttackCharacter");
    const auto owner = player_id{ 0 };
    givm::table table{ { .self_player = owner } };
    load_deck(table, library, { .cards = { ids.get_id<definition_category::card>("AttackCard") },
        .characters = { id, id, id } }, { .characters = { id } });
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(advance(executor, library, table) == execution_state::action_selection0);
    dice_counts payment;
    payment[elemental_dice::omni] = full_cycle ? 2 : 3;
    const auto action = executor.view_in<execution_state::action_selection0>();
    executor.submitted(action.use_skill(library, table, givm_test::omni_random, full_cycle ? 0 : 1, payment));
    REQUIRE(advance(executor, library, table) == execution_state::action_selection0);
    REQUIRE(log.effects.size() == 1);
    REQUIRE(log.used.size() == 1);
    CHECK(log.effects[0].contains(skill_flag_bits::plunging_attack) == full_cycle);
    CHECK_FALSE(log.used[0].contains(skill_flag_bits::plunging_attack));
    CHECK(table[owner].state().active_character == character_id{ owner, full_cycle ? 0u : 1u });
    CHECK(table[owner].state().plunging == plunging_status::eligible);
    const auto next = executor.view_in<execution_state::action_selection0>();
    const auto quote = next.calculate_skill_cost(library, table, 0);
    CHECK(next.skill_cost(quote).flags.contains(skill_flag_bits::plunging_attack));
}

TEST_CASE("selecting the current character leaves eligibility unchanged", "[attack-flags][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    attack_log log;
    const auto [library, ids] = compile_attacks(mode, log, 6, attack_card{ false, true, 0 });
    auto table = attack_table(library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    executor.submitted(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.play_card(library, table, givm_test::omni_random, 0, {}); }));
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    CHECK(table[givm::player_id{ 0 }].state().plunging == givm::plunging_status::eligible);
}

TEST_CASE("hidden attacks can be requested and force their properties without a paid action", "[attack-flags][use_skill]")
{
    using namespace givm;
    attack_log log;
    const auto [library, ids] = givm::test::compile_definitions_with_program(compile_mode::normal,
        std::tuple{ use_skill{ .normal_attack = true }, settle{}, begin_action{} }, std::tuple{},
        attack_source{ &log, true, true }, attack_source{ &log, false }, attack_character{});
    const auto id = ids.get_id<definition_category::character>("AttackCharacter");
    givm::table board{ { .self_player = player_id{ 0 } },
        { .active_character = character_id{ player_id{ 0 }, 0 } }, { .active_character = character_id{ player_id{ 1 }, 0 } } };
    load_deck(board, library, { .characters = { id } }, { .characters = { id } });
    givm::executor execution;
    REQUIRE(execution.start(library, board).resume(library, board, givm_test::zero_random) == execution_state::action_selection0);
    REQUIRE(log.effects.size() == 1);
    REQUIRE(log.used.size() == 1);
    CHECK(log.effects[0].contains(skill_flag_bits::charged_attack));
    CHECK(log.effects[0].contains(skill_flag_bits::plunging_attack));
    CHECK(log.used[0].value() == log.effects[0].value());
    const auto action = execution.view_in<execution_state::action_selection0>();
    REQUIRE(action.skill_count() == 1);
    CHECK(board[action.skill_id(0)].definition_id() == ids.get_id<definition_category::skill>("Elemental"));
}

TEST_CASE("later skill-used responders observe removal of normal-as-plunging", "[attack-flags][use_skill]")
{
    using namespace givm;
    attack_log log;
    const bool controlled = GENERATE(false, true);
    const auto setup = givm::test::with_passive_skill(attack_setup{});
    const auto [library, ids] = givm::test::compile_definitions_with_program(compile_mode::normal,
        std::tuple{ start_battle{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{},
        attack_source{ &log, true }, attack_source{ &log, false }, attack_character{}, setup,
        plunge_attachment{ &log, true }, plunge_attachment{ &log, false, controlled });
    const auto id = ids.get_id<definition_category::character>("AttackCharacter");
    givm::table board{ { .round_number = 1, .self_player = player_id{ 0 } },
        { .active_character = character_id{ player_id{ 0 }, 0 } }, { .active_character = character_id{ player_id{ 1 }, 0 } } };
    load_deck(board, library, { .characters = { id, ids.get_id<definition_category::character>(setup.name()) } },
        { .characters = { id } });
    givm::executor execution;
    REQUIRE(execution.start(library, board).resume(library, board, givm_test::zero_random) == execution_state::finished);
    if(controlled)
    {
        CHECK(log.effects.empty());
        CHECK(log.used.empty());
        return;
    }
    REQUIRE(log.used.size() == 3);
    CHECK(log.used[0].contains(skill_flag_bits::plunging_attack));
    CHECK(log.used[1].contains(skill_flag_bits::plunging_attack));
    CHECK_FALSE(log.used[2].contains(skill_flag_bits::plunging_attack));
}

TEST_CASE("round end clears plunging eligibility on both sides even without a listener", "[attack-flags]")
{
    using namespace givm;
    attack_log log;
    const auto [library, ids] = givm::test::compile_definitions_with_program(compile_mode::normal,
        std::tuple{ end_round{}, settle{}, end_game{ game_result::both_loss } }, std::tuple{},
        attack_source{ &log, true }, attack_source{ &log, false }, attack_character{});
    const auto id = ids.get_id<definition_category::character>("AttackCharacter");
    givm::table board{ { .self_player = player_id{ 0 } },
        { .active_character = character_id{ player_id{ 0 }, 0 }, .plunging = plunging_status::eligible },
        { .active_character = character_id{ player_id{ 1 }, 0 }, .plunging = plunging_status::eligible } };
    load_deck(board, library, { .characters = { id } }, { .characters = { id } });
    givm::executor execution;
    REQUIRE(execution.start(library, board).resume(library, board, givm_test::zero_random) == execution_state::finished);
    CHECK(board[player_id{ 0 }].state().plunging == plunging_status::none);
    CHECK(board[player_id{ 1 }].state().plunging == plunging_status::none);
}

TEST_CASE("initial character choices grant plunging opportunities and library copies preserve skill tags", "[attack-flags][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    attack_log log;
    const auto [original, ids] = givm::test::compile_definitions_with_program(mode, std::tuple{
        givm::select_active_character_both{}, givm::start_dice_roll_phase{ .count = 6, .reroll_count = { 0, 0 } },
        givm::begin_action{}
    }, std::tuple{}, attack_source{ &log, true }, attack_source{ &log, false }, attack_character{}, attack_card{});
    auto library = original;
    CHECK(library.skill_flags(ids.get_id<givm::definition_category::skill>("Normal")).contains(givm::skill_flag_bits::normal_attack));
    auto table = attack_table(library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(advance(executor, library, table, false) == givm::execution_state::initial_active_character_selection);
    executor.submitted(executor.view_in<givm::execution_state::initial_active_character_selection>().select(library, table, givm_test::omni_random, { givm::player_id{ 0 }, 1 }));
    REQUIRE(givm_test::is_remaining_active_character_selection(advance(executor, library, table, false)));
    executor.submitted(executor.with_view<givm::execution_state::remaining_active_character_selection1, givm::execution_state::remaining_active_character_selection1>([&](auto view) -> decltype(auto) { return view.select(library, table, givm_test::omni_random, { givm::player_id{ 1 }, 0 }); }));
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table, false)));
    CHECK(table[givm::player_id{ 0 }].state().plunging == givm::plunging_status::eligible);
    CHECK(table[givm::player_id{ 1 }].state().plunging == givm::plunging_status::eligible);
    const auto quote_1 = executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.calculate_skill_cost(library, table, 0); });
    CHECK(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.skill_cost(quote_1); })
        .flags.contains(givm::skill_flag_bits::plunging_attack));
}
}
