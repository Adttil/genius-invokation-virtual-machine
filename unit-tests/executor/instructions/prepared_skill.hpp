#include <optional>
#include <array>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/basic_definitions.hpp>
#include <givm/executor.hpp>

#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::prepared_skill
{
namespace
{
    constexpr givm::player_id owner{ 0 };
    constexpr givm::player_id opponent{ 1 };
    constexpr givm::character_id actor{ owner, 0 };
    constexpr givm::character_id ally{ owner, 1 };
    constexpr givm::character_id target{ opponent, 0 };

    struct prepared_log
    {
        const givm::definition_library* library = nullptr;
        std::vector<std::string> events;
        std::vector<givm::attachment_id> effects;
        std::vector<givm::attachment_id> removed;
        std::vector<givm::attachment_id> expired_preparations;
        std::vector<givm::player_id> opportunities;
        std::vector<bool> plunge_at_damage;
        std::vector<std::size_t> remaining_at_removal;
        std::size_t skill_notifications = 0;
        std::size_t technique_notifications = 0;
        std::size_t payment_notifications = 0;
        std::size_t switches = 0;
        bool pause_removal = false;
    };

    struct preparation_source
    {
        static constexpr auto category = givm::definition_category::attachment;
        struct definition_type
        {
            prepared_log* log;
            std::string_view name;
            givm::action_speed speed;
            givm::normal_effect effect;
            givm::normal_effect remove;
        };
        prepared_log* log;
        std::string_view source_name;
        givm::action_speed speed = givm::action_speed::combat;
        std::string_view name() const { return source_name; }
        auto tags() const
        {
            return std::array<std::string_view, 2>{ "preparing_skill",
                source_name == "CombatPreparation" ? "elemental_skill" : "ordinary" };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log, source_name, speed,
                context.add_normal_effect(givm::remove_attachment{}, givm::settle{}, givm::deal_damage{}),
                context.add_normal_effect(givm::remove_attachment{}) };
        }
        static constexpr givm::attachment_state query(const definition_type&, const givm::attachment_state_limit&)
        {
            return { .count = 3 };
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::this_action_replacement& event, givm::handle_context<givm::attachment_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            CHECK(event.attachment == self.id());
            CHECK(self.is_valid());
            CHECK(context.library().is_preparing_skill(self.definition_id()));
            CHECK(event.flags.contains(givm::skill_flag_bits::elemental_skill) == (data.name == "CombatPreparation"));
            CHECK(context.table()[owner].state().can_charge);
            STATIC_REQUIRE(std::same_as<decltype(self.definition_id()), givm::definition_id<givm::definition_category::attachment>>);
            CHECK(self.character().id() == actor);
            CHECK(self.state().count != 0);
            data.log->events.push_back("effect:" + std::string{ data.name });
            data.log->effects.push_back(self.id());
            event.speed = data.speed;
            return context.invoke(data.effect, givm::remove_attachment_input{ self.id() }, givm::deal_damage_input{ std::array{ givm::damage{
                .source = self.id(), .target = givm::relative_character_target{ givm::relative_player::opponent },
                .value = self.state().count, .type = givm::damage_type::physical,
                .flags = givm::damage_flag_bits::prepared_skill } } });
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::active_character_changed& event, givm::handle_context<givm::attachment_view>& context, std::uint32_t)
        {
            if(event.previous != context.entity().character().id()) return {};
            return context.invoke(data.remove, givm::remove_attachment_input{ context.entity().id() });
        }
    };

    struct tagged_attachment
    {
        static constexpr auto category = givm::definition_category::attachment;
        struct definition_type {};
        std::string_view source_name;
        std::string_view tag;
        std::string_view name() const { return source_name; }
        auto tags() const { return std::array{ tag }; }
        definition_type compile(givm::definition_compile_context&) const { return {}; }
    };

    template<class TProgram>
    struct observer_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type { prepared_log* log; givm::normal_effect pause; givm::normal_effect initialization; };
        prepared_log* log;
        TProgram program;
        std::string_view name() const { return "PreparedObserver"; }
        auto attachment_dependencies() const
        {
            return std::array<std::string_view, 6>{ "FastPreparation", "CombatPreparation", "LaterPreparation",
                "Immunity", "PlainAttachment", "frozen-3.3.0-genshin_impact" };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log, context.add_normal_effect(std::tuple{ givm::replace_cards{ owner } }),
                context.add_normal_effect(program(context)) };
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::battle_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            return context.invoke(data.initialization);
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::before_action&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            data.log->opportunities.push_back(context.table().state().active_player);
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::attachment_added& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto added = context.table()[event.attachment];
            if(not added && context.library().is_preparing_skill(added.definition_id()))
                data.log->expired_preparations.push_back(event.attachment);
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::attachment_removed& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto removed = context.table()[event.attachment];
            const auto definition = (*data.log->library)[removed.definition_id()];
            if(not definition.template can_handle<givm::this_action_replacement, givm::entity_category::attachment>()) return {};
            CHECK_FALSE(removed.is_valid());
            data.log->events.push_back("removed:" + std::string{ definition.name() });
            data.log->removed.push_back(event.attachment);
            std::size_t remaining = 0;
            for(const auto attachment : removed.character().attachments())
                if((*data.log->library)[attachment.definition_id()].template can_handle<givm::this_action_replacement, givm::entity_category::attachment>())
                    ++remaining;
            data.log->remaining_at_removal.push_back(remaining);
            if(data.log->pause_removal)
            {
                data.log->pause_removal = false;
                return context.invoke(data.pause);
            }
            return {};
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::damage_calculation& event, givm::handle_context<givm::skill_view, givm::event_category::immediate>&, std::uint32_t = 0)
        {
            if(not event.flags.contains(givm::damage_flag_bits::prepared_skill)) return {};
            REQUIRE(event.source.template holds<givm::entity_category::attachment>());
            CHECK(event.source.template get<givm::entity_category::attachment>() == data.log->effects.back());
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::after_damage& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            if(not event.flags.contains(givm::damage_flag_bits::prepared_skill)) return {};
            const auto source = data.log->effects.back();
            CHECK_FALSE(context.table()[source].is_valid());
            CHECK_FALSE(event.flags.contains(givm::damage_flag_bits::skill_damage));
            CHECK_FALSE(event.flags.contains(givm::damage_flag_bits::charged_attack));
            CHECK_FALSE(event.flags.contains(givm::damage_flag_bits::plunging_attack));
            data.log->events.push_back("damage:" + std::string{ (*data.log->library)[context.table()[source].definition_id()].name() });
            data.log->plunge_at_damage.push_back(context.table()[owner].state().plunging == givm::plunging_status::eligible);
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::active_character_changed&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            ++data.log->switches;
            return {};
        }
        static givm::preview_effect handle(const definition_type&,
            givm::cost_of_switch& event, givm::handle_context<givm::skill_view, givm::event_category::preview>&)
        {
            event.requirement.dice_requirement.any = 0;
            return {};
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::skill_will_be_used&, givm::handle_context<givm::skill_view, givm::event_category::immediate>&, std::uint32_t = 0)
        {
            ++data.log->skill_notifications;
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::skill_used&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            ++data.log->skill_notifications;
            return {};
        }
        static givm::immediate_effect handle(const definition_type& data,
            givm::technique_will_be_used&, givm::handle_context<givm::skill_view, givm::event_category::immediate>&, std::uint32_t = 0)
        {
            ++data.log->technique_notifications;
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::technique_used&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            ++data.log->technique_notifications;
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::dice_removed&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            ++data.log->payment_notifications;
            return {};
        }
        static givm::normal_effect handle(const definition_type& data,
            givm::energy_changed&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            ++data.log->payment_notifications;
            return {};
        }
    };

    struct observer_character
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { givm::optional_definition_id<givm::definition_category::skill> observer; };
        std::string_view name() const { return "PreparedCharacter"; }
        auto skill_dependencies() const { return std::array{ std::string_view{ "PreparedObserver" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.resolve_id<givm::definition_category::skill>("PreparedObserver") };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 20, .max_energy = 3, .health = 20, .energy = 3 };
        }
        static givm::optional_definition_id<givm::definition_category::skill> query(const definition_type& data, const givm::character_initial_skill& query)
        {
            return query.skill_index == 0 ? data.observer : givm::optional_definition_id<givm::definition_category::skill>{};
        }
    };

    template<class TProgram>
    auto compile_scenario(prepared_log& log, bool observed, TProgram program,
        std::span<const givm::any_command> round = {})
    {
        const observer_source observer{ &log, program };
        const observer_character character;
        const givm::test::initialized_character_source ordinary{ "PlainCharacter", { .max_health = 20, .health = 20 } };
        const preparation_source fast{ &log, "FastPreparation", givm::action_speed::fast };
        const preparation_source combat{ &log, "CombatPreparation" };
        const preparation_source later{ &log, "LaterPreparation" };
        const tagged_attachment immunity{ "Immunity", "control_immunity" };
        const tagged_attachment plain{ "PlainAttachment", "ordinary" };
        const auto basics = givm::genshin_impact::reaction_names_3_3_0;
        givm::definition_source_library sources;
        REQUIRE(sources.add(givm::genshin_impact::reaction_sources_3_3_0()));
        REQUIRE(sources.add(observer, character, ordinary, fast, combat, later, immunity, plain,
            givm::genshin_impact::frozen_3_3_0));
        return givm_test::require_success(compile(sources, basics, std::tuple{ givm::start_battle{}, givm::settle{} }, round,
            { .mode = observed ? givm::compile_mode::observed : givm::compile_mode::normal }));
    }

    givm::table make_table(prepared_log& log, const givm::definition_library& library, const givm::issued_id_map& ids)
    {
        log.library = &library;
        givm::dice_counts dice;
        dice[givm::elemental_dice::omni] = 2;
        givm::table table{ { .round_number = 1, .self_player = owner },
            { .dice = dice, .active_character = actor, .plunging = givm::plunging_status::eligible },
            { .active_character = target } };
        const auto ordinary = ids.get_id<givm::definition_category::character>("PlainCharacter");
        load_deck(table, library,
            { .characters = { ids.get_id<givm::definition_category::character>("PreparedCharacter"), ordinary } },
            { .characters = { ordinary, ordinary } });
        return table;
    }

    givm::add_attachment add(givm::definition_compile_context& context, std::string_view name, std::uint32_t count = 1)
    {
        return { .definition = context.resolve_id<givm::definition_category::attachment>(name), .state = { count } };
    }

    struct zero_random { std::uint32_t operator()() const { return 0; } };

    givm::execution_state advance(givm_test::executor_driver& executor, const givm::definition_library& library, givm::table& table)
    {
        zero_random random;
        for(std::size_t steps = 0; steps != 100; ++steps)
        {
            const auto state = executor.advance(library, table, random);
            switch(state)
            {
            case givm::execution_state::action_started:
            case givm::execution_state::active_character_changed:
            case givm::execution_state::health_reduced:
            case givm::execution_state::round_started:
            case givm::execution_state::round_end_declared:
            case givm::execution_state::round_ending:
                break;
            default:
                return state;
            }
        }
        FAIL("prepared action did not reach an input or finish");
        return givm::execution_state::finished;
    }
}

