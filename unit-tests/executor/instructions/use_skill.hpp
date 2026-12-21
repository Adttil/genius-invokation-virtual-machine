#include <optional>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <tuple>
#include <variant>
#include <vector>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../../table/test_definition_library.hpp"
#include "../test_character_source.hpp"

namespace givm_test::executor_instructions::use_skill
{
constexpr std::array<std::size_t, 1> draw_positions_1{ 0 };

namespace
{
    using skill_targets = std::array<givm::action_target_id, 2>;

    struct skill_log
    {
        std::vector<std::size_t> initial_skill_indices;
        std::vector<std::size_t> target_counts;
        std::vector<skill_targets> validated_targets;
        std::vector<skill_targets> effect_targets;
        std::vector<skill_targets> used_targets;
        std::vector<givm::skill_id> effects;
        std::vector<std::string> events;
        std::vector<std::array<std::uint32_t, 2>> resources_at_broadcast;
        std::vector<std::array<std::uint32_t, 2>> resources_at_draw;
        std::uint32_t initial_cost_queries = 0;
        std::uint32_t cost_queries = 0;
        std::uint32_t passive_responses = 0;
        std::uint32_t card_effects = 0;
        std::uint32_t extra_energy = 0;
        std::uint8_t extra_dice = 0;
        givm::optional_tag_id switch_energy_tag{};
        bool nested = false;
        bool cancelled = false;
        bool record = false;
        bool fast = false;
    };

    std::array<std::uint32_t, 2> resources(const givm::table& table)
    {
        const auto player = table[givm::player_id{ 0 }];
        return { player.state().dice.total(), table[*player.state().active_character].state().energy };
    }

    struct active_skill_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type
        {
            skill_log* log;
            givm::action_cost_requirement cost;
            givm::normal_effect effect;
        };
        skill_log* log;
        std::uint8_t dice = 1;
        std::uint32_t energy = 2;
        std::string_view energy_tag;

