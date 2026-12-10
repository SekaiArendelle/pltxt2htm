/**
 * @file map_decl.hh
 * @brief Declarations for container::Map.
 * @details Contract-checked members are declared here and defined in map_def.inc.
 *          Include container/map.hh for the complete API.
 */

#pragma once

#include <concepts>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <tuple>
#include <type_traits>
#include <utility>

#include "ordered_tree_decl.hh"
#include "../../details/concepts.hh"

#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::container {

namespace details {

template<typename Key, typename T>
struct MapKeyOfValue {
    using key_type = Key;
    using value_type = ::std::pair<Key const, T>;

    [[nodiscard]]
    static constexpr auto get(value_type const& value) noexcept -> key_type const& {
        return value.first;
    }
};

} // namespace details

/**
 * @brief An ordered map with unique keys and stable, separately allocated nodes.
 * @tparam Key Key type; stored keys are immutable.
 * @tparam T Mapped type.
 * @tparam Compare Strict weak ordering of keys.
 * @tparam Allocator Stateless fast_io allocator used for node storage.
 *
 * Lookup, single-element insertion, and key erasure take O(log(size())) time.
 * Range insertion takes O(N log(size() + N)); clear and destruction are linear.
 * Insertion preserves all iterators and references. Erasure invalidates only
 * iterators and references to erased elements. Element iterators and references
 * follow storage across swap and move. Move construction leaves the source
 * empty; move assignment swaps contents, including the comparator.
 *
 * Element construction, comparison, and range operations must not throw.
 * operator[] requires an existing key and never inserts a missing element.
 */
template<typename Key, typename T, typename Compare = ::std::less<>,
         typename Allocator = ::fast_io::native_global_allocator>
class Map {
    using tree_type =
        details::OrderedTree<::std::pair<Key const, T>, details::MapKeyOfValue<Key, T>, Compare, Allocator>;

public:
    using key_type = Key;
    using mapped_type = T;
    using value_type = ::std::pair<key_type const, mapped_type>;
    using key_compare = Compare;
    using allocator_type = Allocator;
    using size_type = typename tree_type::size_type;
    using difference_type = typename tree_type::difference_type;
    using reference = value_type&;
    using const_reference = value_type const&;
    using pointer = value_type*;
    using const_pointer = value_type const*;
    using iterator = typename tree_type::iterator;
    using const_iterator = typename tree_type::const_iterator;
    using reverse_iterator = typename tree_type::reverse_iterator;
    using const_reverse_iterator = typename tree_type::const_reverse_iterator;

    class value_compare {
        friend class Map;

        key_compare compare;

        constexpr explicit value_compare(key_compare const& compare_) noexcept
            requires ::std::is_nothrow_copy_constructible_v<key_compare>
            : compare(compare_) {
        }

    public:
        [[nodiscard]]
        constexpr auto operator()(this value_compare const& self, const_reference left, const_reference right) noexcept
            -> bool
            requires requires {
                { static_cast<bool>(self.compare(left.first, right.first)) } noexcept;
            }
        {
            return static_cast<bool>(self.compare(left.first, right.first));
        }
    };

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
    constexpr Map() noexcept
        requires ::std::is_nothrow_default_constructible_v<tree_type>
    = default;

    constexpr explicit Map(key_compare const& compare) noexcept
        requires ::std::is_nothrow_constructible_v<tree_type, key_compare const&>
        : tree{compare} {
    }

    constexpr Map(::std::initializer_list<value_type> values) noexcept
        requires (::std::is_nothrow_default_constructible_v<tree_type> &&
                  ::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>);

    constexpr Map(::std::initializer_list<value_type> values, key_compare const& compare) noexcept
        requires (::std::is_nothrow_constructible_v<tree_type, key_compare const&> &&
                  ::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>);

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr Map(InputIterator first, Sentinel last) noexcept
        requires (::std::is_nothrow_default_constructible_v<tree_type> &&
                  ::pltxt2htm::details::nothrow_move_input_range<InputIterator, Sentinel> &&
                  nothrow_insert_range<InputIterator, Sentinel>);

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr Map(InputIterator first, Sentinel last, key_compare const& compare) noexcept
        requires (::std::is_nothrow_constructible_v<tree_type, key_compare const&> &&
                  ::pltxt2htm::details::nothrow_move_input_range<InputIterator, Sentinel> &&
                  nothrow_insert_range<InputIterator, Sentinel>);