TEST_CASE("queued additions retain the preparation tag after removal", "[prepared-skill][attachment-added]")
{
    const bool observed = GENERATE(false, true);
    prepared_log log;
    const auto [library, ids] = compile_scenario(log, observed, [](givm::definition_compile_context& context)
    {
        const auto preparation = add(context, "CombatPreparation");
        const auto plain = add(context, "PlainAttachment");
        return std::tuple{ preparation, plain,
            givm::remove_attachment{ .target = { .selector = preparation.definition } },
            givm::remove_attachment{ .target = { .selector = plain.definition } },
            givm::settle{}, givm::end_game{ givm::game_result::both_loss } };
    });
    auto table = make_table(log, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(advance(executor, library, table) == givm::execution_state::finished);
    REQUIRE(log.removed.size() == 1);
    CHECK(log.expired_preparations == log.removed);
}

TEST_CASE("prepared attachments consume consecutive action opportunities in order without payment", "[prepared-skill][action]")
{
    const bool observed = GENERATE(false, true);
    prepared_log log;
    const auto [library, ids] = compile_scenario(log, observed, [&](givm::definition_compile_context& context)
    {
        return std::tuple{ add(context, "FastPreparation", 1), add(context, "CombatPreparation", 2),
            add(context, "LaterPreparation", 3), givm::begin_action{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } };
    });
    auto table = make_table(log, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    CHECK(log.events == std::vector<std::string>{ "effect:FastPreparation", "removed:FastPreparation", "damage:FastPreparation",
        "effect:CombatPreparation", "removed:CombatPreparation", "damage:CombatPreparation" });
    CHECK(log.opportunities == std::vector<givm::player_id>{ owner, owner, opponent });
    CHECK(log.plunge_at_damage == std::vector<bool>{ true, false });
    CHECK(table[owner].state().plunging == givm::plunging_status::none);
    CHECK(log.remaining_at_removal == std::vector<std::size_t>{ 2, 1 });
    CHECK(log.effects == log.removed);
    CHECK(log.payment_notifications == 0);
    CHECK(log.skill_notifications == 0);
    CHECK(log.technique_notifications == 0);
    CHECK(table[owner].state().dice.total() == 2);
    CHECK(table[actor].state().energy == 3);
    CHECK(table[target].state().health == 17);
    CHECK(table.state().active_player == opponent);
    CHECK(table.state().self_player == owner);
    REQUIRE(std::ranges::distance(table[actor].attachments()) == 1);
    CHECK((*table[actor].attachments().begin()).definition_id() == ids.get_id<givm::definition_category::attachment>("LaterPreparation"));
}

TEST_CASE("control preserves a prepared attachment through declarations until the next round", "[prepared-skill][control]")
{
    const bool observed = GENERATE(false, true);
    prepared_log log;
    const std::array<givm::any_command, 5> round{ givm::start_round{}, givm::settle{}, givm::begin_action{},
        givm::settle{}, givm::end_game{ givm::game_result::both_loss } };
    const auto [library, ids] = compile_scenario(log, observed, [&](givm::definition_compile_context& context)
    {
        return std::tuple{ add(context, "CombatPreparation", 2), add(context, "frozen-3.3.0-genshin_impact"),
            givm::begin_action{}, givm::end_round{}, givm::settle{} };
    }, round);
    auto table = make_table(log, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    CHECK(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.is_controlled(library, table); }));
    CHECK(log.effects.empty());
    executor.submitted(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.declare_round_end(library, table, givm_test::zero_random); }));
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    CHECK(table.state().active_player == opponent);
    CHECK(log.effects.empty());
    CHECK(std::ranges::distance(table[actor].attachments()) == 2);
    executor.submitted(executor.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.declare_round_end(library, table, givm_test::zero_random); }));
    REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    CHECK(table.state().round_number == 2);
    CHECK_FALSE(library.is_controlled(table[actor]));
    CHECK(table.state().active_player == opponent);
    CHECK(log.effects.size() == 1);
    CHECK(log.removed == log.effects);
    CHECK(std::ranges::empty(table[actor].attachments()));
    CHECK(table[target].state().health == 18);
}