        std::string_view name() const noexcept { return "ActiveSkill"; }
        auto tags() const
        {
            std::vector<std::string_view> result{ "elemental_burst" };
            if(not energy_tag.empty()) result.push_back(energy_tag);
            return result;
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log, { .dice_requirement = { .any = dice }, .energy = energy,
                .energy_tag = energy_tag.empty() ? givm::optional_tag_id{} : *context.find_tag(energy_tag) },
                context.add_normal_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }) };
        }
        static givm::action_cost_requirement query(const definition_type& data, const givm::skill_initial_cost&)
        {
            ++data.log->initial_cost_queries;
            return data.cost;
        }
        static givm::target_validation query(const definition_type& data, const givm::skill_target_validation& query)
        {
            data.log->target_counts.push_back(query.target_count());
            data.log->validated_targets.push_back(query.targets);
            CHECK(query.table[query.skill.id()].definition_id() == query.skill.definition_id());
            if(query.target_count() == 0) return givm::target_validation::valid_complete_or_continue;
            const auto current = query.targets[query.target_count() - 1].template get_if<givm::entity_category::character>();
            if(current == nullptr || current.get().player_id() == query.skill.player().id())
                return givm::target_validation::invalid;
            return query.target_count() == 1 ? givm::target_validation::valid_incomplete
                : givm::target_validation::valid_complete;
        }
        static givm::normal_effect handle(
            const definition_type& data,
            givm::this_skill_use& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            CHECK(event.skill == self.id());
            CHECK(context.table()[event.skill].is_valid());
            data.log->effects.push_back(event.skill);
            data.log->effect_targets.push_back(event.targets);
            data.log->events.push_back("effect");
            if(data.log->nested) return context.invoke(data.effect);
            return {};
        }
    };

    struct untargeted_skill_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type { skill_log* log; };
        skill_log* log;
        std::string_view name() const noexcept { return "UntargetedSkill"; }
        definition_type compile(givm::definition_compile_context&) const { return { log }; }
        static givm::normal_effect handle(
            const definition_type& data,
            givm::this_skill_use& event, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            const auto self = context.entity();
            CHECK(event.skill == self.id());
            data.log->effects.push_back(event.skill);
            data.log->effect_targets.push_back(event.targets);
            return {};
        }
    };

    struct passive_skill_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type { skill_log* log; };
        skill_log* log;
        std::string_view name() const noexcept { return "PassiveSkill"; }
        definition_type compile(givm::definition_compile_context&) const { return { log }; }
        static givm::normal_effect handle(
            const definition_type& data, givm::before_action&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            ++data.log->passive_responses;
            return {};
        }
    };

    struct skill_character_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type
        {
            skill_log* log;
            givm::optional_definition_id<givm::definition_category::skill> active;
            givm::optional_definition_id<givm::definition_category::skill> passive;
            givm::optional_definition_id<givm::definition_category::skill> untargeted;
            givm::preview_effect payment;
            givm::immediate_effect before;
            givm::normal_effect after;
            givm::normal_effect dice_removed;
            givm::normal_effect energy_changed;
            givm::normal_effect selection;
            givm::optional_tag_id energy_tag;
        };
        skill_log* log;
        std::string_view energy_tag;
        std::string_view name() const noexcept { return "SkillCharacter"; }
        auto tags() const { return std::span{ &energy_tag, energy_tag.empty() ? 0uz : 1uz }; }
        auto skill_dependencies() const
        {
            return std::array{ std::string_view{ "ActiveSkill" }, std::string_view{ "PassiveSkill" },
                std::string_view{ "UntargetedSkill" } };
        }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return {
                log,
                context.resolve_id<givm::definition_category::skill>("ActiveSkill"),
                context.resolve_id<givm::definition_category::skill>("PassiveSkill"),
                context.resolve_id<givm::definition_category::skill>("UntargetedSkill"),
                context.add_preview_effect(
                    std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }),
                context.add_immediate_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }),
                context.add_normal_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }),
                context.add_normal_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }),
                context.add_normal_effect(std::tuple{ givm::draw_cards{ .position = 0, .count = 1 } }),
                context.add_normal_effect(std::tuple{ givm::replace_cards{ .player = givm::player_id{ 0 } } }),
                energy_tag.empty() ? givm::optional_tag_id{} : *context.find_tag(energy_tag)
            };
        }
        static givm::character_state query(const definition_type& data, const givm::character_initial_state&)
        {
            return { .max_health = 10, .max_energy = 3, .health = 10, .energy = 3, .energy_tag = data.energy_tag };
        }
        static givm::optional_definition_id<givm::definition_category::skill> query(const definition_type& data, const givm::character_initial_skill& query)
        {
            data.log->initial_skill_indices.push_back(query.skill_index);
            switch(query.skill_index)
            {
            case 0: return data.active;
            case 1: return data.passive;
            case 2: return data.untargeted;
            default: return {};
            }
        }
        static givm::preview_effect handle(
            const definition_type& data, givm::cost_of_skill& event,
            givm::handle_context<givm::skill_view, givm::event_category::preview>& context)
        {
            ++data.log->cost_queries;
            event.requirement.dice_requirement.any += data.log->extra_dice;
            event.requirement.energy += data.log->extra_energy;
            if(data.log->nested) return context.invoke(data.payment);
            return {};
        }
        static givm::preview_effect handle(
            const definition_type& data, givm::cost_of_switch& event,
            givm::handle_context<givm::skill_view, givm::event_category::preview>&)
        {
            event.requirement.dice_requirement.any = data.log->extra_dice;
            event.requirement.energy = data.log->extra_energy;
            event.requirement.energy_tag = data.log->switch_energy_tag;
            return {};
        }
        static givm::normal_effect handle(
            const definition_type& data, givm::dice_removed&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            data.log->events.push_back("dice");
            data.log->resources_at_broadcast.push_back(resources(context.table()));
            if(data.log->nested) return context.invoke(data.dice_removed);
            return {};
        }
        static givm::immediate_effect handle(
            const definition_type&, givm::changing_energy&,
            givm::handle_context<givm::skill_view, givm::event_category::immediate>&, std::uint32_t = 0)
        {
            FAIL("skill payment must bypass energy adjustment");
            return {};
        }
        static givm::normal_effect handle(
            const definition_type& data, givm::energy_changed& event,
            givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            CHECK(event.target == givm::character_id{ givm::player_id{ 0 }, 0 });
            CHECK(event.previous == 3);
            CHECK(event.current == context.table()[event.target].state().energy);
            data.log->events.push_back("energy");
            data.log->resources_at_broadcast.push_back(resources(context.table()));
            if(data.log->nested) return context.invoke(data.energy_changed);
            return {};
        }
        static givm::immediate_effect handle(
            const definition_type& data, givm::skill_will_be_used& event,
            givm::handle_context<givm::skill_view, givm::event_category::immediate>& context, std::uint32_t = 0)
        {
            data.log->events.push_back("will");
            event.effect_cancelled = data.log->cancelled;
            if(data.log->fast) event.speed = givm::action_speed::fast;
            if(data.log->nested) return context.invoke(data.before);
            return {};
        }
        static givm::normal_effect handle(
            const definition_type& data, givm::skill_used& event,
            givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            CHECK(event.effect_cancelled == data.log->cancelled);
            CHECK(event.speed == (data.log->fast ? givm::action_speed::fast : givm::action_speed::combat));
            data.log->used_targets.push_back(event.targets);
            data.log->events.push_back("used");
            if(data.log->nested) return context.invoke(data.after);
            return {};
        }
        static givm::normal_effect handle(
            const definition_type& data, givm::card_drawn&,
            givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            if(not data.log->record) return {};
            data.log->events.push_back("draw");
            data.log->resources_at_draw.push_back(resources(context.table()));
            if(data.log->nested) return context.invoke(data.selection);
            return {};
        }
    };

    struct energy_card_source
    {
        static constexpr auto category = givm::definition_category::card;
        struct definition_type { skill_log* log; std::uint8_t dice; std::uint32_t energy; givm::optional_tag_id energy_tag; };
        skill_log* log;
        std::uint8_t dice;
        std::uint32_t energy;
        std::string_view energy_tag;
        std::string_view name() const noexcept { return "EnergyCard"; }
        auto tags() const { return std::span{ &energy_tag, energy_tag.empty() ? 0uz : 1uz }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { log, dice, energy, energy_tag.empty() ? givm::optional_tag_id{} : *context.find_tag(energy_tag) };
        }
        static givm::card_state query(const definition_type& data, const givm::card_initial_state&)
        {
            return { .cost = { .dice_requirement = { .any = data.dice }, .speed = givm::action_speed::fast,
                .energy = data.energy, .energy_tag = data.energy_tag } };
        }
        static givm::normal_effect handle(
            const definition_type& data, givm::this_card_play&, givm::handle_context<givm::hand_card_view>&, std::uint32_t = 0)
        {
            ++data.log->card_effects;
            return {};
        }
    };

    struct enter_skill_character_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { givm::normal_effect entry; };
        std::string_view name() const noexcept { return "EnterSkillCharacter"; }
        auto character_dependencies() const { return std::array{ std::string_view{ "SkillCharacter" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.add_normal_effect(std::tuple{
                givm::enter_character{ .player = givm::player_id{ 1 },
                    .definition = context.resolve_id<givm::definition_category::character>("SkillCharacter") }
            }) };
        }
        static givm::normal_effect handle(
            const definition_type& data, givm::round_started&, givm::handle_context<givm::skill_view>& context, std::uint32_t = 0)
        {
            return context.invoke(data.entry);
        }
    };

    struct counting_random
    {
        std::uint32_t calls = 0;
        std::uint32_t operator()() noexcept { ++calls; return std::to_underlying(givm::elemental_dice::omni); }
    };

    givm::dice_counts pay(std::uint8_t count, givm::elemental_dice kind = givm::elemental_dice::omni)
    {
        givm::dice_counts result;
        result[kind] = count;
        return result;
    }

    auto setup(std::span<const std::size_t> positions = {})
    {
        std::vector<givm::any_command> commands;
        if(not positions.empty()) commands.emplace_back(givm::draw_cards{ .position = 0, .count = positions.size() });
        commands.emplace_back(givm::start_dice_roll_phase{ .count = 4, .reroll_count = { 0, 0 } });
        commands.emplace_back(givm::begin_action{});
        return commands;
    }

    givm::execution_state advance(givm_test::executor_driver& target, const givm::definition_library& library,
                                 givm::table& table, counting_random& random)
    {
        auto state = target.advance(library, table, random);
        while(state == givm::execution_state::active_character_changed || state == givm::execution_state::action_started)
            state = target.advance(library, table, random);
        return state;
    }
}