    constexpr Map(Map const&) noexcept
        requires ::std::is_nothrow_copy_constructible_v<tree_type>
    = default;

    constexpr Map(Map&&) noexcept
        requires (::std::is_nothrow_move_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<tree_type>)
    = default;

    constexpr ~Map() noexcept = default;

    // Use implicit-object defaulted assignments to avoid Clang's explicit-object
    // defaulted-assignment bugs, documented in inplace_vector_decl.hh. The
    // lvalue qualifier preserves the project's assignment convention.
    constexpr Map& operator=(Map const&) & noexcept
        requires ::std::is_nothrow_copy_assignable_v<tree_type>
    = default;

    constexpr Map& operator=(Map&&) & noexcept
        requires ::std::is_nothrow_move_assignable_v<tree_type>
    = default;

    constexpr auto operator=(this Map& self, ::std::initializer_list<value_type> values) noexcept -> Map&
        requires (::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>);

    [[nodiscard]]
    constexpr auto is_empty(this Map const& self) noexcept -> bool {
        return self.tree.is_empty();
    }

    /// @brief Tests whether the map has no elements, for downstream users only.
#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this Map const&) noexcept -> bool = delete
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
    constexpr auto empty(this Map const& self) noexcept -> bool {
        return self.is_empty();
    }
#endif

    [[nodiscard]]
    constexpr auto size(this Map const& self) noexcept -> size_type {
        return self.tree.size();
    }

    [[nodiscard]]
    constexpr auto max_size(this Map const& self) noexcept -> size_type {
        return self.tree.max_size();
    }

    [[nodiscard]]
    constexpr auto get_allocator(this Map const&) noexcept -> allocator_type
        requires ::std::is_nothrow_default_constructible_v<allocator_type>
    {
        return {};
    }

    [[nodiscard]]
    constexpr auto key_comp(this Map const& self) noexcept -> key_compare
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
    {
        return self.tree.key_comp();
    }

    [[nodiscard]]
    constexpr auto value_comp(this Map const& self) noexcept -> value_compare
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
    {
        return value_compare{self.tree.key_comp()};
    }

    // Forward constness while keeping the tree an lvalue, including when the
    // wrapper is an rvalue: these accessors return iterators into existing nodes.
    [[nodiscard]]
    constexpr auto begin(this auto&& self) noexcept -> decltype(auto) {
        return ::std::forward_like<decltype(self)&>(self.tree).begin();
    }

    [[nodiscard]]
    constexpr auto end(this auto&& self) noexcept -> decltype(auto) {
        return ::std::forward_like<decltype(self)&>(self.tree).end();
    }

    [[nodiscard]]
    constexpr auto cbegin(this Map const& self) noexcept -> const_iterator {
        return self.tree.cbegin();
    }

    [[nodiscard]]
    constexpr auto cend(this Map const& self) noexcept -> const_iterator {
        return self.tree.cend();
    }

    [[nodiscard]]
    constexpr auto rbegin(this auto&& self) noexcept -> decltype(auto) {
        return ::std::forward_like<decltype(self)&>(self.tree).rbegin();
    }

    [[nodiscard]]
    constexpr auto rend(this auto&& self) noexcept -> decltype(auto) {
        return ::std::forward_like<decltype(self)&>(self.tree).rend();
    }

    [[nodiscard]]
    constexpr auto crbegin(this Map const& self) noexcept -> const_reverse_iterator {
        return self.tree.crbegin();
    }

    [[nodiscard]]
    constexpr auto crend(this Map const& self) noexcept -> const_reverse_iterator {
        return self.tree.crend();
    }

    constexpr auto insert(this Map& self, const_reference value) noexcept -> ::std::pair<iterator, bool>
        requires requires {
            { self.tree.emplace(value) } noexcept;
        }
    {
        return self.tree.emplace(value);
    }

    constexpr auto insert(this Map& self, value_type&& value) noexcept -> ::std::pair<iterator, bool>
        requires requires {
            { self.tree.emplace(::std::move(value)) } noexcept;
        }
    {
        return self.tree.emplace(::std::move(value));
    }

