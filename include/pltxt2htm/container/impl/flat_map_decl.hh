/**
 * @file flat_map_decl.hh
 * @brief Declarations for container::FlatMap.
 */

#pragma once

#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

#include "../flat_associative_tags.hh"
#include "../span.hh"
#include "../vector.hh"
#include "../../details/concepts.hh"

#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::container {

/**
 * @brief A key-sorted map backed by parallel contiguous key and mapped-value sequences.
 * @tparam Key Key type.
 * @tparam T Mapped type.
 * @tparam Compare Nothrow strict-weak-order comparator.
 *
 * Insertion and erasure move the affected suffix in both sequences. Keys are
 * exposed read-only, while mapped values can be viewed or modified without
 * exposing operations that could desynchronize the two sequences. Iterators are
 * invalidated by any operation that changes the map's size or reallocates storage.
 * `operator[]` is intentionally omitted; use `at`, `find`, or `try_emplace` to
 * make lookup and insertion explicit.
 */
template<typename Key, typename T, typename Compare = ::std::less<>>
class FlatMap {
public:
    using key_type = Key;
    using mapped_type = T;
    using key_compare = Compare;
    using value_type = ::std::pair<Key const, T>;
    using size_type = ::std::size_t;
    using difference_type = ::std::ptrdiff_t;
    using key_container_type = ::pltxt2htm::container::Vector<key_type>;
    using mapped_container_type = ::pltxt2htm::container::Vector<mapped_type>;

    template<bool is_const>
    class BasicIterator {
        using mapped_pointer = ::std::conditional_t<is_const, mapped_type const*, mapped_type*>;

    public:
        using iterator_concept = ::std::random_access_iterator_tag;
        using iterator_category = ::std::random_access_iterator_tag;
        using value_type = ::std::pair<Key const, T>;
        using difference_type = ::std::ptrdiff_t;
        using reference = ::std::pair<Key const&, ::std::conditional_t<is_const, T const&, T&>>;
        using rvalue_reference = ::std::pair<Key const&, ::std::conditional_t<is_const, T const&, T&&>>;

        struct ArrowProxy {
            reference value;

            [[nodiscard]]
            constexpr auto operator->(this ArrowProxy const& self) noexcept -> reference const* {
                return ::std::addressof(self.value);
            }
        };

        using pointer = ArrowProxy;

    private:
        Key const* key_begin{};
        mapped_pointer mapped_begin{};
        difference_type position{};

        constexpr BasicIterator(Key const* keys, mapped_pointer mapped, difference_type index) noexcept
            : key_begin{keys},
              mapped_begin{mapped},
              position{index} {
        }

        friend class FlatMap;
        template<bool>
        friend class BasicIterator;

    public:
        constexpr BasicIterator() noexcept = default;

        template<bool other_const>
        constexpr BasicIterator(BasicIterator<other_const> const& other) noexcept
            requires (is_const && !other_const)

            : key_begin{other.key_begin},
              mapped_begin{other.mapped_begin},
              position{other.position} {
        }

        [[nodiscard]]
        constexpr auto operator*(this BasicIterator const& self) noexcept -> reference {
            return {self.key_begin[self.position], self.mapped_begin[self.position]};
        }

        [[nodiscard]]
        friend constexpr auto iter_move(BasicIterator const& self) noexcept -> rvalue_reference {
            if constexpr (is_const) {
                return *self;
            }
            else {
                return {self.key_begin[self.position], ::std::move(self.mapped_begin[self.position])};
            }
        }

        [[nodiscard]]
        constexpr auto operator->(this BasicIterator const& self) noexcept -> ArrowProxy {
            return {*self};
        }

        [[nodiscard]]
        constexpr auto operator[](this BasicIterator const& self, difference_type offset) noexcept -> reference {
            return *(self + offset);
        }

        constexpr auto operator++(this BasicIterator& self) noexcept -> BasicIterator& {
            ++self.position;
            return self;
        }

        constexpr auto operator++(this BasicIterator& self, int) noexcept -> BasicIterator {
            BasicIterator result{self};
            ++self.position;
            return result;
        }

