#include <cstddef>
#include <limits>
#include <stdexcept>
#include <type_traits>

#include <catch2/catch_test_macros.hpp>
#include <givm/utils/optional_index.hpp>

namespace givm_test
{
    static_assert(sizeof(givm::optional_index) == sizeof(std::size_t));
    static_assert(std::is_trivially_copyable_v<givm::optional_index>);
    static_assert(!givm::optional_index{});
    static_assert(givm::optional_index{ 0 }.has_value());
    static_assert(*givm::optional_index{ 0 } == 0);

    TEST_CASE("optional indices distinguish zero from an absent position", "[utils][optional_index]")
    {
        using givm::optional_index;
        optional_index index;
        CHECK(index.value() == std::numeric_limits<std::size_t>::max());
        index = 0;
        REQUIRE(index);
        CHECK(index.get() == 0);
        index = optional_index::null_value - 1;
        CHECK(*index == optional_index::null_value - 1);
        index = {};
        CHECK_FALSE(index.has_value());
#ifndef NDEBUG
        CHECK_THROWS_AS(index.get(), std::invalid_argument);
        CHECK_THROWS_AS(*index, std::invalid_argument);
        CHECK_THROWS_AS(index = optional_index::null_value, std::invalid_argument);
#endif
    }
}