    template<typename Pair>
    constexpr auto insert(this Map& self, Pair&& value) noexcept -> ::std::pair<iterator, bool>
        requires (!::std::same_as<::std::remove_cvref_t<Pair>, value_type> &&
                  requires {
                      { self.tree.emplace(::std::forward<Pair>(value)) } noexcept;
                  })
    {
        return self.tree.emplace(::std::forward<Pair>(value));
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr void insert(this Map& self, InputIterator first, Sentinel last) noexcept
        requires nothrow_insert_range<InputIterator, Sentinel>;

    constexpr void insert(this Map& self, ::std::initializer_list<value_type> values) noexcept
        requires (::std::is_nothrow_copy_constructible_v<value_type> && nothrow_key_compare<key_type>)
    {
        self.insert(values.begin(), values.end());
    }

    template<typename... Args>
    constexpr auto emplace(this Map& self, Args&&... args) noexcept -> ::std::pair<iterator, bool>
        requires requires {
            { self.tree.emplace(::std::forward<Args>(args)...) } noexcept;
        }
    {
        // OrderedTree checks piecewise pair construction component by component;
        // std::pair's piecewise constructor need not itself be marked noexcept.
        return self.tree.emplace(::std::forward<Args>(args)...);
    }

    /// @brief Constructs a mapped value only when the key is absent.
    /// @details A duplicate key leaves the key and all constructor arguments untouched.
    template<typename... Args>
    constexpr auto try_emplace(this Map& self, key_type const& key, Args&&... args) noexcept
        -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_copy_constructible_v<key_type> &&
                  ::std::is_nothrow_constructible_v<mapped_type, Args...> && nothrow_key_compare<key_type>);

