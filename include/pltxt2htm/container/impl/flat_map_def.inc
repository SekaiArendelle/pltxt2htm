/**
 * @file flat_map_def.inc
 * @brief Contract-checked definitions for container::FlatMap.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container {

template<typename Key, typename T, typename Compare>
constexpr void FlatMap<Key, T, Compare>::insert_new(this FlatMap& self, size_type index, key_type&& key,
                                                    mapped_type&& mapped) noexcept
    requires (::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
              ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
              ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>)
{
    size_type const old_size{self.size()};
    pltxt2htm_assert(old_size < self.max_size(), u8"FlatMap size exceeds max_size");
    self.keys_storage.reserve(old_size + 1);
    self.mapped_storage.reserve(old_size + 1);
    if (index == old_size) {
        self.keys_storage.emplace_back(::std::move(key));
        self.mapped_storage.emplace_back(::std::move(mapped));
        return;
    }

    self.keys_storage.emplace_back(::std::move(self.keys_storage[old_size - 1]));
    self.mapped_storage.emplace_back(::std::move(self.mapped_storage[old_size - 1]));
    for (size_type current{old_size - 1}; current != index; --current) {
        self.keys_storage[current] = ::std::move(self.keys_storage[current - 1]);
        self.mapped_storage[current] = ::std::move(self.mapped_storage[current - 1]);
    }
    self.keys_storage[index] = ::std::move(key);
    self.mapped_storage[index] = ::std::move(mapped);
}

template<typename Key, typename T, typename Compare>
template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
constexpr FlatMap<Key, T, Compare>::FlatMap(sorted_unique_t, InputIterator first, Sentinel last,
                                            key_compare compare_) noexcept
    requires (::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
              ::std::is_nothrow_constructible_v<key_type, decltype(((*::std::declval<InputIterator&>()).first))> &&
              ::std::is_nothrow_constructible_v<mapped_type, decltype(((*::std::declval<InputIterator&>()).second))> &&
              ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
              ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
              ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
              ::std::is_nothrow_move_constructible_v<key_compare> &&
              requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                  { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
              })
    : compare(::std::move(compare_)) {
    for (; first != last; ++first) {
        auto&& entry = *first;
        key_type key(::std::forward<decltype(entry)>(entry).first);
        mapped_type mapped(::std::forward<decltype(entry)>(entry).second);
        if (!this->is_empty()) {
            pltxt2htm_assert(static_cast<bool>(static_cast<key_compare const&>(this->compare)(
                                 static_cast<key_type const&>(this->keys_storage[this->size() - 1]),
                                 static_cast<key_type const&>(key))),
                             u8"FlatMap sorted_unique input must be strictly sorted");
        }
        this->keys_storage.emplace_back(::std::move(key));
        this->mapped_storage.emplace_back(::std::move(mapped));
    }
}

template<typename Key, typename T, typename Compare>
constexpr auto FlatMap<Key, T, Compare>::at(this FlatMap& self, key_type const& key) noexcept -> mapped_type&
    requires requires(key_compare const& comparator, key_type const& left, key_type const& right) {
        { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
    }
{
    size_type const index{self.lower_bound_index(key)};
    pltxt2htm_assert(index != self.size() && !static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                                                 key, static_cast<key_type const&>(self.keys_storage[index]))),
                     u8"Key not found in FlatMap");
    return self.mapped_storage[index];
}

template<typename Key, typename T, typename Compare>
constexpr auto FlatMap<Key, T, Compare>::at(this FlatMap const& self, key_type const& key) noexcept
    -> mapped_type const&
    requires requires(key_compare const& comparator, key_type const& left, key_type const& right) {
        { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
    }
{
    size_type const index{self.lower_bound_index(key)};
    pltxt2htm_assert(index != self.size() && !static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                                                 key, static_cast<key_type const&>(self.keys_storage[index]))),
                     u8"Key not found in FlatMap");
    return self.mapped_storage[index];
}

template<typename Key, typename T, typename Compare>
constexpr auto FlatMap<Key, T, Compare>::erase(this FlatMap& self, const_iterator position) noexcept -> iterator
    requires (::std::is_nothrow_move_assignable_v<key_type> && ::std::is_nothrow_destructible_v<key_type> &&
              ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>)
{
    pltxt2htm_assert(position.key_begin == self.keys_storage.data() &&
                         position.mapped_begin == self.mapped_storage.data() && position.position >= 0 &&
                         static_cast<size_type>(position.position) < self.size(),
                     u8"Invalid FlatMap erase iterator");
    size_type const index{static_cast<size_type>(position.position)};
    auto const key_position{self.keys_storage.cbegin() == nullptr ? nullptr : self.keys_storage.cbegin() + index};
    auto const mapped_position{self.mapped_storage.cbegin() == nullptr ? nullptr
                                                                       : self.mapped_storage.cbegin() + index};
    self.keys_storage.erase(key_position);
    self.mapped_storage.erase(mapped_position);
    return self.iterator_at(index);
}

template<typename Key, typename T, typename Compare>
constexpr auto FlatMap<Key, T, Compare>::erase(this FlatMap& self, const_iterator first, const_iterator last) noexcept
    -> iterator
    requires (::std::is_nothrow_move_assignable_v<key_type> && ::std::is_nothrow_destructible_v<key_type> &&
              ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>)
{
    pltxt2htm_assert(first.key_begin == self.keys_storage.data() && last.key_begin == self.keys_storage.data() &&
                         first.mapped_begin == self.mapped_storage.data() &&
                         last.mapped_begin == self.mapped_storage.data() && first.position >= 0 &&
                         first.position <= last.position && static_cast<size_type>(last.position) <= self.size(),
                     u8"Invalid FlatMap erase range");
    size_type const first_index{static_cast<size_type>(first.position)};
    size_type const last_index{static_cast<size_type>(last.position)};
    auto const key_first{self.keys_storage.cbegin() == nullptr ? nullptr : self.keys_storage.cbegin() + first_index};
    auto const key_last{self.keys_storage.cbegin() == nullptr ? nullptr : self.keys_storage.cbegin() + last_index};
    auto const mapped_first{self.mapped_storage.cbegin() == nullptr ? nullptr
                                                                    : self.mapped_storage.cbegin() + first_index};
    auto const mapped_last{self.mapped_storage.cbegin() == nullptr ? nullptr
                                                                   : self.mapped_storage.cbegin() + last_index};
    self.keys_storage.erase(key_first, key_last);
    self.mapped_storage.erase(mapped_first, mapped_last);
    return self.iterator_at(first_index);
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_contracts.hh"
