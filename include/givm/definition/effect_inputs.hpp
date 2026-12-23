#ifndef GIVM_DEFINITION_EFFECT_INPUTS_HPP
#define GIVM_DEFINITION_EFFECT_INPUTS_HPP

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

#include "effect.hpp"
#include "../utils/stack.hpp"

namespace givm::detail
{
    struct effect_inputs_builder;

    struct effect_input_description
    {
        std::size_t marker;
        std::uint32_t response_index = 0;
        normal_effect entry;
        std::vector<effect_input_description> children;
    };

    struct deferred_effect_input
    {
        normal_effect entry;
        std::size_t input_bytes;
    };
}

namespace givm
{
    class effect_inputs
    {
    public:
        effect_inputs() noexcept = default;
        effect_inputs(const effect_inputs&) = default;
        effect_inputs(effect_inputs&&) noexcept = default;
        effect_inputs& operator=(const effect_inputs&) = default;
        effect_inputs& operator=(effect_inputs&&) noexcept = default;
        ~effect_inputs() = default;

        std::span<const unsigned char> bytes() const noexcept
        {
            return { frames_.data(), frames_.size() };
        }

#ifndef NDEBUG
        std::span<const detail::effect_input_description> descriptions() const noexcept
        {
            return descriptions_;
        }
#endif

    private:
        friend struct detail::effect_inputs_builder;
        frame_stack frames_;
#ifndef NDEBUG
        std::vector<detail::effect_input_description> descriptions_;
#endif
    };
}

#endif
