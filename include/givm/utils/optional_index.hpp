#ifndef GIVM_UTILS_OPTIONAL_INDEX_HPP
#define GIVM_UTILS_OPTIONAL_INDEX_HPP

#include <cstddef>
#include <limits>
#ifndef NDEBUG
#include <stdexcept>
#endif

namespace givm
{
    class optional_index
    {
    public:
        static constexpr std::size_t null_value = std::numeric_limits<std::size_t>::max();

        constexpr optional_index() noexcept = default;
        constexpr optional_index(std::size_t index) : value_{ index }
        {
#ifndef NDEBUG
            if(index == null_value) throw std::invalid_argument{ "index contains the empty index value" };
#endif
        }

        constexpr explicit operator bool() const noexcept { return value_ != null_value; }
        constexpr bool has_value() const noexcept { return static_cast<bool>(*this); }

        constexpr std::size_t get() const
        {
#ifndef NDEBUG
            if(not *this) throw std::invalid_argument{ "index is empty" };
#endif
            return value_;
        }

        constexpr std::size_t operator*() const { return get(); }
        constexpr std::size_t value() const noexcept { return value_; }

        friend constexpr bool operator==(optional_index, optional_index) noexcept = default;

    private:
        std::size_t value_ = null_value;
    };
}

#endif