    template<typename... Args>
    constexpr auto try_emplace(this Map& self, key_type&& key, Args&&... args) noexcept -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_move_constructible_v<key_type> &&
                  ::std::is_nothrow_constructible_v<mapped_type, Args...> && nothrow_key_compare<key_type>);

    template<typename M>
    constexpr auto insert_or_assign(this Map& self, key_type const& key, M&& value) noexcept
        -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_copy_constructible_v<key_type> &&
                  ::std::is_nothrow_constructible_v<mapped_type, M> &&
                  ::std::is_nothrow_assignable_v<mapped_type&, M> && nothrow_key_compare<key_type>);

    template<typename M>
    constexpr auto insert_or_assign(this Map& self, key_type&& key, M&& value) noexcept -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_move_constructible_v<key_type> &&
                  ::std::is_nothrow_constructible_v<mapped_type, M> &&
                  ::std::is_nothrow_assignable_v<mapped_type&, M> && nothrow_key_compare<key_type>);

    /// @pre The key exists in the map; a missing key violates the contract.
    [[nodiscard]]
    constexpr auto operator[](this Map& self, key_type const& key) noexcept -> mapped_type&
        requires nothrow_key_compare<key_type>;

    /// @pre The key exists in the map; a missing key violates the contract.
    [[nodiscard]]
    constexpr auto operator[](this Map const& self, key_type const& key) noexcept -> mapped_type const&
        requires nothrow_key_compare<key_type>;

    constexpr void clear(this Map& self) noexcept {
        self.tree.clear();
    }

    constexpr void swap(this Map& self, Map& other) noexcept
        requires requires {
            { self.tree.swap(other.tree) } noexcept;
        }
    {
        self.tree.swap(other.tree);
    }

    constexpr auto erase(this Map& self, const_iterator position) noexcept -> iterator {
        return self.tree.erase(position);
    }

    constexpr auto erase(this Map& self, const_iterator first, const_iterator last) noexcept -> iterator {
        return self.tree.erase(first, last);
    }

    constexpr auto erase(this Map& self, key_type const& key) noexcept -> size_type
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
    constexpr auto erase(this Map& self, K&& key) noexcept -> size_type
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
    constexpr auto find(this auto&& self, key_type const& key) noexcept -> decltype(auto)
        requires nothrow_key_compare<key_type>
    {
        return ::std::forward_like<decltype(self)&>(self.tree).find(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto find(this auto&& self, K const& key) noexcept -> decltype(auto)
        requires transparent_lookup<K>
    {
        return ::std::forward_like<decltype(self)&>(self.tree).find(key);
    }

    [[nodiscard]]
    constexpr auto contains(this Map const& self, key_type const& key) noexcept -> bool
        requires nothrow_key_compare<key_type>
    {
        return self.tree.contains(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto contains(this Map const& self, K const& key) noexcept -> bool
        requires transparent_lookup<K>
    {
        return self.tree.contains(key);
    }

    [[nodiscard]]
    constexpr auto count(this Map const& self, key_type const& key) noexcept -> size_type
        requires nothrow_key_compare<key_type>
    {
        return self.tree.count(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto count(this Map const& self, K const& key) noexcept -> size_type
        requires transparent_lookup<K>
    {
        return self.tree.count(key);
    }

    [[nodiscard]]
    constexpr auto lower_bound(this auto&& self, key_type const& key) noexcept -> decltype(auto)
        requires nothrow_key_compare<key_type>
    {
        return ::std::forward_like<decltype(self)&>(self.tree).lower_bound(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto lower_bound(this auto&& self, K const& key) noexcept -> decltype(auto)
        requires transparent_lookup<K>
    {
        return ::std::forward_like<decltype(self)&>(self.tree).lower_bound(key);
    }

    [[nodiscard]]
    constexpr auto upper_bound(this auto&& self, key_type const& key) noexcept -> decltype(auto)
        requires nothrow_key_compare<key_type>
    {
        return ::std::forward_like<decltype(self)&>(self.tree).upper_bound(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto upper_bound(this auto&& self, K const& key) noexcept -> decltype(auto)
        requires transparent_lookup<K>
    {
        return ::std::forward_like<decltype(self)&>(self.tree).upper_bound(key);
    }

    [[nodiscard]]
    constexpr auto equal_range(this auto&& self, key_type const& key) noexcept -> decltype(auto)
        requires nothrow_key_compare<key_type>
    {
        return ::std::forward_like<decltype(self)&>(self.tree).equal_range(key);
    }

    template<typename K>
    [[nodiscard]]
    constexpr auto equal_range(this auto&& self, K const& key) noexcept -> decltype(auto)
        requires transparent_lookup<K>
    {
        return ::std::forward_like<decltype(self)&>(self.tree).equal_range(key);
    }

    template<typename RightAllocator>
    [[nodiscard]]
    constexpr auto operator==(this Map const& self, Map<Key, T, Compare, RightAllocator> const& right) noexcept -> bool
        requires (::pltxt2htm::details::nothrow_equality_comparable<key_type> &&
                  ::pltxt2htm::details::nothrow_equality_comparable<mapped_type>)
    {
        if (self.size() != right.size()) {
            return false;
        }
        auto left_position = self.begin();
        auto right_position = right.begin();
        auto const last = self.end();
        for (; left_position != last; ++left_position, ++right_position) {
            // Compare the stored components directly: pair::operator== is not
            // consistently annotated noexcept by standard libraries.
            if (!static_cast<bool>(left_position->first == right_position->first) ||
                !static_cast<bool>(left_position->second == right_position->second)) {
                return false;
            }
        }
        return true;
    }
};

template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
Map(InputIterator, Sentinel) -> Map<::std::remove_const_t<typename ::std::iter_value_t<InputIterator>::first_type>,
                                    typename ::std::iter_value_t<InputIterator>::second_type>;

template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel, typename Compare>
Map(InputIterator, Sentinel, Compare)
    -> Map<::std::remove_const_t<typename ::std::iter_value_t<InputIterator>::first_type>,
           typename ::std::iter_value_t<InputIterator>::second_type, Compare>;

template<typename Key, typename T>
Map(::std::initializer_list<::std::pair<Key, T>>) -> Map<::std::remove_const_t<Key>, T>;

template<typename Key, typename T, typename Compare>
Map(::std::initializer_list<::std::pair<Key, T>>, Compare) -> Map<::std::remove_const_t<Key>, T, Compare>;

template<typename Key, typename T, typename Compare, typename Allocator>
constexpr void swap(Map<Key, T, Compare, Allocator>& left, Map<Key, T, Compare, Allocator>& right) noexcept
    requires requires {
        { left.swap(right) } noexcept;
    }
{
    left.swap(right);
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_macro_hygiene.hh"