        constexpr auto operator--(this BasicIterator& self) noexcept -> BasicIterator& {
            --self.position;
            return self;
        }

        constexpr auto operator--(this BasicIterator& self, int) noexcept -> BasicIterator {
            BasicIterator result{self};
            --self.position;
            return result;
        }

        constexpr auto operator+=(this BasicIterator& self, difference_type offset) noexcept -> BasicIterator& {
            self.position += offset;
            return self;
        }

        constexpr auto operator-=(this BasicIterator& self, difference_type offset) noexcept -> BasicIterator& {
            self.position -= offset;
            return self;
        }

        [[nodiscard]]
        friend constexpr auto operator+(BasicIterator iterator, difference_type offset) noexcept -> BasicIterator {
            iterator += offset;
            return iterator;
        }

        [[nodiscard]]
        friend constexpr auto operator+(difference_type offset, BasicIterator iterator) noexcept -> BasicIterator {
            iterator += offset;
            return iterator;
        }

        [[nodiscard]]
        friend constexpr auto operator-(BasicIterator iterator, difference_type offset) noexcept -> BasicIterator {
            iterator -= offset;
            return iterator;
        }

        template<bool other_const>
        [[nodiscard]]
        constexpr auto operator-(this BasicIterator const& self, BasicIterator<other_const> const& other) noexcept
            -> difference_type {
            return self.position - other.position;
        }

        template<bool other_const>
        [[nodiscard]]
        constexpr auto operator==(this BasicIterator const& self, BasicIterator<other_const> const& other) noexcept
            -> bool {
            return self.key_begin == other.key_begin && self.mapped_begin == other.mapped_begin &&
                   self.position == other.position;
        }

        template<bool other_const>
        [[nodiscard]]
        constexpr auto operator<=>(this BasicIterator const& self, BasicIterator<other_const> const& other) noexcept
            -> ::std::strong_ordering {
            return self.position <=> other.position;
        }
    };

    using iterator = BasicIterator<false>;
    using const_iterator = BasicIterator<true>;
    using reverse_iterator = ::std::reverse_iterator<iterator>;
    using const_reverse_iterator = ::std::reverse_iterator<const_iterator>;
    using reference = typename iterator::reference;
    using const_reference = typename const_iterator::reference;

    class value_compare {
        key_compare compare;

        friend class FlatMap;

        constexpr explicit value_compare(key_compare const& compare_) noexcept
            requires ::std::is_nothrow_copy_constructible_v<key_compare>
            : compare(compare_) {
        }

    public:
        template<typename Left, typename Right>
        [[nodiscard]]
        constexpr auto operator()(this value_compare const& self, Left const& left, Right const& right) noexcept -> bool
            requires requires(key_compare const& comparator) {
                {
                    static_cast<bool>(
                        comparator(static_cast<key_type const&>(left.first), static_cast<key_type const&>(right.first)))
                } noexcept -> ::std::same_as<bool>;
            }
        {
            return static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                static_cast<key_type const&>(left.first), static_cast<key_type const&>(right.first)));
        }
    };

private:
    key_container_type keys_storage{};
    mapped_container_type mapped_storage{};
#if __has_cpp_attribute(msvc::no_unique_address)
    [[msvc::no_unique_address]]
#else
    [[no_unique_address]]
#endif
    key_compare compare;

    template<typename Query>
    [[nodiscard]]
    constexpr auto lower_bound_index(this FlatMap const& self, Query const& key) noexcept -> size_type
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
        }
    {
        size_type first{};
        size_type count{self.size()};
        while (count != 0) {
            size_type const step{count / 2};
            size_type const middle{first + step};
            if (static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                    static_cast<key_type const&>(self.keys_storage[middle]), key))) {
                first = middle + 1;
                count -= step + 1;
            }
            else {
                count = step;
            }
        }
        return first;
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto upper_bound_index(this FlatMap const& self, Query const& key) noexcept -> size_type
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        size_type first{};
        size_type count{self.size()};
        while (count != 0) {
            size_type const step{count / 2};
            size_type const middle{first + step};
            if (!static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                    key, static_cast<key_type const&>(self.keys_storage[middle])))) {
                first = middle + 1;
                count -= step + 1;
            }
            else {
                count = step;
            }
        }
        return first;
    }

    [[nodiscard]]
    constexpr auto iterator_at(this FlatMap& self, size_type index) noexcept -> iterator {
        return iterator{self.keys_storage.data(), self.mapped_storage.data(), static_cast<difference_type>(index)};
    }

    [[nodiscard]]
    constexpr auto iterator_at(this FlatMap const& self, size_type index) noexcept -> const_iterator {
        return const_iterator{self.keys_storage.data(), self.mapped_storage.data(),
                              static_cast<difference_type>(index)};
    }

    constexpr void insert_new(this FlatMap& self, size_type index, key_type&& key, mapped_type&& mapped) noexcept
        requires (::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>);

