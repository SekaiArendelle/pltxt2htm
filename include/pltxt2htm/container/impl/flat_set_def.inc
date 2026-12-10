/**
 * @file flat_set_def.inc
 * @brief Contract-checked definitions for container::FlatSet.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container {

template<typename Key, typename Compare>
constexpr auto FlatSet<Key, Compare>::insert(this FlatSet& self, const_reference value) noexcept
    -> ::std::pair<iterator, bool>
    requires (::std::is_nothrow_copy_constructible_v<value_type> &&
              ::std::is_nothrow_move_constructible_v<value_type> && ::std::is_nothrow_move_assignable_v<value_type> &&
              ::std::is_nothrow_destructible_v<value_type> &&
              requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                  { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
              })
{
    size_type const index{self.lower_bound_index(value)};
    if (index != self.size() &&
        !static_cast<bool>(static_cast<key_compare const&>(self.compare)(
            static_cast<key_type const&>(value), static_cast<key_type const&>(self.elements[index])))) {
        return {self.iterator_at(index), false};
    }
    value_type inserted(value);
    self.insert_new(index, ::std::move(inserted));
    return {self.iterator_at(index), true};
}

template<typename Key, typename Compare>
constexpr auto FlatSet<Key, Compare>::insert(this FlatSet& self, value_type&& value) noexcept
    -> ::std::pair<iterator, bool>
    requires (::std::is_nothrow_move_constructible_v<value_type> && ::std::is_nothrow_move_assignable_v<value_type> &&
              ::std::is_nothrow_destructible_v<value_type> &&
              requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                  { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
              })
{
    size_type const index{self.lower_bound_index(value)};
    if (index != self.size() &&
        !static_cast<bool>(static_cast<key_compare const&>(self.compare)(
            static_cast<key_type const&>(value), static_cast<key_type const&>(self.elements[index])))) {
        return {self.iterator_at(index), false};
    }
    value_type inserted(::std::move(value));
    self.insert_new(index, ::std::move(inserted));
    return {self.iterator_at(index), true};
}

template<typename Key, typename Compare>
constexpr void FlatSet<Key, Compare>::insert_new(this FlatSet& self, size_type index, value_type&& value) noexcept
    requires (::std::is_nothrow_move_constructible_v<value_type> && ::std::is_nothrow_move_assignable_v<value_type> &&
              ::std::is_nothrow_destructible_v<value_type>)
{
    size_type const old_size{self.size()};
    pltxt2htm_assert(old_size < self.max_size(), u8"FlatSet size exceeds max_size");
    self.elements.reserve(old_size + 1);
    if (index == old_size) {
        self.elements.emplace_back(::std::move(value));
        return;
    }

    self.elements.emplace_back(::std::move(self.elements[old_size - 1]));
    for (size_type current{old_size - 1}; current != index; --current) {
        self.elements[current] = ::std::move(self.elements[current - 1]);
    }
    self.elements[index] = ::std::move(value);
}

template<typename Key, typename Compare>
template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
constexpr FlatSet<Key, Compare>::FlatSet(sorted_unique_t, InputIterator first, Sentinel last,
                                         key_compare compare_) noexcept
    requires (::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
              ::std::is_nothrow_constructible_v<value_type, ::std::iter_reference_t<InputIterator>> &&
              ::std::is_nothrow_move_constructible_v<value_type> && ::std::is_nothrow_move_assignable_v<value_type> &&
              ::std::is_nothrow_destructible_v<value_type> && ::std::is_nothrow_move_constructible_v<key_compare> &&
              requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                  { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
              })
    : compare(::std::move(compare_)) {
    for (; first != last; ++first) {
        value_type value(::std::forward<::std::iter_reference_t<InputIterator>>(*first));
        if (!this->elements.is_empty()) {
            pltxt2htm_assert(static_cast<bool>(static_cast<key_compare const&>(this->compare)(
                                 static_cast<key_type const&>(this->elements[this->elements.size() - 1]),
                                 static_cast<key_type const&>(value))),
                             u8"FlatSet sorted_unique input must be strictly sorted");
        }
        this->elements.emplace_back(::std::move(value));
    }
}

template<typename Key, typename Compare>
constexpr auto FlatSet<Key, Compare>::erase(this FlatSet& self, const_iterator position) noexcept -> iterator
    requires (::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type>)
{
    return self.elements.erase(position);
}

template<typename Key, typename Compare>
constexpr auto FlatSet<Key, Compare>::erase(this FlatSet& self, const_iterator first, const_iterator last) noexcept
    -> iterator
    requires (::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type>)
{
    return self.elements.erase(first, last);
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_contracts.hh"