TEST_CASE("only successful character changes cancel prepared attachments", "[prepared-skill][switch]")
{
    std::optional<givm::switch_cost_id> quote_1;
    const bool observed = GENERATE(false, true);
    enum class scenario { unchanged, forced, immune, voluntary, overloaded };
    const auto choice = GENERATE(scenario::unchanged, scenario::forced, scenario::immune, scenario::voluntary, scenario::overloaded);
    const bool cancelled = choice == scenario::forced || choice == scenario::voluntary || choice == scenario::overloaded;
    prepared_log log;
    const std::array damage{ givm::deal_damage{
        .source = { givm::relative_player::opponent, 0 }, .target = { givm::relative_player::self, 0 },
        .value = 1, .type = givm::damage_type::pyro } };
    const auto [library, ids] = compile_scenario(log, observed, [&](givm::definition_compile_context& context)
    {
        std::vector<givm::any_command> commands{ add(context, "CombatPreparation"), add(context, "LaterPreparation"),
            add(context, "PlainAttachment") };
        if(choice == scenario::voluntary)
        {
            commands.emplace_back(add(context, "frozen-3.3.0-genshin_impact"));
            commands.emplace_back(givm::begin_action{});
        }
        else if(choice == scenario::overloaded)
        {
            commands.emplace_back(givm::apply_element{ .source = givm::relative_character_target{},
                .target = givm::relative_character_target{}, .element = givm::element::electro });
            for(const auto& item : damage) commands.emplace_back(item);
        }
        else
        {
            if(choice == scenario::immune) commands.emplace_back(add(context, "Immunity"));
            commands.emplace_back(givm::set_active_character{
                givm::relative_character_target{ givm::relative_player::self, choice == scenario::unchanged ? 0 : 1 } });
        }
        commands.emplace_back(givm::settle{});
    commands.emplace_back(givm::end_game{ givm::game_result::both_loss });
        return commands;
    });
    auto table = make_table(log, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto state = advance(executor, library, table);
    if(choice == scenario::voluntary)
    {
        REQUIRE(givm_test::is_action_selection(state));
        const auto view = executor.view_in<givm::execution_state::action_selection0>();
        REQUIRE(view.is_controlled(library, table));
        REQUIRE(view.switch_target_count() == 1);
        quote_1 = view.calculate_switch_cost(library, table, 0);
        REQUIRE(view.switch_payment_validate(table, *quote_1, {}) == givm::switch_payment_validation::valid);
        executor.submitted(view.switch_active_character_with_cached_cost(library, table, givm_test::zero_random, *quote_1, {}));
        REQUIRE(givm_test::is_action_selection(advance(executor, library, table)));
    }
    else REQUIRE(state == givm::execution_state::finished);
    CHECK(log.effects.empty());
    CHECK(log.removed.size() == (cancelled ? 2 : 0));
    if(cancelled) CHECK(log.remaining_at_removal == std::vector<std::size_t>{ 1, 0 });
    CHECK(log.switches == (cancelled ? 1 : 0));
    CHECK(table[owner].state().active_character == (cancelled ? ally : actor));
    const auto plain = ids.get_id<givm::definition_category::attachment>("PlainAttachment");
    CHECK(std::ranges::any_of(table[actor].attachments(), [&](auto attachment) { return attachment.definition_id() == plain; }));
}

TEST_CASE("prepared effects resume after a removal response and copying the suspended game", "[prepared-skill][copy]")
{
    const bool observed = GENERATE(false, true);
    prepared_log log{ .pause_removal = true };
    const auto [library, ids] = compile_scenario(log, observed, [&](givm::definition_compile_context& context)
    {
        return std::tuple{ add(context, "CombatPreparation", 2), givm::begin_action{},
            givm::settle{}, givm::end_game{ givm::game_result::both_loss } };
    });
    auto table = make_table(log, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    REQUIRE(givm_test::is_card_selection(advance(executor, library, table)));
    CHECK(log.effects == log.removed);
    REQUIRE(log.removed.size() == 1);
    CHECK_FALSE(table[log.removed.front()].is_valid());
    CHECK(table[target].state().health == 20);
    auto copied_executor = executor;
    auto copied_table = table;
    const auto finish = [&](givm_test::executor_driver& running, givm::table& current)
    {
        running.submitted(running.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, current, givm_test::zero_random, {}); }));
        REQUIRE(givm_test::is_action_selection(advance(running, library, current)));
        CHECK(current[target].state().health == 18);
        CHECK(current.state().active_player == opponent);
        CHECK(current.state().self_player == owner);
        CHECK(current[owner].state().plunging == givm::plunging_status::none);
    };
    finish(executor, table);
    CHECK(copied_table[target].state().health == 20);
    finish(copied_executor, copied_table);
    CHECK(log.effects == log.removed);
}

