/**
 * @file flat_set_decl.hh
 * @brief Declarations for container::FlatSet.
 */

#pragma once

#include <algorithm>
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
#include "../vector.hh"
#include "../../details/concepts.hh"
#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::container {

/**
 * @brief A sorted, unique set backed by contiguous storage.
 * @tparam Key Key type.
 * @tparam Compare Nothrow strict-weak-order comparator.
 *
 * Insertion and erasure move the affected suffix. Iterators are invalidated by
 * any operation that changes the set's size or reallocates its storage.
 */
template<typename Key, typename Compare = ::std::less<>>
class FlatSet {
public:
    using key_type = Key;
    using value_type = Key;
    using key_compare = Compare;
    using value_compare = Compare;
    using size_type = ::std::size_t;
    using difference_type = ::std::ptrdiff_t;
    using reference = value_type const&;
    using const_reference = value_type const&;
    using pointer = value_type const*;
    using const_pointer = value_type const*;
    using iterator = const_pointer;
    using const_iterator = const_pointer;
    using reverse_iterator = ::std::reverse_iterator<iterator>;
    using const_reverse_iterator = ::std::reverse_iterator<const_iterator>;

private:
    using storage_type = ::pltxt2htm::container::Vector<value_type>;

    storage_type elements{};
#if __has_cpp_attribute(msvc::no_unique_address)
    [[msvc::no_unique_address]]
#else
    [[no_unique_address]]
#endif
    key_compare compare;

