#include <cstddef>
#include <array>
#include <cstdint>
#include <string_view>
#include <tuple>
#include <variant>

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <givm/givm.hpp>

#include "../table/test_definition_library.hpp"
#include "test_character_source.hpp"

namespace givm_test::executor::target_validation
{
constexpr std::array<std::size_t, 1> draw_positions_1{ 0 };

namespace
{
    struct tagged_target_card_source
    {
        static constexpr auto category = givm::definition_category::card;
        struct definition_type { givm::optional_tag_id target_tag; };

        std::string_view name() const noexcept { return "TaggedTargetCard"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.find_tag("allowed_target") };
        }
        static givm::target_validation query(const definition_type& data, const givm::card_target_validation& query)
        {
            if(query.target_count() == 0) return givm::target_validation::valid_incomplete;
            if(query.target_count() != 1) return givm::target_validation::invalid;
            const auto target = query.targets[0].template get_if<givm::entity_category::character>();
            return target != nullptr && data.target_tag && query.library[query.table[*target].definition_id()].has_tag(data.target_tag.get())
                ? givm::target_validation::valid_complete : givm::target_validation::invalid;
        }
        static givm::normal_effect handle(
            const definition_type&, givm::this_card_play&, givm::handle_context<givm::hand_card_view>&, std::uint32_t = 0)
        {
            return {};
        }
    };

    struct tagged_target_skill_source
    {
        static constexpr auto category = givm::definition_category::skill;
        struct definition_type { givm::optional_tag_id target_tag; };

        std::string_view name() const noexcept { return "TaggedTargetSkill"; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.find_tag("allowed_target") };
        }
        static givm::target_validation query(const definition_type& data, const givm::skill_target_validation& query)
        {
            if(query.target_count() == 0) return givm::target_validation::valid_incomplete;
            if(query.target_count() != 1) return givm::target_validation::invalid;
            const auto target = query.targets[0].template get_if<givm::entity_category::character>();
            return target != nullptr && data.target_tag && query.library[query.table[*target].definition_id()].has_tag(data.target_tag.get())
                ? givm::target_validation::valid_complete : givm::target_validation::invalid;
        }
        static givm::normal_effect handle(
            const definition_type&, givm::this_skill_use&, givm::handle_context<givm::skill_view>&, std::uint32_t = 0)
        {
            return {};
        }
    };

    struct tagged_target_character_source
    {
        static constexpr auto category = givm::definition_category::character;
        struct definition_type { givm::optional_definition_id<givm::definition_category::skill> skill; };

        std::string_view name() const noexcept { return "TaggedTargetCharacter"; }
        auto tags() const { return std::array{ std::string_view{ "allowed_target" } }; }
        auto skill_dependencies() const { return std::array{ std::string_view{ "TaggedTargetSkill" } }; }
        definition_type compile(givm::definition_compile_context& context) const
        {
            return { context.resolve_id<givm::definition_category::skill>("TaggedTargetSkill") };
        }
        static givm::character_state query(const definition_type&, const givm::character_initial_state&)
        {
            return { .max_health = 10, .health = 10 };
        }
        static givm::optional_definition_id<givm::definition_category::skill> query(const definition_type& data, const givm::character_initial_skill& query)
        {
            return query.skill_index == 0 ? data.skill : givm::optional_definition_id<givm::definition_category::skill>{};
        }
    };
}

TEST_CASE("action target queries can inspect target definition tags", "[action][query][targets][compile-mode]")
{
    const auto mode = GENERATE(givm::compile_mode::normal, givm::compile_mode::observed);
    const tagged_target_card_source card;
    const tagged_target_skill_source skill;
    const tagged_target_character_source tagged;
    const givm::test::initialized_character_source untagged;
    const auto [library, ids] = givm::test::compile_definitions_with_program(mode, std::tuple{
        givm::draw_cards{ .position = 0, .count = 1 }, givm::begin_action{}
    }, std::tuple{}, card, skill, tagged, untagged);
    const auto tagged_id = ids.get_id<givm::definition_category::character>(tagged.name());
    const auto untagged_id = ids.get_id<givm::definition_category::character>(untagged.name());
    givm::table table{ { .self_player = givm::player_id{ 0 } }, { .active_character = givm::character_id{ givm::player_id{ 0 }, 0 } },
        { .active_character = givm::character_id{ givm::player_id{ 1 }, 0 } } };
    load_deck(table, library,
        { .cards = { ids.get_id<givm::definition_category::card>(card.name()) }, .characters = { tagged_id, untagged_id } },
        { .characters = { untagged_id } });
    givm_test::executor_driver executor;
    executor.start(library, table);
    auto random = []() -> std::uint32_t { return 0; };
    auto state = executor.advance(library, table, random);
    while(state == givm::execution_state::active_character_changed || state == givm::execution_state::action_started)
        state = executor.advance(library, table, random);
    REQUIRE(givm_test::is_action_selection(state));
    const auto action = executor.view_in<givm::execution_state::action_selection0>();
    REQUIRE(action.card_count() == 1);
    REQUIRE(action.skill_count() == 1);
    CHECK(action.card_targets_validate(library, table, 0) == givm::target_validation::valid_incomplete);
    CHECK(action.skill_targets_validate(library, table, 0) == givm::target_validation::valid_incomplete);

    const std::array<givm::action_target_id, 1> allowed{ givm::character_id{ givm::player_id{ 0 }, 0 } };
    const std::array<givm::action_target_id, 1> rejected{ givm::character_id{ givm::player_id{ 0 }, 1 } };
    CHECK(action.card_targets_validate(library, table, 0, allowed) == givm::target_validation::valid_complete);
    CHECK(action.card_targets_validate(library, table, 0, rejected) == givm::target_validation::invalid);
    CHECK(action.skill_targets_validate(library, table, 0, allowed) == givm::target_validation::valid_complete);
    CHECK(action.skill_targets_validate(library, table, 0, rejected) == givm::target_validation::invalid);
}
}
