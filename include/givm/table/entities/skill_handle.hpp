#ifndef GIVM_TABLE_ENTITIES_SKILL_HANDLE_HPP
#define GIVM_TABLE_ENTITIES_SKILL_HANDLE_HPP

#include <limits>
#include <type_traits>

#include "../entity_id.hpp"
#include "../entity_storage.hpp"
#include "../table_accessor.hpp"
#include "../../utils/maybe_const.hpp"
#include "../../utils/debug.hpp"

#include "../../macro_define.hpp"

namespace givm::detail
{
    template<class TStorage>
    class basic_skill_handle
    {
        friend detail::table_accessor;
        friend class ::givm::skill_view;

    public:
        constexpr const givm::table& table() const noexcept
        {
            return *storage_.table;
        }

        static constexpr bool is_mutable = not std::is_const_v<TStorage>;

        using table_type = TStorage;
        using character_type = character_handle<TStorage>;
        using data_type = maybe_mutable<is_mutable, skill_data>;
        using player_type = player_handle<TStorage>;
        using storage_type = detail::skill_entity_storage<TStorage>;

        constexpr operator skill_handle<const TStorage>() const noexcept requires is_mutable
        {
            auto result = detail::table_accessor::make_uninitialized<skill_handle<const TStorage>>();
            detail::table_accessor::storage_of(result) = {
                .table = storage_.table,
                .player = storage_.player,
                .character = storage_.character,
                .data = storage_.data
            };
            return result;
        }

        constexpr bool is_valid() const
        {
            return (storage_.data->definition_and_flags & erased_mask) == 0;
        }

        constexpr explicit operator bool() const
        {
            return is_valid();
        }

        constexpr size_t size() const
        {
            return is_valid() ? 1uz : 0uz;
        }

        constexpr auto begin(this const auto& self)
        {
            return &self;
        }

        constexpr auto end(this const auto& self)
        {
            return &self + self.size();
        }

        constexpr player_type player() const
        {
            auto result = detail::table_accessor::make_uninitialized<player_type>();
            detail::table_accessor::storage_of(result) = {
                .table = storage_.table,
                .data = storage_.player
            };
            return result;
        }

        constexpr character_type character() const
        {
            auto result = detail::table_accessor::make_uninitialized<character_type>();
            detail::table_accessor::storage_of(result) = {
                .table = storage_.table,
                .player = storage_.player,
                .data = storage_.character
            };
            return result;
        }

        constexpr skill_id id() const
        {
            GIVM_ASSERT(storage_.data->definition_and_flags != static_cast<std::uint64_t>(-1));
            return {
                character().id(),
                static_cast<std::uint32_t>(storage_.data - storage_.character->skill_datas.data())
            };
        }

        constexpr auto definition_id() const
        {
            GIVM_ASSERT(storage_.data->definition_and_flags != static_cast<std::uint64_t>(-1));
            return givm::definition_id<definition_category::skill>{
                storage_.data->definition_and_flags & detail::definition_index_mask};
        }

        constexpr void set_definition(skill_definition_id definition) const requires is_mutable
        {
            auto& value = storage_.data->definition_and_flags;
            value = (value & ~detail::definition_index_mask) | definition.value();
        }

        constexpr auto& state() const
        {
            GIVM_ASSERT(storage_.data->definition_and_flags != static_cast<std::uint64_t>(-1));
            return storage_.data->state;
        }

        constexpr void erase() const requires is_mutable
        {
            storage_.data->definition_and_flags |= erased_mask;
        }

    private:
        static constexpr std::uint64_t erased_mask = std::uint64_t{ 1 } << detail::definition_id_bit_width;

        constexpr basic_skill_handle(detail::uninitialized_entity_t) noexcept {}

        storage_type storage_;
    };
}

namespace givm
{
    class skill_view : private detail::basic_skill_handle<const detail::unrestricted_table>
    {
        friend detail::table_accessor;

        using base_type = detail::basic_skill_handle<const detail::unrestricted_table>;

    public:
        static constexpr entity_category category = entity_category::skill;

        using base_type::table;
        using base_type::is_valid;
        using base_type::operator bool;
        using base_type::size;
        using base_type::begin;
        using base_type::end;
        using base_type::player;
        using base_type::character;
        using base_type::id;
        using base_type::definition_id;
        using base_type::state;

    private:
        constexpr skill_view(detail::uninitialized_entity_t tag) noexcept : base_type{ tag } {}
    };
}

#include "../../macro_undef.hpp"
#endif
