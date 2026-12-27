/**
 * @file span_def.inc
 * @brief Out-of-line contract-checked definitions for container::Span.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container {

template<details::SpanExtent Extent>
constexpr details::SpanExtentStorage<Extent>::SpanExtentStorage(::std::size_t count) noexcept {
    pltxt2htm_assert(count == value, u8"Span size does not match its static extent");
}

template<typename T, details::SpanExtent Extent>
constexpr auto Span<T, Extent>::operator[](this Span const& self, size_type position) noexcept -> reference {
    pltxt2htm_assert(position < self.size(), u8"Index of Span out of bound");
    return self.data_pointer[position];
}

template<typename T, details::SpanExtent Extent>
constexpr auto Span<T, Extent>::front(this Span const& self) noexcept -> reference {
    pltxt2htm_assert(self.is_empty() == false, u8"front() called on an empty Span");
    return self.data_pointer[0];
}

template<typename T, details::SpanExtent Extent>
constexpr auto Span<T, Extent>::back(this Span const& self) noexcept -> reference {
    pltxt2htm_assert(self.is_empty() == false, u8"back() called on an empty Span");
    return self.data_pointer[self.size() - 1];
}

template<typename T, details::SpanExtent Extent>
constexpr auto Span<T, Extent>::subspan(this Span const& self, size_type position, Optional<size_type> count) noexcept
    -> Span<T> {
    pltxt2htm_assert(position <= self.size(), u8"Subview position of Span out of bound");

    size_type const remaining_size{self.size() - position};
    auto const length = count.value_or(remaining_size);
    pltxt2htm_assert(length <= remaining_size, u8"Subview size of Span out of bound");
    return Span<T>{self.data_pointer + position, length};
}

template<typename T, details::SpanExtent Extent>
template<::std::size_t Offset, details::SpanExtent Count>
constexpr auto Span<T, Extent>::subspan(this Span const& self) noexcept
    -> Span<T, details::subspan_extent(Extent, Offset, Count)> {
    constexpr auto max_size = Extent.value_or((::std::numeric_limits<size_type>::max)());
    static_assert(Offset <= max_size, "Span subview offset exceeds its static extent");
    static_assert(Count.value_or(0) <= max_size - Offset, "Span subview count exceeds its remaining extent");
    pltxt2htm_assert(Offset <= self.size(), u8"Subview position of Span out of bound");

    size_type const remaining_size{self.size() - Offset};
    auto const length = Count.value_or(remaining_size);
    pltxt2htm_assert(length <= remaining_size, u8"Subview size of Span out of bound");
    return Span<T, details::subspan_extent(Extent, Offset, Count)>{self.data_pointer + Offset, length};
}

template<typename T, details::SpanExtent Extent>
constexpr auto Span<T, Extent>::first(this Span const& self, size_type count) noexcept -> Span<T> {
    pltxt2htm_assert(count <= self.size(), u8"first() count exceeds Span size");
    return Span<T>{self.data_pointer, count};
}

template<typename T, details::SpanExtent Extent>
template<::std::size_t Count>
constexpr auto Span<T, Extent>::first(this Span const& self) noexcept -> Span<T, Count> {
    static_assert(!Extent.has_value() || Count <= Extent.value(), "Span first() count exceeds its static extent");
    pltxt2htm_assert(Count <= self.size(), u8"first() count exceeds Span size");
    return Span<T, Count>{self.data_pointer, Count};
}

template<typename T, details::SpanExtent Extent>
constexpr auto Span<T, Extent>::last(this Span const& self, size_type count) noexcept -> Span<T> {
    pltxt2htm_assert(count <= self.size(), u8"last() count exceeds Span size");
    return Span<T>{self.data_pointer + (self.size() - count), count};
}

template<typename T, details::SpanExtent Extent>
template<::std::size_t Count>
constexpr auto Span<T, Extent>::last(this Span const& self) noexcept -> Span<T, Count> {
    static_assert(!Extent.has_value() || Count <= Extent.value(), "Span last() count exceeds its static extent");
    pltxt2htm_assert(Count <= self.size(), u8"last() count exceeds Span size");
    return Span<T, Count>{self.data_pointer + (self.size() - Count), Count};
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_contracts.hh"
