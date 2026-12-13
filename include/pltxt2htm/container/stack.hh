/**
 * @file stack.hh
 * @brief Last-in, first-out container adaptor for pltxt2htm.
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
 * @brief A last-in, first-out adaptor over a sequence container.
 * @tparam T Element type; must match Container::value_type.
 * @tparam Container Underlying container, Deque<T> by default.
 *
 * The underlying container supplies back(), push_back(), emplace_back(),
 * pop_back(), and size(). Each operation preserves its exception specification
 * and constraints. Access and removal require a nonempty stack; the underlying
 * container enforces its own contract policy. Range insertion constructs from
 * the range's references, as in std::stack; use a move range to move elements.
 */
template<typename T, typename Container = Deque<T>>
class Stack {
    static_assert(::std::same_as<T, typename Container::value_type>,
                  "Stack element type must match its underlying container");

public:
    using container_type = Container;
    using value_type = typename container_type::value_type;
    using size_type = typename container_type::size_type;
    using reference = typename container_type::reference;
    using const_reference = typename container_type::const_reference;

protected:
    container_type c;

public:
    constexpr Stack() noexcept(::std::is_nothrow_default_constructible_v<container_type>)
        requires ::std::is_default_constructible_v<container_type>
        : c{} {
    }

    constexpr explicit Stack(container_type const& container) noexcept(
        ::std::is_nothrow_copy_constructible_v<container_type>)
        requires ::std::is_copy_constructible_v<container_type>
        : c(container) {
    }

    constexpr explicit Stack(container_type&& container) noexcept(
        ::std::is_nothrow_move_constructible_v<container_type>)
        requires ::std::is_move_constructible_v<container_type>
        : c(::std::move(container)) {
    }

    template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
        requires ::std::is_constructible_v<container_type, InputIterator, Sentinel>
    constexpr Stack(InputIterator first,
                    Sentinel last) noexcept(::std::is_nothrow_constructible_v<container_type, InputIterator, Sentinel>)
        : c(::std::move(first), ::std::move(last)) {
    }

    template<::std::ranges::input_range Range>
        requires (::std::is_default_constructible_v<container_type> &&
                  requires(container_type& container) {
                      container.push_back(::std::declval<::std::ranges::range_reference_t<Range>>());
                  })
    constexpr Stack(::std::from_range_t,
                    Range&& range) noexcept(::std::is_nothrow_default_constructible_v<container_type> &&
                                            noexcept(::std::declval<Stack&>().push_range(::std::forward<Range>(range))))
        : c{} {
        this->push_range(::std::forward<Range>(range));
    }

    constexpr Stack(Stack const&) = default;
    constexpr Stack(Stack&&) = default;
    constexpr ~Stack() = default;

    constexpr auto operator=(this Stack&, Stack const&) -> Stack& = default;
    constexpr auto operator=(this Stack&, Stack&&) -> Stack& = default;

    [[nodiscard]]
    constexpr auto is_empty(this Stack const& self) noexcept(noexcept(self.c.size() == 0)) -> bool {
        return self.c.size() == 0;
    }

    /// @brief Tests whether the stack has no elements, for downstream users only.
#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this Stack const&) noexcept -> bool = delete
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
    constexpr auto empty(this Stack const& self) noexcept(noexcept(self.is_empty())) -> bool {
        return self.is_empty();
    }
#endif

    [[nodiscard]]
    constexpr auto size(this Stack const& self) noexcept(noexcept(self.c.size())) -> size_type {
        return self.c.size();
    }

    [[nodiscard]]
    constexpr auto top(this Stack& self) noexcept(noexcept(self.c.back())) -> reference {
        return self.c.back();
    }

    [[nodiscard]]
    constexpr auto top(this Stack const& self) noexcept(noexcept(self.c.back())) -> const_reference {
        return self.c.back();
    }

    constexpr void push(this Stack& self, value_type const& value) noexcept(noexcept(self.c.push_back(value)))
        requires requires { self.c.push_back(value); }
    {
        self.c.push_back(value);
    }

    constexpr void push(this Stack& self, value_type&& value) noexcept(noexcept(self.c.push_back(::std::move(value))))
        requires requires { self.c.push_back(::std::move(value)); }
    {
        self.c.push_back(::std::move(value));
    }

    template<typename... Args>
    constexpr decltype(auto) emplace(this Stack& self, Args&&... args) noexcept(
        noexcept(self.c.emplace_back(::std::forward<Args>(args)...)))
        requires requires { self.c.emplace_back(::std::forward<Args>(args)...); }
    {
        return self.c.emplace_back(::std::forward<Args>(args)...);
    }

    /// @pre The source range must not reference elements in this stack.
    template<::std::ranges::input_range Range>
    constexpr void push_range(this Stack& self, Range&& range) noexcept(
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

    constexpr void pop(this Stack& self) noexcept(noexcept(self.c.pop_back()))
        requires requires { self.c.pop_back(); }
    {
        self.c.pop_back();
    }

    constexpr void swap(this Stack& self, Stack& other) noexcept(noexcept(::std::ranges::swap(self.c, other.c)))
        requires ::std::swappable<container_type>
    {
        ::std::ranges::swap(self.c, other.c);
    }

    [[nodiscard]]
    constexpr auto operator==(this Stack const& self,
                              Stack const& other) noexcept(noexcept(static_cast<bool>(self.c == other.c))) -> bool
        requires requires { static_cast<bool>(self.c == other.c); }
    {
        return static_cast<bool>(self.c == other.c);
    }

    [[nodiscard]]
    constexpr auto operator<=>(this Stack const& self, Stack const& other) noexcept(noexcept(self.c <=> other.c))
        requires requires { self.c <=> other.c; }
    {
        return self.c <=> other.c;
    }
};

template<typename Container>
Stack(Container) -> Stack<typename Container::value_type, Container>;

template<::std::input_iterator InputIterator, ::std::sentinel_for<InputIterator> Sentinel>
Stack(InputIterator, Sentinel) -> Stack<::std::iter_value_t<InputIterator>>;

template<::std::ranges::input_range Range>
Stack(::std::from_range_t, Range&&) -> Stack<::std::ranges::range_value_t<Range>>;

template<typename T, typename Container>
constexpr void swap(Stack<T, Container>& left, Stack<T, Container>& right) noexcept(noexcept(left.swap(right)))
    requires requires { left.swap(right); }
{
    left.swap(right);
}

} // namespace pltxt2htm::container