TEST_CASE("switch cancellation resumes remaining removal notifications independently after copying", "[prepared-skill][switch][copy]")
{
    const bool observed = GENERATE(false, true);
    prepared_log log{ .pause_removal = true };
    const auto [library, ids] = compile_scenario(log, observed, [&](givm::definition_compile_context& context)
    {
        return std::tuple{ add(context, "CombatPreparation"), add(context, "LaterPreparation"),
            add(context, "PlainAttachment"),
            givm::set_active_character{ givm::relative_character_target{ givm::relative_player::self, 1 } },
            givm::settle{}, givm::end_game{ givm::game_result::both_loss } };
    });
    auto table = make_table(log, library, ids);
    givm_test::executor_driver executor;
    executor.start(library, table);
    if(observed)
    {
        zero_random random;
        REQUIRE(executor.advance(library, table, random) == givm::execution_state::active_character_changed);
        CHECK(table[owner].state().active_character == actor);
        CHECK(std::ranges::distance(table[actor].attachments()) == 3);
        CHECK(log.removed.empty());
    }
    REQUIRE(givm_test::is_card_selection(advance(executor, library, table)));
    REQUIRE(log.removed.size() == 1);
    CHECK(log.remaining_at_removal == std::vector<std::size_t>{ 1 });
    CHECK(log.switches == 1);
    CHECK(table[owner].state().active_character == ally);
    CHECK(std::ranges::distance(table[actor].attachments()) == 2);
    auto copied_executor = executor;
    auto copied_table = table;
    const auto finish = [&](givm_test::executor_driver& running, givm::table& current)
    {
        running.submitted(running.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, current, givm_test::zero_random, {}); }));
        REQUIRE(advance(running, library, current) == givm::execution_state::finished);
        CHECK(current[owner].state().active_character == ally);
        CHECK(current.state().self_player == owner);
        REQUIRE(std::ranges::distance(current[actor].attachments()) == 1);
        CHECK((*current[actor].attachments().begin()).definition_id() == ids.get_id<givm::definition_category::attachment>("PlainAttachment"));
        CHECK(current[target].state().health == 20);
    };
    finish(executor, table);
    REQUIRE(log.removed.size() == 2);
    CHECK(log.switches == 1);
    CHECK_FALSE(table[log.removed.front()].is_valid());
    CHECK_FALSE(table[log.removed.back()].is_valid());
    finish(copied_executor, copied_table);
    REQUIRE(log.removed.size() == 3);
    CHECK(log.removed[0] != log.removed[1]);
    CHECK(log.removed[1] == log.removed[2]);
    CHECK(log.remaining_at_removal == std::vector<std::size_t>{ 1, 0, 0 });
    CHECK(log.switches == 1);
    CHECK(log.effects.empty());
}
}