TEST_CASE("deck loading initializes indexed skills once and only active skills become action candidates", "[use_skill][deck][query][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    skill_log log;
    const active_skill_source active{ &log, 1, 2, "Resolve" };
    const passive_skill_source passive{ &log };
    const untargeted_skill_source untargeted{ &log };
    const auto owner = givm::test::with_passive_skill(skill_character_source{ &log, "Resolve" });
    const givm::test::initialized_character_source plain;
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        setup(),
        std::tuple{}, active, passive, untargeted, owner, plain);
    CHECK(log.initial_skill_indices.empty());
    CHECK(log.initial_cost_queries == 1);
    const auto owner_id = ids.get_id<givm::definition_category::character>(owner.name());
    const auto plain_id = ids.get_id<givm::definition_category::character>(plain.name());
    const auto energy_tag = ids.get_tag_id("Resolve");
    CHECK(library[owner_id].query(givm::character_initial_state{}).energy_tag == energy_tag);
    CHECK(library[ids.get_id<givm::definition_category::skill>(active.name())].query(givm::skill_initial_cost{}).energy_tag == energy_tag);
    CHECK_FALSE(library[plain_id].query(givm::character_initial_skill{ 0 }));
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, { .characters = { owner_id, plain_id } }, { .characters = { plain_id } });
    CHECK(log.initial_skill_indices == std::vector<std::size_t>{ 0, 1, 2, 3 });
    CHECK(table[givm::character_id{ givm::player_id{ 0 }, 1 }].skills().empty());
    CHECK(table[givm::character_id{ givm::player_id{ 1 }, 0 }].skills().empty());
    const auto character = table[givm::character_id{ givm::player_id{ 0 }, 0 }];
    CHECK(character.state().health == 10);
    CHECK(character.state().energy == 3);
    CHECK(character.state().energy_tag == energy_tag);
    CHECK_FALSE(table[givm::character_id{ givm::player_id{ 1 }, 0 }].state().energy_tag.has_value());
    std::vector<givm::skill_id> skills;
    for(const auto skill : character.skills())
    {
        skills.push_back(skill.id());
        CHECK(skill.character().id() == character.id());
        CHECK(skill.state().count == 0);
    }
    REQUIRE(skills.size() == 4);
    CHECK(table[skills[0]].definition_id() == ids.get_id<givm::definition_category::skill>(owner.passive.name()));
    CHECK(table[skills[1]].definition_id() == ids.get_id<givm::definition_category::skill>(active.name()));
    CHECK(table[skills[2]].definition_id() == ids.get_id<givm::definition_category::skill>(passive.name()));
    CHECK(table[skills[3]].definition_id() == ids.get_id<givm::definition_category::skill>(untargeted.name()));
    CHECK(log.passive_responses == 0);
    givm_test::executor_driver target;
    target.start(library, table);
    counting_random random;
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    CHECK(log.initial_skill_indices == std::vector<std::size_t>{ 0, 1, 2, 3 });
    CHECK(log.passive_responses == 1);
    const auto action = target.view_in<givm::execution_state::action_selection0>();
    REQUIRE(action.skill_count() == 2);
    CHECK(action.skill_id(0) == skills[1]);
    CHECK(action.skill_id(1) == skills[3]);
    CHECK(action.skill_id(0) == skills[1]);
    CHECK(action.skill_id(1) == skills[3]);
    CHECK(log.cost_queries == 0);
    const auto quote_1 = action.calculate_skill_cost(library, table, 1);
    const auto& cost = action.skill_cost(quote_1);
    CHECK(cost.requirement.dice_requirement.fixed.total() == 0);
    CHECK(cost.requirement.dice_requirement.same == 0);
    CHECK(cost.requirement.dice_requirement.any == 0);
    CHECK(cost.requirement.energy == 0);
    CHECK(cost.requirement.speed == givm::action_speed::combat);
    CHECK(action.skill_targets_validate(library, table, 1) == givm::target_validation::valid_complete);
    const std::array<givm::action_target_id, 1> invalid_targets{ character.id() };
    CHECK(action.skill_targets_validate(library, table, 1, invalid_targets) == givm::target_validation::invalid);
    target.submitted(action.use_skill_with_cached_cost(library, table, random, quote_1, {}));
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    CHECK(log.effects == std::vector{ skills[3] });
    CHECK(log.effect_targets == std::vector{ skill_targets{} });
    CHECK(table[skills[3]].is_valid());
    CHECK(table.state().active_player == givm::player_id{ 1 });
    CHECK(target.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto view) -> decltype(auto) { return view.skill_count(); }) == 0);
    CHECK(log.initial_cost_queries == 1);
    CHECK(log.initial_skill_indices.size() == 4);
}

