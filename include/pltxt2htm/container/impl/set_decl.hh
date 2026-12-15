/**
 * @file set_decl.hh
 * @brief Declarations for container::Set.
 * @details Out-of-line members are defined in set_def.inc. Include container/set.hh
 *          for the complete API.
 */

#pragma once

#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <type_traits>
#include <utility>

#include "ordered_tree_decl.hh"
#include "../../details/concepts.hh"

#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::container {

namespace details {

template<typename Key>
struct SetKeyOfValue {
    using key_type = Key;
    using value_type = Key;

    [[nodiscard]]
    static constexpr auto get(value_type const& value) noexcept -> key_type const& {
        return value;
    }
};

} // namespace details

/**
 * @brief An ordered set with unique keys and stable, separately allocated nodes.
 * @tparam Key Element and key type; all element access is read-only.
 * @tparam Compare Strict weak ordering of keys.
 * @tparam Allocator Stateless fast_io allocator used for node storage.
 *
 * Lookup, single-element insertion, and key erasure take O(log(size())) time.
 * Range insertion takes O(N log(size() + N)); clear and destruction are linear.
 * Insertion preserves all iterators and references. Erasure invalidates only
 * iterators and references to erased elements. Element iterators and references
 * follow storage across swap and move. Move construction leaves the source
 * empty; move assignment swaps contents, including the comparator.
 * Element construction, comparison, and range operations must not throw.
 */
template<typename Key, typename Compare = ::std::less<>, typename Allocator = ::fast_io::native_global_allocator>
class Set {
    using tree_type = details::OrderedTree<Key, details::SetKeyOfValue<Key>, Compare, Allocator>;

public:
    using key_type = Key;
    using value_type = Key;
    using key_compare = Compare;
    using value_compare = Compare;
    using allocator_type = Allocator;
    using size_type = typename tree_type::size_type;
    using difference_type = typename tree_type::difference_type;
    using reference = value_type const&;
    using const_reference = value_type const&;
    using pointer = value_type const*;
    using const_pointer = value_type const*;
    using iterator = typename tree_type::const_iterator;
    using const_iterator = typename tree_type::const_iterator;
    using reverse_iterator = typename tree_type::const_reverse_iterator;
    using const_reverse_iterator = typename tree_type::const_reverse_iterator;

private:
    tree_type tree;

    template<typename K>
    static constexpr bool nothrow_key_compare =
        requires(key_compare const& compare, key_type const& key, K const& lookup_key) {
            { static_cast<bool>(compare(key, lookup_key)) } noexcept;
            { static_cast<bool>(compare(lookup_key, key)) } noexcept;
        };

    template<typename K>
    static constexpr bool transparent_lookup =
        requires { typename key_compare::is_transparent; } && nothrow_key_compare<K>;

    template<typename InputIterator, typename Sentinel>
    static constexpr bool nothrow_insert_range = ::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
                                                 requires(tree_type& storage, InputIterator& first) {
                                                     { storage.emplace(*first) } noexcept;
                                                 };

public:
    constexpr Set() noexcept
        requires ::std::is_nothrow_default_constructible_v<tree_type>
    = default;

    constexpr explicit Set(key_compare const& compare) noexcept
        requires ::std::is_nothrow_constructible_v<tree_type, key_compare const&>
        : tree{compare} {
    }

    constexpr Set(::std::initializer_list<value_type> values) noexcept
        requires (::std::is_nothrow_default_constructible_v<tree_type> &&
                  ::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>);

    constexpr Set(::std::initializer_list<value_type> values, key_compare const& compare) noexcept
        requires (::std::is_nothrow_constructible_v<tree_type, key_compare const&> &&
                  ::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>);

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr Set(InputIterator first, Sentinel last) noexcept
        requires (::std::is_nothrow_default_constructible_v<tree_type> &&
                  ::pltxt2htm::details::nothrow_move_input_range<InputIterator, Sentinel> &&
                  nothrow_insert_range<InputIterator, Sentinel>);

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr Set(InputIterator first, Sentinel last, key_compare const& compare) noexcept
        requires (::std::is_nothrow_constructible_v<tree_type, key_compare const&> &&
                  ::pltxt2htm::details::nothrow_move_input_range<InputIterator, Sentinel> &&
                  nothrow_insert_range<InputIterator, Sentinel>);

    constexpr Set(Set const&) noexcept
        requires ::std::is_nothrow_copy_constructible_v<tree_type>
    = default;

    constexpr Set(Set&&) noexcept
        requires (::std::is_nothrow_move_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<tree_type>)
    = default;

    constexpr ~Set() noexcept = default;

