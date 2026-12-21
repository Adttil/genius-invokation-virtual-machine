#ifndef GIVM_DEFINITION_TAG_MASK_HPP
#define GIVM_DEFINITION_TAG_MASK_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include "../table.hpp"
#include "../utils/small_bitset.hpp"

namespace givm
{
    class tag_mask_view
    {
    public:
        constexpr std::size_t size() const noexcept { return bits_.size(); }
        constexpr bool empty() const noexcept { return bits_.empty(); }
        bool has(tag_id id) const { return id.value() < bits_.size() && bits_[id.value()]; }
        bool has_all(std::span<const tag_id> tags) const
        {
            for(auto tag : tags) if(not has(tag)) return false;
            return true;
        }
        bool has_any(std::span<const tag_id> tags) const
        {
            for(auto tag : tags) if(has(tag)) return true;
            return false;
        }
        bool matches(std::span<const tag_id> required, std::span<const tag_id> excluded = {}) const
        {
            return has_all(required) && not has_any(excluded);
        }
        auto begin() const noexcept { return bits_.begin(); }
        auto end() const noexcept { return bits_.end(); }

    private:
        friend class tag_mask;
        friend class definition_library;
        constexpr explicit tag_mask_view(bitset_view bits) noexcept : bits_{ bits } {}
        constexpr tag_mask_view(const std::uint64_t* words, std::size_t size, std::size_t stride) noexcept
            : bits_{ { words, stride }, size } {}

        struct tag_words
        {
            const std::uint64_t* data;
            std::size_t stride = 1;

            constexpr std::uint64_t operator[](std::size_t index) const noexcept { return data[index * stride]; }
            constexpr bool operator==(const tag_words&) const noexcept = default;
        };
        detail::basic_bitset_view<tag_words> bits_;
    };

    class tag_mask
    {
    public:
        tag_mask() = default;

        explicit tag_mask(size_t size)
        : bits_(size)
        {}

        tag_mask_view take(std::size_t count) const noexcept
        {
            return tag_mask_view{ bits_.take(count) };
        }

        void set(tag_id id, bool value = true)
        {
            bits_[id.value()] = value;
        }

        bool has(tag_id id) const
        {
            return bits_[id.value()];
        }

        bool has_all(std::span<const tag_id> tags) const
        {
            for(tag_id tag : tags)
            {
                if(not has(tag))
                {
                    return false;
                }
            }
            return true;
        }

        bool has_any(std::span<const tag_id> tags) const
        {
            for(tag_id tag : tags)
            {
                if(has(tag))
                {
                    return true;
                }
            }
            return false;
        }

        bool matches(
            std::span<const tag_id> required_tags,
            std::span<const tag_id> excluded_tags = {}
        ) const
        {
            if(not has_all(required_tags))
            {
                return false;
            }

            for(tag_id tag : excluded_tags)
            {
                if(has(tag))
                {
                    return false;
                }
            }
            return true;
        }

    private:
        small_bitset<192> bits_;
    };

}

#endif
