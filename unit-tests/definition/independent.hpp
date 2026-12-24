#include "../test_source_library.hpp"

#include <givm/definition.hpp>
#include <givm/executor.hpp>

#include <algorithm>
#include <concepts>
#include <initializer_list>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <tuple>
#include <vector>

#include <catch2/catch_test_macros.hpp>

namespace givm_test::definition::independent
{
namespace
{
    template<givm::definition_category TCategory>
    struct named_source
    {
        static constexpr auto category = TCategory;

        struct definition_type{};

        std::string_view source_name;

        std::string_view name() const noexcept
        {
            return source_name;
        }

        definition_type compile(givm::definition_compile_context&) const
        {
            return {};
        }
    };

    template<givm::definition_category TCategory>
    void check_sources(
        const givm::definition_source_library& sources,
        std::initializer_list<std::string_view> expected_names
    )
    {
        const auto views = sources.source_views<TCategory>();
        STATIC_REQUIRE(std::ranges::input_range<decltype(views)>);
        STATIC_REQUIRE(std::same_as<
            std::ranges::range_value_t<decltype(views)>,
            givm::definition_source_view<TCategory>
        >);

        std::vector<std::string_view> names;
        for(const auto view : views)
        {
            names.push_back(view.name());
            CHECK(sources.has<TCategory>(view.name()));
        }
        std::ranges::sort(names);
        CHECK(bool(names == std::vector<std::string_view>{ expected_names }));
    }
}

TEST_CASE("effect entries default to the null entry", "[definition][effect]")
{
    using entry_type = givm::normal_effect;
    const entry_type entry{};

    CHECK(entry.is_null());
}

TEST_CASE("query parameters expose their result types and defaults", "[definition][query]")
{
    STATIC_REQUIRE(std::same_as<givm::character_initial_state::result_t, givm::character_state>);
    STATIC_REQUIRE(std::same_as<givm::card_initial_state::result_t, givm::card_state>);
    STATIC_REQUIRE(std::same_as<givm::card_state_modification::result_t, void>);
    STATIC_REQUIRE(std::same_as<decltype(givm::card_state_modification::status), const givm::status_state&>);
    STATIC_REQUIRE(std::same_as<givm::card_target_validation::result_t, givm::target_validation>);
    CHECK(query_default(givm::character_initial_state{}).health == 0);
    CHECK(query_default(givm::card_initial_state{}).cost.speed == givm::action_speed::fast);
}

TEST_CASE("definition sources can be registered and enumerated by category", "[definition][source_library]")
{
    STATIC_REQUIRE(std::is_default_constructible_v<givm::definition_source_library>);
    const named_source<givm::definition_category::card> card{ "Card" };
    const named_source<givm::definition_category::card> another_card{ "Another card" };
    const named_source<givm::definition_category::card_status> status{ "Status" };
    const named_source<givm::definition_category::support> support{ "Support" };
    const named_source<givm::definition_category::summon> summon{ "Summon" };
    const named_source<givm::definition_category::combat_status> combat_status{ "Combat status" };
    const named_source<givm::definition_category::character> character{ "Character" };
    const named_source<givm::definition_category::skill> skill{ "Skill" };
    const named_source<givm::definition_category::attachment> attachment{ "Attachment" };

    givm::definition_source_library sources;
    check_sources<givm::definition_category::card>(sources, {});
    REQUIRE(sources.add(card, status, support, summon, combat_status, character, skill, attachment));
    REQUIRE(sources.add(another_card));

    check_sources<givm::definition_category::card>(sources, { "Another card", "Card" });
    check_sources<givm::definition_category::card_status>(sources, { "Status" });
    check_sources<givm::definition_category::support>(sources, { "Support" });
    check_sources<givm::definition_category::summon>(sources, { "Summon" });
    check_sources<givm::definition_category::combat_status>(sources, { "Combat status" });
    check_sources<givm::definition_category::character>(sources, { "Character" });
    check_sources<givm::definition_category::skill>(sources, { "Skill" });
    check_sources<givm::definition_category::attachment>(sources, { "Attachment" });
}

TEST_CASE("reaction selection reads a prepopulated collection", "[definition][source_library]")
{
    const named_source<givm::definition_category::reaction> reaction{ "Custom reaction" };
    givm::definition_source_library sources;
    REQUIRE(sources.add(reaction));
    givm::reaction_definition_names names{ reaction.name() };
    const auto [library, ids] = givm_test::require_success(compile(sources, names, givm::definition_selection{},
        std::tuple{}, std::tuple{}, { .mode = givm::compile_mode::normal }));
    CHECK(ids.has<givm::definition_category::reaction>(reaction.name()));
    check_sources<givm::definition_category::reaction>(sources, { reaction.name() });
}
}