TEST_CASE("skill targets validate incrementally and submission ignores targets beyond two", "[use_skill][targets][compile-mode]")
{
    std::optional<givm::skill_cost_id> quote_1;
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const bool fast = GENERATE(false, true);
    skill_log log;
    log.fast = fast;
    const active_skill_source active{ &log, 0, 0 };
    const passive_skill_source passive{ &log };
    const untargeted_skill_source untargeted{ &log };
    const auto owner = givm::test::with_passive_skill(skill_character_source{ &log });
    const givm::test::initialized_character_source plain;
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        mode, setup(), std::tuple{}, active, passive, untargeted, owner, plain);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library,
        { .characters = { ids.get_id<givm::definition_category::character>(owner.name()) } },
        { .characters = { ids.get_id<givm::definition_category::character>(plain.name()) } });
    givm_test::executor_driver target;
    target.start(library, table);
    counting_random random;
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    const auto action = target.view_in<givm::execution_state::action_selection0>();
    const auto skill = action.skill_id(0);
    const givm::action_target_id opponent = givm::character_id{ givm::player_id{ 1 }, 0 };
    const givm::action_target_id own = givm::character_id{ givm::player_id{ 0 }, 0 };
    const std::array<givm::action_target_id, 3> targets{ opponent, opponent, own };
    const auto calls = random.calls;
    CHECK(action.skill_targets_validate(library, table, 0, targets) == givm::target_validation::valid_complete);
    CHECK(action.skill_targets_validate(library, table, 0) == givm::target_validation::valid_complete_or_continue);
    CHECK(action.skill_targets_validate(library, table, 0, std::span{ targets }.first(1))
        == givm::target_validation::valid_incomplete);
    const std::array invalid{ own };
    CHECK(action.skill_targets_validate(library, table, 0, invalid) == givm::target_validation::invalid);
    CHECK(log.target_counts == std::vector<std::size_t>{ 2, 0, 1, 1 });
    CHECK(log.validated_targets == std::vector<skill_targets>{ { opponent, opponent }, {}, { opponent, {} }, { own, {} } });
    CHECK(random.calls == calls);
    CHECK(log.cost_queries == 0);
    target.submitted(action.use_skill(library, table, random, 0, {}, targets));
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    CHECK(log.effects == std::vector{ skill });
    CHECK(log.effect_targets == std::vector{ skill_targets{ opponent, opponent } });
    CHECK(log.used_targets == log.effect_targets);
#ifndef NDEBUG
    CHECK(log.target_counts == std::vector<std::size_t>{ 2, 0, 1, 1, 1, 2 });
#else
    CHECK(log.target_counts.size() == 4);