public:
    constexpr FlatMap() noexcept
        requires ::std::is_nothrow_default_constructible_v<key_compare>
    = default;

    constexpr FlatMap(FlatMap const&) noexcept
        requires (::std::is_nothrow_copy_constructible_v<key_compare> &&
                  ::std::is_nothrow_copy_constructible_v<key_type> && ::std::is_nothrow_destructible_v<key_type> &&
                  ::std::is_nothrow_copy_constructible_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>)
    = default;
    constexpr FlatMap(FlatMap&&) noexcept(::std::is_nothrow_move_constructible_v<key_compare>) = default;

    constexpr explicit FlatMap(key_compare compare_) noexcept
        requires ::std::is_nothrow_move_constructible_v<key_compare>
        : compare(::std::move(compare_)) {
    }

    constexpr auto operator=(this FlatMap& self, FlatMap const& other) noexcept -> FlatMap&
        requires (::std::is_nothrow_copy_assignable_v<key_compare> &&
                  ::std::is_nothrow_copy_constructible_v<key_type> &&
                  ::std::is_nothrow_copy_constructible_v<mapped_type> && ::std::is_nothrow_destructible_v<key_type> &&
                  ::std::is_nothrow_destructible_v<mapped_type>)
    {
        if (::std::addressof(self) == ::std::addressof(other)) {
            return self;
        }
        self.keys_storage = other.keys_storage;
        self.mapped_storage = other.mapped_storage;
        self.compare = other.compare;
        return self;
    }

    constexpr auto operator=(this FlatMap& self, FlatMap&& other) noexcept -> FlatMap&
        requires requires(key_compare& left, key_compare& right) {
            { ::std::ranges::swap(left, right) } noexcept;
        }
    {
        if (::std::addressof(self) == ::std::addressof(other)) {
            return self;
        }
        self.keys_storage.swap(other.keys_storage);
        self.mapped_storage.swap(other.mapped_storage);
        ::std::ranges::swap(self.compare, other.compare);
        return self;
    }

    constexpr FlatMap(::std::initializer_list<::std::pair<key_type, mapped_type>> values) noexcept
        requires (::std::is_nothrow_default_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_copy_constructible_v<key_type> &&
                  ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
                  ::std::is_nothrow_copy_constructible_v<mapped_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
        : FlatMap{values, key_compare{}} {
    }

    constexpr FlatMap(::std::initializer_list<::std::pair<key_type, mapped_type>> values, key_compare compare_) noexcept
        requires (::std::is_nothrow_move_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_copy_constructible_v<key_type> &&
                  ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
                  ::std::is_nothrow_copy_constructible_v<mapped_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
        : compare(::std::move(compare_)) {
        for (auto const& value : values) {
            [[maybe_unused]] auto const result{this->try_emplace(value.first, value.second)};
        }
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr FlatMap(InputIterator first, Sentinel last) noexcept
        requires (
            ::std::is_nothrow_default_constructible_v<key_compare> &&
            ::std::is_nothrow_move_constructible_v<key_compare> &&
            ::std::is_nothrow_move_constructible_v<InputIterator> && ::std::is_nothrow_move_constructible_v<Sentinel> &&
            ::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
            ::std::is_nothrow_constructible_v<key_type, decltype(((*::std::declval<InputIterator&>()).first))> &&
            ::std::is_nothrow_constructible_v<mapped_type, decltype(((*::std::declval<InputIterator&>()).second))> &&
            ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
            ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
            ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
            requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
            })
        : FlatMap{::std::move(first), ::std::move(last), key_compare{}} {
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr FlatMap(InputIterator first, Sentinel last, key_compare compare_) noexcept
        requires (
            ::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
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
            [[maybe_unused]] auto const result{this->try_emplace(::std::move(key), ::std::move(mapped))};
        }
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr FlatMap(sorted_unique_t, InputIterator first, Sentinel last) noexcept
        requires (
            ::std::is_nothrow_default_constructible_v<key_compare> &&
            ::std::is_nothrow_move_constructible_v<key_compare> &&
            ::std::is_nothrow_move_constructible_v<InputIterator> && ::std::is_nothrow_move_constructible_v<Sentinel> &&
            ::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
            ::std::is_nothrow_constructible_v<key_type, decltype(((*::std::declval<InputIterator&>()).first))> &&
            ::std::is_nothrow_constructible_v<mapped_type, decltype(((*::std::declval<InputIterator&>()).second))> &&
            ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
            ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
            ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
            requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
            })
        : FlatMap{sorted_unique, ::std::move(first), ::std::move(last), key_compare{}} {
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr FlatMap(sorted_unique_t, InputIterator first, Sentinel last, key_compare compare_) noexcept
        requires (
            ::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
            ::std::is_nothrow_constructible_v<key_type, decltype(((*::std::declval<InputIterator&>()).first))> &&
            ::std::is_nothrow_constructible_v<mapped_type, decltype(((*::std::declval<InputIterator&>()).second))> &&
            ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
            ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
            ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
            ::std::is_nothrow_move_constructible_v<key_compare> &&
            requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
            });

    [[nodiscard]]
    constexpr auto key_comp(this FlatMap const& self) noexcept -> key_compare
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
    {
        return key_compare(self.compare);
    }

    [[nodiscard]]
    constexpr auto value_comp(this FlatMap const& self) noexcept -> value_compare
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
    {
        return value_compare{self.compare};
    }

    [[nodiscard]]
    constexpr auto begin(this FlatMap& self) noexcept -> iterator {
        return self.iterator_at(0);
    }

    [[nodiscard]]
    constexpr auto begin(this FlatMap const& self) noexcept -> const_iterator {
        return self.iterator_at(0);
    }

    [[nodiscard]]
    constexpr auto cbegin(this FlatMap const& self) noexcept -> const_iterator {
        return self.begin();
    }

    [[nodiscard]]
    constexpr auto end(this FlatMap& self) noexcept -> iterator {
        return self.iterator_at(self.size());
    }

    [[nodiscard]]
    constexpr auto end(this FlatMap const& self) noexcept -> const_iterator {
        return self.iterator_at(self.size());
    }

    [[nodiscard]]
    constexpr auto cend(this FlatMap const& self) noexcept -> const_iterator {
        return self.end();
    }

    [[nodiscard]]
    constexpr auto rbegin(this FlatMap& self) noexcept -> reverse_iterator {
        return reverse_iterator{self.end()};
    }

    [[nodiscard]]
    constexpr auto rbegin(this FlatMap const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.end()};
    }

    [[nodiscard]]
    constexpr auto crbegin(this FlatMap const& self) noexcept -> const_reverse_iterator {
        return self.rbegin();
    }

    [[nodiscard]]
    constexpr auto rend(this FlatMap& self) noexcept -> reverse_iterator {
        return reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto rend(this FlatMap const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto crend(this FlatMap const& self) noexcept -> const_reverse_iterator {
        return self.rend();
    }

    [[nodiscard]]
    constexpr auto is_empty(this FlatMap const& self) noexcept -> bool {
        return self.keys_storage.is_empty();
    }

    /**
     * @brief Tests whether the map has no elements, for downstream users only.
     */
#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this FlatMap const&) noexcept -> bool = delete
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
    constexpr auto empty(this FlatMap const& self) noexcept -> bool {
        return self.is_empty();
    }
#endif

    [[nodiscard]]
    constexpr auto size(this FlatMap const& self) noexcept -> size_type {
        return self.keys_storage.size();
    }

    [[nodiscard]]
    constexpr auto capacity(this FlatMap const& self) noexcept -> size_type {
        return ::std::min(self.keys_storage.capacity(), self.mapped_storage.capacity());
    }

    [[nodiscard]]
    static constexpr auto max_size() noexcept -> size_type {
        constexpr size_type const difference_limit{
            static_cast<size_type>(::std::numeric_limits<difference_type>::max())};
        return ::std::min({key_container_type::max_size(), mapped_container_type::max_size(), difference_limit});
    }

    constexpr void reserve(this FlatMap& self, size_type requested_capacity) noexcept
        requires (::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_destructible_v<key_type> &&
                  ::std::is_nothrow_move_constructible_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>)
    {
        self.keys_storage.reserve(requested_capacity);
        self.mapped_storage.reserve(requested_capacity);
    }

    constexpr void clear(this FlatMap& self) noexcept
        requires (::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_destructible_v<mapped_type>)
    {
        self.keys_storage.clear();
        self.mapped_storage.clear();
    }

    [[nodiscard]]
    constexpr auto keys(this FlatMap const& self) noexcept -> Span<key_type const> {
        return {self.keys_storage.data(), self.size()};
    }

    [[nodiscard]]
    constexpr auto values(this FlatMap& self) noexcept -> Span<mapped_type> {
        return {self.mapped_storage.data(), self.size()};
    }

    [[nodiscard]]
    constexpr auto values(this FlatMap const& self) noexcept -> Span<mapped_type const> {
        return {self.mapped_storage.data(), self.size()};
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto lower_bound(this FlatMap& self, Query const& key) noexcept -> iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return self.iterator_at(self.lower_bound_index(key));
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto lower_bound(this FlatMap const& self, Query const& key) noexcept -> const_iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return self.iterator_at(self.lower_bound_index(key));
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto upper_bound(this FlatMap& self, Query const& key) noexcept -> iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return self.iterator_at(self.upper_bound_index(key));
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto upper_bound(this FlatMap const& self, Query const& key) noexcept -> const_iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return self.iterator_at(self.upper_bound_index(key));
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto equal_range(this FlatMap& self, Query const& key) noexcept -> ::std::pair<iterator, iterator>
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return {self.lower_bound(key), self.upper_bound(key)};
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto equal_range(this FlatMap const& self, Query const& key) noexcept
        -> ::std::pair<const_iterator, const_iterator>
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return {self.lower_bound(key), self.upper_bound(key)};
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto find(this FlatMap& self, Query const& key) noexcept -> iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        size_type const index{self.lower_bound_index(key)};
        if (index == self.size() || static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                                        key, static_cast<key_type const&>(self.keys_storage[index])))) {
            return self.end();
        }
        return self.iterator_at(index);
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto find(this FlatMap const& self, Query const& key) noexcept -> const_iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        size_type const index{self.lower_bound_index(key)};
        if (index == self.size() || static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                                        key, static_cast<key_type const&>(self.keys_storage[index])))) {
            return self.end();
        }
        return self.iterator_at(index);
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto contains(this FlatMap const& self, Query const& key) noexcept -> bool
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return self.find(key) != self.end();
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto count(this FlatMap const& self, Query const& key) noexcept -> size_type
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return static_cast<size_type>(self.contains(key));
    }

    [[nodiscard]]
    constexpr auto at(this FlatMap& self, key_type const& key) noexcept -> mapped_type&
        requires requires(key_compare const& comparator, key_type const& left, key_type const& right) {
            { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
        };

    [[nodiscard]]
    constexpr auto at(this FlatMap const& self, key_type const& key) noexcept -> mapped_type const&
        requires requires(key_compare const& comparator, key_type const& left, key_type const& right) {
            { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
        };

    template<typename... Args>
    [[nodiscard]]
    constexpr auto try_emplace(this FlatMap& self, key_type const& key, Args&&... args) noexcept
        -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_constructible_v<key_type, key_type const&> &&
                  ::std::is_nothrow_constructible_v<mapped_type, Args...> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        return self.try_emplace_impl(key, ::std::forward<Args>(args)...);
    }

    template<typename... Args>
    [[nodiscard]]
    constexpr auto try_emplace(this FlatMap& self, key_type&& key, Args&&... args) noexcept
        -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_constructible_v<key_type, key_type&&> &&
                  ::std::is_nothrow_constructible_v<mapped_type, Args...> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        return self.try_emplace_impl(::std::move(key), ::std::forward<Args>(args)...);
    }

    template<typename MappedArg>
    [[nodiscard]]
    constexpr auto insert_or_assign(this FlatMap& self, key_type const& key, MappedArg&& value) noexcept
        -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_constructible_v<mapped_type, MappedArg&&> &&
                  ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
                  ::std::is_nothrow_copy_constructible_v<key_type> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        return self.insert_or_assign_impl(key, ::std::forward<MappedArg>(value));
    }

    template<typename MappedArg>
    [[nodiscard]]
    constexpr auto insert_or_assign(this FlatMap& self, key_type&& key, MappedArg&& value) noexcept
        -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_constructible_v<mapped_type, MappedArg&&> &&
                  ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        return self.insert_or_assign_impl(::std::move(key), ::std::forward<MappedArg>(value));
    }

    template<typename KeyArg, typename... Args>
    [[nodiscard]]
    constexpr auto emplace(this FlatMap& self, KeyArg&& key, Args&&... args) noexcept -> ::std::pair<iterator, bool>
        requires requires(FlatMap& self, KeyArg&& key, Args&&... args) {
            { self.try_emplace(::std::forward<KeyArg>(key), ::std::forward<Args>(args)...) } noexcept;
        }
    {
        return self.try_emplace(::std::forward<KeyArg>(key), ::std::forward<Args>(args)...);
    }

    template<typename Pair>
    [[nodiscard]]
    constexpr auto insert(this FlatMap& self, Pair&& value) noexcept -> ::std::pair<iterator, bool>
        requires requires {
            { self.try_emplace(::std::forward<Pair>(value).first, ::std::forward<Pair>(value).second) } noexcept;
        }
    {
        return self.try_emplace(::std::forward<Pair>(value).first, ::std::forward<Pair>(value).second);
    }

    [[nodiscard]]
    constexpr auto insert(this FlatMap& self, value_type&& value) noexcept -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_copy_constructible_v<key_type> &&
                  ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        return self.try_emplace(value.first, ::std::move(value.second));
    }

    /**
     * @brief Inserts elements from a range of pair-like values; existing keys keep their mapped values.
     * @pre The source range must not refer to elements of this map.
     */
    template<::std::ranges::input_range Range>
    constexpr void insert_range(this FlatMap& self, Range&& range) noexcept
        requires (
            ::pltxt2htm::details::nothrow_range_access<Range> &&
            ::pltxt2htm::details::nothrow_input_range<::std::ranges::iterator_t<Range>,
                                                      ::std::ranges::sentinel_t<Range>> &&
            ::std::is_nothrow_constructible_v<key_type,
                                              decltype((::std::forward<::std::ranges::range_reference_t<Range>>(
                                                            ::std::declval<::std::ranges::range_reference_t<Range>>())
                                                            .first))> &&
            ::std::is_nothrow_constructible_v<mapped_type,
                                              decltype((::std::forward<::std::ranges::range_reference_t<Range>>(
                                                            ::std::declval<::std::ranges::range_reference_t<Range>>())
                                                            .second))> &&
            ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
            ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
            ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
            requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
            })
    {
        auto first = ::std::ranges::begin(range);
        auto last = ::std::ranges::end(range);
        for (; first != last; ++first) {
            auto&& entry = *first;
            key_type key(::std::forward<decltype(entry)>(entry).first);
            mapped_type mapped(::std::forward<decltype(entry)>(entry).second);
            [[maybe_unused]] auto const result{self.try_emplace(::std::move(key), ::std::move(mapped))};
        }
    }

    constexpr auto erase(this FlatMap& self, const_iterator position) noexcept -> iterator
        requires (::std::is_nothrow_move_assignable_v<key_type> && ::std::is_nothrow_destructible_v<key_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>);

    constexpr auto erase(this FlatMap& self, const_iterator first, const_iterator last) noexcept -> iterator
        requires (::std::is_nothrow_move_assignable_v<key_type> && ::std::is_nothrow_destructible_v<key_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>);

    template<typename Query>
    constexpr auto erase(this FlatMap& self, Query const& key) noexcept -> size_type
        requires (!::std::same_as<::std::remove_cvref_t<Query>, const_iterator> &&
                  !::std::same_as<::std::remove_cvref_t<Query>, iterator> &&
                  ::std::is_nothrow_move_assignable_v<key_type> && ::std::is_nothrow_destructible_v<key_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type> &&
                  requires(key_compare const& comparator, key_type const& element, Query const& query) {
                      { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
                      { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        auto const index{self.lower_bound_index(key)};
        if (index == self.size() || static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                                        key, static_cast<key_type const&>(self.keys_storage[index])))) {
            return 0;
        }
        self.erase(self.cbegin() + static_cast<difference_type>(index));
        return 1;
    }

    constexpr void swap(this FlatMap& self, FlatMap& other) noexcept
        requires requires(key_compare& left, key_compare& right) {
            { ::std::ranges::swap(left, right) } noexcept;
        }
    {
        self.keys_storage.swap(other.keys_storage);
        self.mapped_storage.swap(other.mapped_storage);
        ::std::ranges::swap(self.compare, other.compare);
    }

private:
    template<typename KeyArg, typename... Args>
    constexpr auto try_emplace_impl(this FlatMap& self, KeyArg&& key, Args&&... args) noexcept
        -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_constructible_v<key_type, KeyArg&&> &&
                  ::std::is_nothrow_constructible_v<mapped_type, Args...> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>)
    {
        size_type const index{self.lower_bound_index(key)};
        if (index != self.size() &&
            !static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                static_cast<key_type const&>(key), static_cast<key_type const&>(self.keys_storage[index])))) {
            return {self.iterator_at(index), false};
        }
        key_type stored_key(::std::forward<KeyArg>(key));
        mapped_type stored_mapped(::std::forward<Args>(args)...);
        self.insert_new(index, ::std::move(stored_key), ::std::move(stored_mapped));
        return {self.iterator_at(index), true};
    }

    template<typename KeyArg, typename MappedArg>
    constexpr auto insert_or_assign_impl(this FlatMap& self, KeyArg&& key, MappedArg&& mapped) noexcept
        -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_constructible_v<key_type, KeyArg&&> &&
                  ::std::is_nothrow_constructible_v<mapped_type, MappedArg&&> &&
                  ::std::is_nothrow_move_constructible_v<key_type> && ::std::is_nothrow_move_assignable_v<key_type> &&
                  ::std::is_nothrow_destructible_v<key_type> && ::std::is_nothrow_move_constructible_v<mapped_type> &&
                  ::std::is_nothrow_move_assignable_v<mapped_type> && ::std::is_nothrow_destructible_v<mapped_type>)
    {
        size_type const index{self.lower_bound_index(key)};
        if (index != self.size() &&
            !static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                static_cast<key_type const&>(key), static_cast<key_type const&>(self.keys_storage[index])))) {
            mapped_type new_mapped(::std::forward<MappedArg>(mapped));
            self.mapped_storage[index] = ::std::move(new_mapped);
            return {self.iterator_at(index), false};
        }
        key_type stored_key(::std::forward<KeyArg>(key));
        mapped_type stored_mapped(::std::forward<MappedArg>(mapped));
        self.insert_new(index, ::std::move(stored_key), ::std::move(stored_mapped));
        return {self.iterator_at(index), true};
    }
};

template<typename Key, typename T, typename Compare>
constexpr void swap(FlatMap<Key, T, Compare>& left,
                    FlatMap<Key, T, Compare>& right) noexcept(noexcept(left.swap(right)))
    requires requires {
        { left.swap(right) } noexcept;
    }
{
    left.swap(right);
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_macro_hygiene.hh"
