/**
 * @file queue.hh
 * @brief First-in, first-out container adaptor for pltxt2htm.
 */

#pragma once

#include <concepts>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>

#include "deque.hh"
#include "../details/concepts.hh"

namespace pltxt2htm::container {

/**
 * @brief A first-in, first-out adaptor over a sequence container.
 * @tparam T Element type; must match Container::value_type.
 * @tparam Container Underlying container, Deque<T> by default.
 *
 * The underlying container supplies front(), back(), push_back(), emplace_back(),
 * pop_front(), and size(). Each operation preserves its exception specification
 * and constraints. Access and removal require a nonempty queue; the underlying
 * container enforces its own contract policy. Range insertion constructs from
 * the range's references, as in std::queue; use a move range to move elements.
 */
template<typename T, typename Container = Deque<T>>
class Queue {
    static_assert(::std::same_as<T, typename Container::value_type>,
                  "Queue element type must match its underlying container");

public:
    using container_type = Container;
    using value_type = typename container_type::value_type;
    using size_type = typename container_type::size_type;
    using reference = typename container_type::reference;
    using const_reference = typename container_type::const_reference;

protected:
    container_type c;

public:
    constexpr Queue() noexcept(::std::is_nothrow_default_constructible_v<container_type>)
        requires ::std::is_default_constructible_v<container_type>
        : c{} {
    }

    constexpr explicit Queue(container_type const& container) noexcept(
        ::std::is_nothrow_copy_constructible_v<container_type>)
        requires ::std::is_copy_constructible_v<container_type>
        : c(container) {
    }

    constexpr explicit Queue(container_type&& container) noexcept(
        ::std::is_nothrow_move_constructible_v<container_type>)
        requires ::std::is_move_constructible_v<container_type>
        : c(::std::move(container)) {
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
        requires ::std::is_constructible_v<container_type, InputIterator, Sentinel>
    constexpr Queue(InputIterator first,
                    Sentinel last) noexcept(::std::is_nothrow_constructible_v<container_type, InputIterator, Sentinel>)
        : c(::std::move(first), ::std::move(last)) {
    }

    template<::std::ranges::input_range Range>
        requires (::std::is_default_constructible_v<container_type> &&
                  requires(container_type& container) {
                      container.push_back(::std::declval<::std::ranges::range_reference_t<Range>>());
                  })
    constexpr Queue(::std::from_range_t,
                    Range&& range) noexcept(::std::is_nothrow_default_constructible_v<container_type> &&
                                            noexcept(::std::declval<Queue&>().push_range(::std::forward<Range>(range))))
        : c{} {
        this->push_range(::std::forward<Range>(range));
    }

    constexpr Queue(Queue const&) = default;
    constexpr Queue(Queue&&) = default;
    constexpr ~Queue() = default;

    constexpr auto operator=(this Queue&, Queue const&) -> Queue& = default;
    constexpr auto operator=(this Queue&, Queue&&) -> Queue& = default;

    [[nodiscard]]
    constexpr auto is_empty(this Queue const& self) noexcept(noexcept(self.c.size() == 0)) -> bool {
        return self.c.size() == 0;
    }

    /// @brief Tests whether the queue has no elements, for downstream users only.
#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this Queue const&) noexcept -> bool = delete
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
    constexpr auto empty(this Queue const& self) noexcept(noexcept(self.is_empty())) -> bool {
        return self.is_empty();
    }
#endif

    [[nodiscard]]
    constexpr auto size(this Queue const& self) noexcept(noexcept(self.c.size())) -> size_type {
        return self.c.size();
    }

    [[nodiscard]]
    constexpr auto front(this Queue& self) noexcept(noexcept(self.c.front())) -> reference {
        return self.c.front();
    }

    [[nodiscard]]
    constexpr auto front(this Queue const& self) noexcept(noexcept(self.c.front())) -> const_reference {
        return self.c.front();
    }

    [[nodiscard]]
    constexpr auto back(this Queue& self) noexcept(noexcept(self.c.back())) -> reference {
        return self.c.back();
    }

    [[nodiscard]]
    constexpr auto back(this Queue const& self) noexcept(noexcept(self.c.back())) -> const_reference {
        return self.c.back();
    }

    constexpr void push(this Queue& self, value_type const& value) noexcept(noexcept(self.c.push_back(value)))
        requires requires { self.c.push_back(value); }
    {
        self.c.push_back(value);
    }

    constexpr void push(this Queue& self, value_type&& value) noexcept(noexcept(self.c.push_back(::std::move(value))))
        requires requires { self.c.push_back(::std::move(value)); }
    {
        self.c.push_back(::std::move(value));
    }

    template<typename... Args>
    constexpr decltype(auto) emplace(this Queue& self, Args&&... args) noexcept(
        noexcept(self.c.emplace_back(::std::forward<Args>(args)...)))
        requires requires { self.c.emplace_back(::std::forward<Args>(args)...); }
    {
        return self.c.emplace_back(::std::forward<Args>(args)...);
    }

    /// @pre The source range must not reference elements in this queue.
    template<::std::ranges::input_range Range>
    constexpr void push_range(this Queue& self, Range&& range) noexcept(
        ::pltxt2htm::details::nothrow_range_access<Range> &&
        ::pltxt2htm::details::nothrow_input_range<::std::ranges::iterator_t<Range>, ::std::ranges::sentinel_t<Range>> &&
        noexcept(self.c.push_back(::std::declval<::std::ranges::range_reference_t<Range>>())))
        requires requires { self.c.push_back(::std::declval<::std::ranges::range_reference_t<Range>>()); }
    {
        auto first = ::std::ranges::begin(range);
        auto last = ::std::ranges::end(range);
        for (; first != last; ++first) {
            self.c.push_back(*first);
        }
    }

    constexpr void pop(this Queue& self) noexcept(noexcept(self.c.pop_front()))
        requires requires { self.c.pop_front(); }
    {
        self.c.pop_front();
    }

    constexpr void swap(this Queue& self, Queue& other) noexcept(noexcept(::std::ranges::swap(self.c, other.c)))
        requires ::std::swappable<container_type>
    {
        ::std::ranges::swap(self.c, other.c);
    }

    [[nodiscard]]
    constexpr auto operator==(this Queue const& self,
                              Queue const& other) noexcept(noexcept(static_cast<bool>(self.c == other.c))) -> bool
        requires requires { static_cast<bool>(self.c == other.c); }
    {
        return static_cast<bool>(self.c == other.c);
    }

    [[nodiscard]]
    constexpr auto operator<=>(this Queue const& self, Queue const& other) noexcept(noexcept(self.c <=> other.c))
        requires requires { self.c <=> other.c; }
    {
        return self.c <=> other.c;
    }
};

template<typename Container>
Queue(Container) -> Queue<typename Container::value_type, Container>;

template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
Queue(InputIterator, Sentinel) -> Queue<::std::iter_value_t<InputIterator>>;

template<::std::ranges::input_range Range>
Queue(::std::from_range_t, Range&&) -> Queue<::std::ranges::range_value_t<Range>>;

template<typename T, typename Container>
constexpr void swap(Queue<T, Container>& left, Queue<T, Container>& right) noexcept(noexcept(left.swap(right)))
    requires requires { left.swap(right); }
{
    left.swap(right);
}

} // namespace pltxt2htm::container