#endif
    CHECK(log.cost_queries == 1);
    CHECK(log.initial_cost_queries == 1);
    CHECK(table.state().active_player == (fast ? givm::player_id{ 0 } : givm::player_id{ 1 }));
    target.with_view<givm::execution_state::action_selection0, givm::execution_state::action_selection1>([&](auto next_action)
    {
        CHECK(next_action.skill_count() == (fast ? 2 : 0));
        if(fast)
        {
            CHECK(next_action.skill_id(0) == skill);
            quote_1 = next_action.calculate_skill_cost(library, table, 0);
            CHECK(log.cost_queries == 2);
            CHECK(log.initial_cost_queries == 1);
        }
    });
}

TEST_CASE("skill payment validates dice before energy and pays energy without a separate selection", "[use_skill][payment][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const std::uint8_t dice = GENERATE(std::uint8_t{ 0 }, std::uint8_t{ 1 });
    skill_log log;
    const active_skill_source active{ &log, dice, 2, "Resolve" };
    const passive_skill_source passive{ &log };
    const untargeted_skill_source untargeted{ &log };
    const auto owner = givm::test::with_passive_skill(skill_character_source{ &log, "Resolve" });
    const givm::test::initialized_character_source plain;
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        mode, setup(), std::tuple{}, active, passive, untargeted, owner, plain);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library,
        { .characters = { ids.get_id<givm::definition_category::character>(owner.name()) } },
        { .characters = { ids.get_id<givm::definition_category::character>(plain.name()) } });
    givm_test::executor_driver target;
    target.start(library, table);
    counting_random random;
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    const auto action = target.view_in<givm::execution_state::action_selection0>();
    const auto calls = random.calls;
    auto unaffordable = target;
    const auto unaffordable_action = unaffordable.view_in<givm::execution_state::action_selection0>();
    log.extra_energy = 2;
    const auto quote_1 = unaffordable_action.calculate_skill_cost(library, table, 0);
    CHECK(unaffordable_action.skill_cost(quote_1).requirement.energy == 4);
    CHECK(unaffordable_action.skill_cost(quote_1).requirement.energy_tag == ids.get_tag_id("Resolve"));
    CHECK(unaffordable_action.skill_payment_validate(table, quote_1, pay(dice + 1)) == givm::skill_payment_validation::requirement_mismatch);
    if(dice != 0)
        CHECK(unaffordable_action.skill_payment_validate(table, quote_1, pay(dice, givm::elemental_dice::dendro))
            == givm::skill_payment_validation::insufficient_dice);
    CHECK(unaffordable_action.skill_payment_validate(table, quote_1, pay(dice)) == givm::skill_payment_validation::insufficient_energy);
    log.extra_energy = 0;
    const auto quote_2 = action.calculate_skill_cost(library, table, 0);
    CHECK(action.skill_cost(quote_2).requirement.energy == 2);
    CHECK(action.skill_cost(quote_2).requirement.energy == 2);
    CHECK(action.skill_payment_validate(table, quote_2, pay(dice)) == givm::skill_payment_validation::valid);
    CHECK(random.calls == calls);
    CHECK(resources(table) == std::array<std::uint32_t, 2>{ 4, 3 });
    target.submitted(action.use_skill_with_cached_cost(library, table, random, quote_2, pay(dice)));
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    CHECK(resources(table) == std::array<std::uint32_t, 2>{ 4u - dice, 1 });
    CHECK(table[givm::character_id{ givm::player_id{ 0 }, 0 }].state().energy_tag == ids.get_tag_id("Resolve"));
    CHECK(log.events == (dice == 0 ? std::vector<std::string>{ "will", "effect", "energy", "used" }
        : std::vector<std::string>{ "will", "effect", "dice", "energy", "used" }));
    REQUIRE(log.resources_at_broadcast.size() == (dice == 0 ? 1 : 2));
    for(const auto snapshot : log.resources_at_broadcast)
        CHECK(snapshot == std::array<std::uint32_t, 2>{ 4u - dice, 1 });
    CHECK(log.cost_queries == 2);
#ifndef NDEBUG
    CHECK(log.target_counts == std::vector<std::size_t>{ 0, 0 });
#else
    CHECK(log.target_counts.empty());
#endif
}