    template<typename Query>
    [[nodiscard]]
    constexpr auto lower_bound_index(this FlatSet const& self, Query const& key) noexcept -> size_type
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
        }
    {
        size_type first{};
        size_type count{self.elements.size()};
        while (count != 0) {
            size_type const step{count / 2};
            size_type const middle{first + step};
            if (static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                    static_cast<key_type const&>(self.elements[middle]), key))) {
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
    constexpr auto upper_bound_index(this FlatSet const& self, Query const& key) noexcept -> size_type
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        size_type first{};
        size_type count{self.elements.size()};
        while (count != 0) {
            size_type const step{count / 2};
            size_type const middle{first + step};
            if (!static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                    key, static_cast<key_type const&>(self.elements[middle])))) {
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
    constexpr auto iterator_at(this FlatSet const& self, size_type index) noexcept -> const_iterator {
        if (self.elements.data() == nullptr) {
            return nullptr;
        }
        return self.elements.data() + index;
    }

    constexpr void insert_new(this FlatSet& self, size_type index, value_type&& value) noexcept
        requires (::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type>);

public:
    constexpr FlatSet() noexcept
        requires ::std::is_nothrow_default_constructible_v<key_compare>
    = default;

    constexpr FlatSet(FlatSet const&) noexcept
        requires (::std::is_nothrow_copy_constructible_v<key_compare> &&
                  ::std::is_nothrow_copy_constructible_v<value_type> && ::std::is_nothrow_destructible_v<value_type>)
    = default;
    constexpr FlatSet(FlatSet&&) noexcept(::std::is_nothrow_move_constructible_v<key_compare>) = default;

    constexpr explicit FlatSet(key_compare compare_) noexcept
        requires ::std::is_nothrow_move_constructible_v<key_compare>
        : compare(::std::move(compare_)) {
    }

    constexpr auto operator=(this FlatSet& self, FlatSet const& other) noexcept -> FlatSet&
        requires (::std::is_nothrow_copy_constructible_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  ::std::is_nothrow_copy_assignable_v<key_compare>)
    {
        if (::std::addressof(self) == ::std::addressof(other)) {
            return self;
        }
        self.elements = other.elements;
        self.compare = other.compare;
        return self;
    }

    constexpr auto operator=(this FlatSet& self, FlatSet&& other) noexcept -> FlatSet&
        requires requires(key_compare& left, key_compare& right) {
            { ::std::ranges::swap(left, right) } noexcept;
        }
    {
        if (::std::addressof(self) == ::std::addressof(other)) {
            return self;
        }
        self.elements.swap(other.elements);
        ::std::ranges::swap(self.compare, other.compare);
        return self;
    }

    constexpr FlatSet(::std::initializer_list<value_type> values) noexcept
        requires (::std::is_nothrow_default_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<key_compare> &&
                  ::std::is_nothrow_copy_constructible_v<value_type> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
        : FlatSet{values, key_compare{}} {
    }

    constexpr FlatSet(::std::initializer_list<value_type> values, key_compare compare_) noexcept
        requires (::std::is_nothrow_move_constructible_v<key_compare> &&
                  ::std::is_nothrow_copy_constructible_v<value_type> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
        : compare(::std::move(compare_)) {
        for (const_reference value : values) {
            [[maybe_unused]] auto const result{this->insert(value)};
        }
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr FlatSet(InputIterator first, Sentinel last) noexcept
        requires (::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
                  ::std::is_nothrow_constructible_v<value_type, ::std::iter_reference_t<InputIterator>> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  ::std::is_nothrow_default_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<InputIterator> &&
                  ::std::is_nothrow_move_constructible_v<Sentinel> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
        : FlatSet{::std::move(first), ::std::move(last), key_compare{}} {
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr FlatSet(InputIterator first, Sentinel last, key_compare compare_) noexcept
        requires (::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
                  ::std::is_nothrow_constructible_v<value_type, ::std::iter_reference_t<InputIterator>> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  ::std::is_nothrow_move_constructible_v<key_compare> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
        : compare(::std::move(compare_)) {
        for (; first != last; ++first) {
            value_type value(::std::forward<::std::iter_reference_t<InputIterator>>(*first));
            [[maybe_unused]] auto const result{insert(::std::move(value))};
        }
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr FlatSet(sorted_unique_t, InputIterator first, Sentinel last) noexcept
        requires (::std::is_nothrow_default_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<key_compare> &&
                  ::std::is_nothrow_move_constructible_v<InputIterator> &&
                  ::std::is_nothrow_move_constructible_v<Sentinel> &&
                  ::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
                  ::std::is_nothrow_constructible_v<value_type, ::std::iter_reference_t<InputIterator>> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
        : FlatSet{sorted_unique, ::std::move(first), ::std::move(last), key_compare{}} {
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
    constexpr FlatSet(sorted_unique_t, InputIterator first, Sentinel last, key_compare compare_) noexcept
        requires (::pltxt2htm::details::nothrow_input_range<InputIterator, Sentinel> &&
                  ::std::is_nothrow_constructible_v<value_type, ::std::iter_reference_t<InputIterator>> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  ::std::is_nothrow_move_constructible_v<key_compare> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  });

    [[nodiscard]]
    constexpr auto key_comp(this FlatSet const& self) noexcept -> key_compare
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
    {
        return key_compare(self.compare);
    }

    [[nodiscard]]
    constexpr auto value_comp(this FlatSet const& self) noexcept -> value_compare
        requires ::std::is_nothrow_copy_constructible_v<key_compare>
    {
        return value_compare(self.compare);
    }

    [[nodiscard]]
    constexpr auto begin(this FlatSet const& self) noexcept -> const_iterator {
        return self.elements.cbegin();
    }

    [[nodiscard]]
    constexpr auto cbegin(this FlatSet const& self) noexcept -> const_iterator {
        return self.begin();
    }

    [[nodiscard]]
    constexpr auto end(this FlatSet const& self) noexcept -> const_iterator {
        return self.elements.cend();
    }

    [[nodiscard]]
    constexpr auto cend(this FlatSet const& self) noexcept -> const_iterator {
        return self.end();
    }

    [[nodiscard]]
    constexpr auto rbegin(this FlatSet const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.end()};
    }

    [[nodiscard]]
    constexpr auto crbegin(this FlatSet const& self) noexcept -> const_reverse_iterator {
        return self.rbegin();
    }

    [[nodiscard]]
    constexpr auto rend(this FlatSet const& self) noexcept -> const_reverse_iterator {
        return const_reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto crend(this FlatSet const& self) noexcept -> const_reverse_iterator {
        return self.rend();
    }

    [[nodiscard]]
    constexpr auto is_empty(this FlatSet const& self) noexcept -> bool {
        return self.elements.is_empty();
    }

    /**
     * @brief Tests whether the set has no elements, for downstream users only.
     */
#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this FlatSet const&) noexcept -> bool = delete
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
    constexpr auto empty(this FlatSet const& self) noexcept -> bool {
        return self.is_empty();
    }
#endif

    [[nodiscard]]
    constexpr auto size(this FlatSet const& self) noexcept -> size_type {
        return self.elements.size();
    }

    [[nodiscard]]
    constexpr auto capacity(this FlatSet const& self) noexcept -> size_type {
        return self.elements.capacity();
    }

    [[nodiscard]]
    static constexpr auto max_size() noexcept -> size_type {
        constexpr size_type const difference_limit{
            static_cast<size_type>(::std::numeric_limits<difference_type>::max())};
        return ::std::min(storage_type::max_size(), difference_limit);
    }

    constexpr void reserve(this FlatSet& self, size_type requested_capacity) noexcept
        requires (::std::is_nothrow_move_constructible_v<value_type> && ::std::is_nothrow_destructible_v<value_type>)
    {
        self.elements.reserve(requested_capacity);
    }

    constexpr void clear(this FlatSet& self) noexcept
        requires ::std::is_nothrow_destructible_v<value_type>
    {
        self.elements.clear();
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto lower_bound(this FlatSet const& self, Query const& key) noexcept -> const_iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return self.iterator_at(self.lower_bound_index(key));
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto upper_bound(this FlatSet const& self, Query const& key) noexcept -> const_iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return self.iterator_at(self.upper_bound_index(key));
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto equal_range(this FlatSet const& self, Query const& key) noexcept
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
    constexpr auto find(this FlatSet const& self, Query const& key) noexcept -> const_iterator
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        size_type const index{self.lower_bound_index(key)};
        if (index == self.size() || static_cast<bool>(static_cast<key_compare const&>(self.compare)(
                                        key, static_cast<key_type const&>(self.elements[index])))) {
            return self.end();
        }
        return self.iterator_at(index);
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto contains(this FlatSet const& self, Query const& key) noexcept -> bool
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return self.find(key) != self.end();
    }

    template<typename Query>
    [[nodiscard]]
    constexpr auto count(this FlatSet const& self, Query const& key) noexcept -> size_type
        requires requires(key_compare const& comparator, key_type const& element, Query const& query) {
            { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
            { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
        }
    {
        return static_cast<size_type>(self.contains(key));
    }

    [[nodiscard]]
    constexpr auto insert(this FlatSet& self, const_reference value) noexcept -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_copy_constructible_v<value_type> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  });

    [[nodiscard]]
    constexpr auto insert(this FlatSet& self, value_type&& value) noexcept -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  });

    template<typename... Args>
    [[nodiscard]]
    constexpr auto emplace(this FlatSet& self, Args&&... args) noexcept -> ::std::pair<iterator, bool>
        requires (::std::is_nothrow_constructible_v<value_type, Args...> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  requires(key_compare const& comparator, key_type const& element, value_type const& key) {
                      { static_cast<bool>(comparator(element, key)) } noexcept -> ::std::same_as<bool>;
                      { static_cast<bool>(comparator(key, element)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        value_type value(::std::forward<Args>(args)...);
        return self.insert(::std::move(value));
    }

    /**
     * @brief Inserts each element from a range.
     * @pre The source range must not refer to elements of this set.
     */
    template<::std::ranges::input_range Range>
    constexpr void insert_range(this FlatSet& self, Range&& range) noexcept
        requires (::pltxt2htm::details::nothrow_range_access<Range> &&
                  ::pltxt2htm::details::nothrow_input_range<::std::ranges::iterator_t<Range>,
                                                            ::std::ranges::sentinel_t<Range>> &&
                  ::std::is_nothrow_constructible_v<value_type, ::std::ranges::range_reference_t<Range>> &&
                  ::std::is_nothrow_move_constructible_v<value_type> &&
                  ::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  requires(key_compare const& comparator, key_type const& left, key_type const& right) {
                      { static_cast<bool>(comparator(left, right)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        auto first = ::std::ranges::begin(range);
        auto last = ::std::ranges::end(range);
        for (; first != last; ++first) {
            auto&& value = *first;
            value_type inserted(::std::forward<decltype(value)>(value));
            [[maybe_unused]] auto const result{self.insert(::std::move(inserted))};
        }
    }

    constexpr auto erase(this FlatSet& self, const_iterator position) noexcept -> iterator
        requires (::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type>);

    constexpr auto erase(this FlatSet& self, const_iterator first, const_iterator last) noexcept -> iterator
        requires (::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type>);

    template<typename Query>
    constexpr auto erase(this FlatSet& self, Query const& key) noexcept -> size_type
        requires (::std::is_nothrow_move_assignable_v<value_type> && ::std::is_nothrow_destructible_v<value_type> &&
                  requires(key_compare const& comparator, key_type const& element, Query const& query) {
                      { static_cast<bool>(comparator(element, query)) } noexcept -> ::std::same_as<bool>;
                      { static_cast<bool>(comparator(query, element)) } noexcept -> ::std::same_as<bool>;
                  })
    {
        auto const position{self.find(key)};
        if (position == self.end()) {
            return 0;
        }
        self.erase(position);
        return 1;
    }

    constexpr void swap(this FlatSet& self, FlatSet& other) noexcept
        requires requires(key_compare& left, key_compare& right) {
            { ::std::ranges::swap(left, right) } noexcept;
        }
    {
        self.elements.swap(other.elements);
        ::std::ranges::swap(self.compare, other.compare);
    }
};

template<typename Key, typename Compare>
constexpr void swap(FlatSet<Key, Compare>& left, FlatSet<Key, Compare>& right) noexcept(noexcept(left.swap(right)))
    requires requires {
        { left.swap(right) } noexcept;
    }
{
    left.swap(right);
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_macro_hygiene.hh"