    // Use implicit-object defaulted assignments to avoid Clang's explicit-object
    // defaulted-assignment bugs, documented in inplace_vector_decl.hh. The
    // lvalue qualifier preserves the project's assignment convention.
    constexpr Set& operator=(Set const&) & noexcept
        requires ::std::is_nothrow_copy_assignable_v<tree_type>
    = default;

    constexpr Set& operator=(Set&&) & noexcept
        requires ::std::is_nothrow_move_assignable_v<tree_type>
    = default;

    constexpr auto operator=(this Set& self, ::std::initializer_list<value_type> values) noexcept -> Set&
        requires (::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>);

    [[nodiscard]]
    constexpr auto is_empty(this Set const& self) noexcept -> bool {
        return self.tree.is_empty();
    }

    /// @brief Tests whether the set has no elements, for downstream users only.
#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this Set const&) noexcept -> bool = delete
    #if __cpp_deleted_function >= 202403L
        #if defined __clang__
            #pragma clang diagnostic push
            #pragma clang diagnostic ignored "-Wc++26-extensions"
        #endif
        ("empty() is external-only; use is_empty() inside pltxt2htm")
        #if defined __clang__
            #pragma clang diagnostic pop
        #endif
    #endif
        ;
#else
    [[nodiscard]]
    constexpr auto empty(this Set const& self) noexcept -> bool {
        return self.is_empty();
    }
#endif

    [[nodiscard]]
    constexpr auto size(this Set const& self) noexcept -> size_type {
        return self.tree.size();
    }

    [[nodiscard]]
    constexpr auto max_size(this Set const& self) noexcept -> size_type {
        return self.tree.max_size();
    }

    [[nodiscard]]
    constexpr auto get_allocator(this Set const&) noexcept -> allocator_type
        requires ::std::is_nothrow_default_constructible_v<allocator_type>
    {
        return {};
    }

    [[nodiscard]]
    constexpr auto key_comp(this Set const& self) noexcept -> key_compare
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
    {
        return self.tree.key_comp();
    }

    [[nodiscard]]
    constexpr auto value_comp(this Set const& self) noexcept -> value_compare
        requires ::std::is_nothrow_copy_constructible_v<value_compare>
    {
        return self.tree.key_comp();
    }

    [[nodiscard]]
    constexpr auto begin(this Set const& self) noexcept -> iterator {
        return self.tree.cbegin();
    }

    [[nodiscard]]
    constexpr auto end(this Set const& self) noexcept -> iterator {
        return self.tree.cend();
    }

    [[nodiscard]]
    constexpr auto cbegin(this Set const& self) noexcept -> const_iterator {
        return self.tree.cbegin();
    }

    [[nodiscard]]
    constexpr auto cend(this Set const& self) noexcept -> const_iterator {
        return self.tree.cend();
    }

    [[nodiscard]]
    constexpr auto rbegin(this Set const& self) noexcept -> reverse_iterator {
        return self.tree.crbegin();
    }

    [[nodiscard]]
    constexpr auto rend(this Set const& self) noexcept -> reverse_iterator {
        return self.tree.crend();
    }

    [[nodiscard]]
    constexpr auto crbegin(this Set const& self) noexcept -> const_reverse_iterator {
        return self.tree.crbegin();
    }

    [[nodiscard]]
    constexpr auto crend(this Set const& self) noexcept -> const_reverse_iterator {
        return self.tree.crend();
    }

    constexpr auto insert(this Set& self, const_reference value) noexcept -> ::std::pair<iterator, bool>
        requires requires {
            { self.tree.emplace(value) } noexcept;
        }
    {
        return self.tree.emplace(value);
    }