TEST_CASE("skill onpay and effect broadcasts resume after nested input and preserve cancellation", "[use_skill][onpay][broadcast][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const bool cancelled = GENERATE(false, true);
    skill_log log{ .nested = true, .cancelled = cancelled };
    const active_skill_source active{ &log };
    const passive_skill_source passive{ &log };
    const untargeted_skill_source untargeted{ &log };
    const auto owner = givm::test::with_passive_skill(skill_character_source{ &log });
    const givm::test::initialized_character_source plain;
    const givm::test::named_definition_source<givm::definition_category::card> filler{ "SkillDrawFiller" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        mode, setup(), std::tuple{}, active, passive, untargeted, owner, plain, filler);
    const auto card = ids.get_id<givm::definition_category::card>(filler.name());
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, {
        .cards = { card, card, card, card, card, card }, .characters = { ids.get_id<givm::definition_category::character>(owner.name()) }
    }, { .characters = { ids.get_id<givm::definition_category::character>(plain.name()) } });
    givm_test::executor_driver target;
    target.start(library, table);
    counting_random random;
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    log.record = true;
    const auto action = target.view_in<givm::execution_state::action_selection0>();
    const auto skill = action.skill_id(0);
    target.submitted(action.use_skill(library, table, random, 0, pay(1)));
    REQUIRE(givm_test::is_card_selection(advance(target, library, table, random)));
    CHECK(log.events == std::vector<std::string>{ "draw" });
    CHECK(resources(table) == std::array<std::uint32_t, 2>{ 4, 3 });
    const auto saved_log = log;
    auto copied_target = target;
    auto copied_table = table;
    const auto finish = [&](givm_test::executor_driver& execution, givm::table& current_table)
    {
        log = saved_log;
        const auto draws = cancelled ? 5u : 6u;
        for(std::uint32_t index = 0; index < draws; ++index)
        {
            execution.submitted(execution.with_view<givm::execution_state::card_selection0, givm::execution_state::card_selection1>([&](auto view) -> decltype(auto) { return view.select(library, current_table, random, {}); }));
            REQUIRE(advance(execution, library, current_table, random)
                == (index + 1 == draws ? givm::execution_state::action_selection1 : givm::execution_state::card_selection0));
        }
        CHECK(log.events == (cancelled
            ? std::vector<std::string>{ "draw", "will", "dice", "draw", "energy", "draw", "used", "draw", "draw" }
            : std::vector<std::string>{ "draw", "will", "effect", "draw", "dice", "draw", "energy", "draw", "used", "draw", "draw" }));
        CHECK(log.resources_at_draw == (cancelled
            ? std::vector<std::array<std::uint32_t, 2>>{ { 4, 3 }, { 3, 1 }, { 3, 1 }, { 3, 1 }, { 3, 1 } }
            : std::vector<std::array<std::uint32_t, 2>>{ { 4, 3 }, { 3, 1 }, { 3, 1 }, { 3, 1 }, { 3, 1 }, { 3, 1 } }));
        CHECK(log.effects == (cancelled ? std::vector<givm::skill_id>{} : std::vector{ skill }));
        CHECK(log.used_targets == std::vector{ skill_targets{} });
        CHECK(log.cost_queries == 1);
        CHECK(current_table[skill].is_valid());
        CHECK(resources(current_table) == std::array<std::uint32_t, 2>{ 3, 1 });
        CHECK(current_table[givm::player_id{ 0 }].hand_card_count() == draws);
        CHECK(current_table[givm::player_id{ 0 }].deck_card_count() == 6 - draws);
        CHECK(current_table.state().active_player == givm::player_id{ 1 });
    };
    finish(target, table);
    finish(copied_target, copied_table);
}

TEST_CASE("cards and switches share energy requirements and charge the outgoing active character", "[action][payment][energy][compile-mode]")
{
    std::optional<givm::switch_cost_id> quote_1;
    std::optional<givm::switch_cost_id> quote_2;
    std::optional<givm::card_cost_id> quote_3;
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const bool switching = GENERATE(false, true);
    const std::uint8_t dice = GENERATE(std::uint8_t{ 0 }, std::uint8_t{ 1 });
    skill_log log{ .extra_energy = 2, .extra_dice = dice };
    const active_skill_source active{ &log };
    const passive_skill_source passive{ &log };
    const untargeted_skill_source untargeted{ &log };
    const auto owner = givm::test::with_passive_skill(skill_character_source{ &log, "Resolve" });
    const givm::test::initialized_character_source plain;
    const energy_card_source card{ &log, dice, 2, "Resolve" };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        mode, setup(draw_positions_1), std::tuple{}, active, passive, untargeted, owner, plain, card);
    log.switch_energy_tag = ids.get_tag_id("Resolve");
    CHECK(library[ids.get_id<givm::definition_category::card>(card.name())].query(givm::card_initial_state{}).cost.energy_tag
        == log.switch_energy_tag);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, {
        .cards = { ids.get_id<givm::definition_category::card>(card.name()) },
        .characters = { ids.get_id<givm::definition_category::character>(owner.name()), ids.get_id<givm::definition_category::character>(plain.name()) }
    }, { .characters = { ids.get_id<givm::definition_category::character>(plain.name()) } });
    givm_test::executor_driver target;
    target.start(library, table);
    counting_random random;
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    const auto action = target.view_in<givm::execution_state::action_selection0>();
    if(switching)
    {
        auto unaffordable = target;
        const auto unaffordable_action = unaffordable.view_in<givm::execution_state::action_selection0>();
        log.extra_energy = 4;
        quote_1 = unaffordable_action.calculate_switch_cost(library, table, 0);
        CHECK(unaffordable_action.switch_cost(*quote_1).requirement.energy == 4);
        CHECK(unaffordable_action.switch_payment_validate(table, *quote_1, pay(dice)) == givm::switch_payment_validation::insufficient_energy);
        log.extra_energy = 2;
        quote_2 = action.calculate_switch_cost(library, table, 0);
        CHECK(action.switch_cost(*quote_2).requirement.energy == 2);
        CHECK(action.switch_cost(*quote_2).requirement.energy_tag == log.switch_energy_tag);
        CHECK(action.switch_payment_validate(table, *quote_2, pay(dice)) == givm::switch_payment_validation::valid);
        target.submitted(action.switch_active_character_with_cached_cost(library, table, random, *quote_2, pay(dice)));
    }
    else
    {
        quote_3 = action.calculate_card_cost(library, table, 0);
        CHECK(action.card_cost(*quote_3).requirement.energy == 2);
        CHECK(action.card_cost(*quote_3).requirement.energy_tag == log.switch_energy_tag);
        CHECK(action.card_payment_validate(table, *quote_3, pay(dice)) == givm::card_payment_validation::valid);
        target.submitted(action.play_card_with_cached_cost(library, table, random, *quote_3, pay(dice)));
    }
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    CHECK(table[givm::character_id{ givm::player_id{ 0 }, 0 }].state().energy == 1);
    CHECK(table[givm::character_id{ givm::player_id{ 0 }, 0 }].state().energy_tag == log.switch_energy_tag);
    CHECK(table[givm::character_id{ givm::player_id{ 0 }, 1 }].state().energy == 0);
    CHECK(table[givm::player_id{ 0 }].state().dice.total() == 4u - dice);
    CHECK(log.events == (dice == 0 ? std::vector<std::string>{ "energy" } : std::vector<std::string>{ "dice", "energy" }));
    for(const auto snapshot : log.resources_at_broadcast)
        CHECK(snapshot == std::array<std::uint32_t, 2>{ 4u - dice, switching ? 0u : 1u });
    CHECK(log.card_effects == (switching ? 0 : 1));
    CHECK(table[givm::player_id{ 0 }].state().active_character
        == givm::character_id{ givm::player_id{ 0 }, static_cast<std::uint32_t>(switching ? 1uz : 0uz) });
}

