/**
 * @file map_def.inc
 * @brief Out-of-line definitions for container::Map.
 */

#pragma once

#include "ordered_tree_def.inc"

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container {

template<typename Key, typename T, typename Compare, typename Allocator>
constexpr Map<Key, T, Compare, Allocator>::Map(::std::initializer_list<value_type> values) noexcept
    requires (::std::is_nothrow_default_constructible_v<tree_type> &&
              ::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>)
{
    this->insert(values);
}

template<typename Key, typename T, typename Compare, typename Allocator>
constexpr Map<Key, T, Compare, Allocator>::Map(::std::initializer_list<value_type> values,
                                               key_compare const& compare) noexcept
    requires (::std::is_nothrow_constructible_v<tree_type, key_compare const&> &&
              ::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>)
    : tree{compare} {
    this->insert(values);
}

template<typename Key, typename T, typename Compare, typename Allocator>
template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
constexpr Map<Key, T, Compare, Allocator>::Map(InputIterator first, Sentinel last) noexcept
    requires (::std::is_nothrow_default_constructible_v<tree_type> &&
              ::pltxt2htm::details::nothrow_move_input_range<InputIterator, Sentinel> &&
              nothrow_insert_range<InputIterator, Sentinel>)
{
    this->insert(::std::move(first), ::std::move(last));
}

template<typename Key, typename T, typename Compare, typename Allocator>
template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
constexpr Map<Key, T, Compare, Allocator>::Map(InputIterator first, Sentinel last, key_compare const& compare) noexcept
    requires (::std::is_nothrow_constructible_v<tree_type, key_compare const&> &&
              ::pltxt2htm::details::nothrow_move_input_range<InputIterator, Sentinel> &&
              nothrow_insert_range<InputIterator, Sentinel>)
    : tree{compare} {
    this->insert(::std::move(first), ::std::move(last));
}

template<typename Key, typename T, typename Compare, typename Allocator>
constexpr auto Map<Key, T, Compare, Allocator>::operator=(this Map& self,
                                                          ::std::initializer_list<value_type> values) noexcept -> Map&
    requires (::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>)
{
    self.clear();
    self.insert(values);
    return self;
}

template<typename Key, typename T, typename Compare, typename Allocator>
template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
constexpr void Map<Key, T, Compare, Allocator>::insert(this Map& self, InputIterator first, Sentinel last) noexcept
    requires nothrow_insert_range<InputIterator, Sentinel>
{
    for (; first != last; ++first) {
        self.tree.emplace(*first);
    }
}

template<typename Key, typename T, typename Compare, typename Allocator>
template<typename... Args>
constexpr auto Map<Key, T, Compare, Allocator>::try_emplace(this Map& self, key_type const& key,
                                                            Args&&... args) noexcept -> ::std::pair<iterator, bool>
    requires (::std::is_nothrow_copy_constructible_v<key_type> &&
              ::std::is_nothrow_constructible_v<mapped_type, Args...> && nothrow_key_compare<key_type>)
{
    return self.tree.emplace_unique_key(key, ::std::piecewise_construct, ::std::forward_as_tuple(key),
                                        ::std::forward_as_tuple(::std::forward<Args>(args)...));
}

template<typename Key, typename T, typename Compare, typename Allocator>
template<typename... Args>
constexpr auto Map<Key, T, Compare, Allocator>::try_emplace(this Map& self, key_type&& key, Args&&... args) noexcept
    -> ::std::pair<iterator, bool>
    requires (::std::is_nothrow_move_constructible_v<key_type> &&
              ::std::is_nothrow_constructible_v<mapped_type, Args...> && nothrow_key_compare<key_type>)
{
    return self.tree.emplace_unique_key(key, ::std::piecewise_construct, ::std::forward_as_tuple(::std::move(key)),
                                        ::std::forward_as_tuple(::std::forward<Args>(args)...));
}

template<typename Key, typename T, typename Compare, typename Allocator>
template<typename M>
constexpr auto Map<Key, T, Compare, Allocator>::insert_or_assign(this Map& self, key_type const& key,
                                                                 M&& value) noexcept -> ::std::pair<iterator, bool>
    requires (::std::is_nothrow_copy_constructible_v<key_type> && ::std::is_nothrow_constructible_v<mapped_type, M> &&
              ::std::is_nothrow_assignable_v<mapped_type&, M> && nothrow_key_compare<key_type>)
{
    auto result = self.try_emplace(key, ::std::forward<M>(value));
    if (!result.second) {
        result.first->second = ::std::forward<M>(value);
    }
    return result;
}

template<typename Key, typename T, typename Compare, typename Allocator>
template<typename M>
constexpr auto Map<Key, T, Compare, Allocator>::insert_or_assign(this Map& self, key_type&& key, M&& value) noexcept
    -> ::std::pair<iterator, bool>
    requires (::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_constructible_v<mapped_type, M> &&
              ::std::is_nothrow_assignable_v<mapped_type&, M> && nothrow_key_compare<key_type>)
{
    auto result = self.try_emplace(::std::move(key), ::std::forward<M>(value));
    if (!result.second) {
        result.first->second = ::std::forward<M>(value);
    }
    return result;
}

template<typename Key, typename T, typename Compare, typename Allocator>
constexpr auto Map<Key, T, Compare, Allocator>::operator[](this Map& self, key_type const& key) noexcept -> mapped_type&
    requires nothrow_key_compare<key_type>
{
    auto position = self.find(key);
    pltxt2htm_assert(position != self.end(), u8"Accessing missing key in Map");
    return position->second;
}

template<typename Key, typename T, typename Compare, typename Allocator>
constexpr auto Map<Key, T, Compare, Allocator>::operator[](this Map const& self, key_type const& key) noexcept
    -> mapped_type const&
    requires nothrow_key_compare<key_type>
{
    auto position = self.find(key);
    pltxt2htm_assert(position != self.end(), u8"Accessing missing key in Map");
    return position->second;
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_contracts.hh"
