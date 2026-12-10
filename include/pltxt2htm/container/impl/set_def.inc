/**
 * @file set_def.inc
 * @brief Out-of-line definitions for container::Set.
 */

#pragma once

#include "ordered_tree_def.inc"

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container {

template<typename Key, typename Compare, typename Allocator>
constexpr Set<Key, Compare, Allocator>::Set(::std::initializer_list<value_type> values) noexcept
    requires (::std::is_nothrow_default_constructible_v<tree_type> &&
              ::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>)
{
    this->insert(values);
}

template<typename Key, typename Compare, typename Allocator>
constexpr Set<Key, Compare, Allocator>::Set(::std::initializer_list<value_type> values,
                                            key_compare const& compare) noexcept
    requires (::std::is_nothrow_constructible_v<tree_type, key_compare const&> &&
              ::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>)
    : tree{compare} {
    this->insert(values);
}

template<typename Key, typename Compare, typename Allocator>
template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
constexpr Set<Key, Compare, Allocator>::Set(InputIterator first, Sentinel last) noexcept
    requires (::std::is_nothrow_default_constructible_v<tree_type> &&
              ::pltxt2htm::details::nothrow_move_input_range<InputIterator, Sentinel> &&
              nothrow_insert_range<InputIterator, Sentinel>)
{
    this->insert(::std::move(first), ::std::move(last));
}

template<typename Key, typename Compare, typename Allocator>
template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
constexpr Set<Key, Compare, Allocator>::Set(InputIterator first, Sentinel last, key_compare const& compare) noexcept
    requires (::std::is_nothrow_constructible_v<tree_type, key_compare const&> &&
              ::pltxt2htm::details::nothrow_move_input_range<InputIterator, Sentinel> &&
              nothrow_insert_range<InputIterator, Sentinel>)
    : tree{compare} {
    this->insert(::std::move(first), ::std::move(last));
}

template<typename Key, typename Compare, typename Allocator>
constexpr auto Set<Key, Compare, Allocator>::operator=(this Set& self,
                                                       ::std::initializer_list<value_type> values) noexcept -> Set&
    requires (::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>)
{
    self.clear();
    self.insert(values);
    return self;
}

template<typename Key, typename Compare, typename Allocator>
template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
constexpr void Set<Key, Compare, Allocator>::insert(this Set& self, InputIterator first, Sentinel last) noexcept
    requires nothrow_insert_range<InputIterator, Sentinel>
{
    for (; first != last; ++first) {
        self.tree.emplace(*first);
    }
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_contracts.hh"