TEST_CASE("action payments distinguish energy tags without consuming resources", "[action][payment][energy][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    std::string_view character_tag = "Resolve";
    std::string_view cost_tag = "Insight";
    std::uint32_t energy = 4;
    auto skill_result = givm::skill_payment_validation::energy_tag_mismatch;
    auto card_result = givm::card_payment_validation::energy_tag_mismatch;
    auto switch_result = givm::switch_payment_validation::energy_tag_mismatch;
    SECTION("ordinary energy cannot pay an alternative energy cost") { character_tag = {}; }
    SECTION("alternative energy cannot pay an ordinary energy cost") { cost_tag = {}; }
    SECTION("different alternative energy tags do not match") {}
    SECTION("matching tags still require enough energy")
    {
        cost_tag = character_tag;
        skill_result = givm::skill_payment_validation::insufficient_energy;
        card_result = givm::card_payment_validation::insufficient_energy;
        switch_result = givm::switch_payment_validation::insufficient_energy;
    }
    SECTION("zero energy cost ignores different tags")
    {
        energy = 0;
        skill_result = givm::skill_payment_validation::valid;
        card_result = givm::card_payment_validation::valid;
        switch_result = givm::switch_payment_validation::valid;
    }
    skill_log log{ .extra_energy = energy, .extra_dice = 1 };
    const active_skill_source active{ &log, 1, energy, cost_tag };
    const passive_skill_source passive{ &log };
    const untargeted_skill_source untargeted{ &log };
    const auto owner = givm::test::with_passive_skill(skill_character_source{ &log, character_tag });
    const givm::test::initialized_character_source plain;
    const energy_card_source card{ &log, 1, energy, cost_tag };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        mode, setup(draw_positions_1), std::tuple{}, active, passive, untargeted, owner, plain, card);
    log.switch_energy_tag = cost_tag.empty() ? givm::optional_tag_id{} : ids.get_tag_id(cost_tag);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library, {
        .cards = { ids.get_id<givm::definition_category::card>(card.name()) },
        .characters = { ids.get_id<givm::definition_category::character>(owner.name()), ids.get_id<givm::definition_category::character>(plain.name()) }
    }, { .characters = { ids.get_id<givm::definition_category::character>(plain.name()) } });
    givm_test::executor_driver target;
    target.start(library, table);
    counting_random random;
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    const auto calls = random.calls;
    const auto action = target.view_in<givm::execution_state::action_selection0>();
    const auto quote_1 = action.calculate_switch_cost(library, table, 0);
    log.extra_energy = 0;
    log.extra_dice = 0;
    const auto quote_2 = action.calculate_skill_cost(library, table, 0);
    const auto quote_3 = action.calculate_card_cost(library, table, 0);
    CHECK(action.skill_payment_validate(table, quote_2, {}) == givm::skill_payment_validation::requirement_mismatch);
    CHECK(action.card_payment_validate(table, quote_3, {}) == givm::card_payment_validation::requirement_mismatch);
    CHECK(action.switch_payment_validate(table, quote_1, {}) == givm::switch_payment_validation::requirement_mismatch);
    const auto unavailable = pay(1, givm::elemental_dice::dendro);
    CHECK(action.skill_payment_validate(table, quote_2, unavailable) == givm::skill_payment_validation::insufficient_dice);
    CHECK(action.card_payment_validate(table, quote_3, unavailable) == givm::card_payment_validation::insufficient_dice);
    CHECK(action.switch_payment_validate(table, quote_1, unavailable) == givm::switch_payment_validation::insufficient_dice);
    CHECK(action.skill_payment_validate(table, quote_2, pay(1)) == skill_result);
    CHECK(action.card_payment_validate(table, quote_3, pay(1)) == card_result);
    CHECK(action.switch_payment_validate(table, quote_1, pay(1)) == switch_result);
    CHECK(random.calls == calls);
    CHECK(resources(table) == std::array<std::uint32_t, 2>{ 4, 3 });
    CHECK(table[givm::character_id{ givm::player_id{ 0 }, 0 }].state().energy_tag
        == (character_tag.empty() ? givm::optional_tag_id{} : ids.get_tag_id(character_tag)));
    CHECK(table[givm::player_id{ 0 }].hand_card_count() == 1);
    CHECK(log.card_effects == 0);
    CHECK(log.effects.empty());
    CHECK(log.events.empty());
}