    constexpr auto insert(this Set& self, value_type&& value) noexcept -> ::std::pair<iterator, bool>
        requires requires {
            { self.tree.emplace(::std::move(value)) } noexcept;
        }
    {
        return self.tree.emplace(::std::move(value));
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr void insert(this Set& self, InputIterator first, Sentinel last) noexcept
        requires nothrow_insert_range<InputIterator, Sentinel>;

    constexpr void insert(this Set& self, ::std::initializer_list<value_type> values) noexcept
        requires (::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>)
    {
        self.insert(values.begin(), values.end());
    }

    template<typename... Args>
    constexpr auto emplace(this Set& self, Args&&... args) noexcept -> ::std::pair<iterator, bool>
        requires requires {
            { self.tree.emplace(::std::forward<Args>(args)...) } noexcept;
        }
    {
        return self.tree.emplace(::std::forward<Args>(args)...);
    }

    constexpr void clear(this Set& self) noexcept {
        self.tree.clear();
    }

    constexpr void swap(this Set& self, Set& other) noexcept
        requires requires {
            { self.tree.swap(other.tree) } noexcept;
        }
    {
        self.tree.swap(other.tree);
    }

    constexpr auto erase(this Set& self, const_iterator position) noexcept -> iterator {
        return self.tree.erase(position);
    }

    constexpr auto erase(this Set& self, const_iterator first, const_iterator last) noexcept -> iterator {
        return self.tree.erase(first, last);
    }

    constexpr auto erase(this Set& self, key_type const& key) noexcept -> size_type
        requires nothrow_key_compare<key_type>
    {
        auto position = self.find(key);
        if (position == self.end()) {
            return 0;
        }
        self.tree.erase(position);
        return 1;
    }

    template<typename K>
    constexpr auto erase(this Set& self, K&& key) noexcept -> size_type
        requires (transparent_lookup<::std::remove_reference_t<K>> && !::std::is_convertible_v<K, iterator> &&
                  !::std::is_convertible_v<K, const_iterator>)
    {
        auto position = self.find(key);
        if (position == self.end()) {
            return 0;
        }
        self.tree.erase(position);
        return 1;
    }

    [[nodiscard]]
    constexpr auto find(this Set const& self, key_type const& key) noexcept -> iterator
        requires nothrow_key_compare<key_type>
    {
        return self.tree.find(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto find(this Set const& self, K const& key) noexcept -> iterator
        requires transparent_lookup<K>
    {
        return self.tree.find(key);
    }

    [[nodiscard]]
    constexpr auto contains(this Set const& self, key_type const& key) noexcept -> bool
        requires nothrow_key_compare<key_type>
    {
        return self.tree.contains(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto contains(this Set const& self, K const& key) noexcept -> bool
        requires transparent_lookup<K>
    {
        return self.tree.contains(key);
    }

    [[nodiscard]]
    constexpr auto count(this Set const& self, key_type const& key) noexcept -> size_type
        requires nothrow_key_compare<key_type>
    {
        return self.tree.count(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto count(this Set const& self, K const& key) noexcept -> size_type
        requires transparent_lookup<K>
    {
        return self.tree.count(key);
    }

    [[nodiscard]]
    constexpr auto lower_bound(this Set const& self, key_type const& key) noexcept -> iterator
        requires nothrow_key_compare<key_type>
    {
        return self.tree.lower_bound(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto lower_bound(this Set const& self, K const& key) noexcept -> iterator
        requires transparent_lookup<K>
    {
        return self.tree.lower_bound(key);
    }

    [[nodiscard]]
    constexpr auto upper_bound(this Set const& self, key_type const& key) noexcept -> iterator
        requires nothrow_key_compare<key_type>
    {
        return self.tree.upper_bound(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto upper_bound(this Set const& self, K const& key) noexcept -> iterator
        requires transparent_lookup<K>
    {
        return self.tree.upper_bound(key);
    }

    [[nodiscard]]
    constexpr auto equal_range(this Set const& self, key_type const& key) noexcept -> ::std::pair<iterator, iterator>
        requires nothrow_key_compare<key_type>
    {
        return self.tree.equal_range(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto equal_range(this Set const& self, K const& key) noexcept -> ::std::pair<iterator, iterator>
        requires transparent_lookup<K>
    {
        return self.tree.equal_range(key);
    }

    template<typename RightAllocator>
    [[nodiscard]]
    constexpr auto operator==(this Set const& self, Set<Key, Compare, RightAllocator> const& right) noexcept -> bool
        requires ::pltxt2htm::details::nothrow_equality_comparable<value_type>
    {
        if (self.size() != right.size()) {
            return false;
        }
        auto left_position = self.begin();
        auto right_position = right.begin();
        auto const last = self.end();
        for (; left_position != last; ++left_position, ++right_position) {
            if (!static_cast<bool>(*left_position == *right_position)) {
                return false;
            }
        }
        return true;
    }
};

template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
Set(InputIterator, Sentinel) -> Set<::std::iter_value_t<InputIterator>>;

template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel, typename Compare>
Set(InputIterator, Sentinel, Compare) -> Set<::std::iter_value_t<InputIterator>, Compare>;

template<typename Key>
Set(::std::initializer_list<Key>) -> Set<Key>;

template<typename Key, typename Compare>
Set(::std::initializer_list<Key>, Compare) -> Set<Key, Compare>;

template<typename Key, typename Compare, typename Allocator>
constexpr void swap(Set<Key, Compare, Allocator>& left, Set<Key, Compare, Allocator>& right) noexcept
    requires requires {
        { left.swap(right) } noexcept;
    }
{
    left.swap(right);
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_macro_hygiene.hh"