TEST_CASE("entering a character loads its indexed initial skills without deck initialization", "[use_skill][enter_character][query]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    skill_log log;
    const active_skill_source active{ &log };
    const passive_skill_source passive{ &log };
    const untargeted_skill_source untargeted{ &log };
    const auto owner = givm::test::with_passive_skill(skill_character_source{ &log });
    const auto enter = givm::test::with_passive_skill(enter_skill_character_source{});
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode,
        std::tuple{ givm::start_round{}, givm::settle{}, givm::end_game{ givm::game_result::both_loss } },
        std::tuple{}, active, passive, untargeted, owner, enter);
    givm::table table{ { .self_player = givm::player_id{ 0 } } };
    load_deck(table, library, { .characters = { ids.get_id<givm::definition_category::character>(enter.name()) } }, {});
    givm_test::executor_driver target;
    target.start(library, table);
    counting_random random;
    REQUIRE(target.advance(library, table, random) == givm::execution_state::finished);
    const auto character = *table[givm::player_id{ 1 }].characters().begin();
    CHECK(character.definition_id() == ids.get_id<givm::definition_category::character>(owner.name()));
    CHECK(character.state().health == 10);
    CHECK(character.state().energy == 3);
    std::vector<givm::definition_id<givm::definition_category::skill>> skills;
    for(const auto skill : character.skills())
    {
        skills.push_back(skill.definition_id());
        CHECK(skill.character().id() == character.id());
        CHECK(skill.state().count == 0);
    }
    CHECK(skills == std::vector{ ids.get_id<givm::definition_category::skill>(owner.passive.name()), ids.get_id<givm::definition_category::skill>(active.name()),
        ids.get_id<givm::definition_category::skill>(passive.name()), ids.get_id<givm::definition_category::skill>(untargeted.name()) });
    CHECK(log.initial_skill_indices == std::vector<std::size_t>{ 0, 1, 2, 3 });
    CHECK(random.calls == 0);
}

TEST_CASE("card energy validation follows dice requirement and ownership checks", "[play_card][payment][energy]")
{
    skill_log log;
    const givm::test::initialized_character_source character;
    const energy_card_source card{ &log, 1, 1 };
    const auto [library, ids] = givm::test::compile_definitions_with_program(
        givm::compile_mode::normal, setup(draw_positions_1), std::tuple{}, character, card);
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    const auto character_id = ids.get_id<givm::definition_category::character>(character.name());
    load_deck(table, library, {
        .cards = { ids.get_id<givm::definition_category::card>(card.name()) }, .characters = { character_id }
    }, { .characters = { character_id } });
    givm_test::executor_driver target;
    target.start(library, table);
    counting_random random;
    REQUIRE(givm_test::is_action_selection(advance(target, library, table, random)));
    const auto action = target.view_in<givm::execution_state::action_selection0>();
    const auto quote_1 = action.calculate_card_cost(library, table, 0);
    CHECK(action.card_cost(quote_1).requirement.energy == 1);
    CHECK(action.card_payment_validate(table, quote_1, {}) == givm::card_payment_validation::requirement_mismatch);
    CHECK(action.card_payment_validate(table, quote_1, pay(1, givm::elemental_dice::dendro))
        == givm::card_payment_validation::insufficient_dice);
    CHECK(action.card_payment_validate(table, quote_1, pay(1)) == givm::card_payment_validation::insufficient_energy);
    CHECK(log.card_effects == 0);
    CHECK(table[givm::player_id{ 0 }].hand_card_count() == 1);
    CHECK(table[givm::player_id{ 0 }].state().dice.total() == 4);
}
}
