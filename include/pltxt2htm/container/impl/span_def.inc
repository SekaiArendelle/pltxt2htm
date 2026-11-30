/**
 * @file span_def.inc
 * @brief Out-of-line contract-checked definitions for container::Span.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container {

template<::std::size_t Extent>
constexpr details::SpanExtentStorage<Extent>::SpanExtentStorage(::std::size_t count) noexcept {
    pltxt2htm_assert(count == Extent, u8"Span size does not match its static extent");
}

template<typename T, ::std::size_t Extent>
constexpr auto Span<T, Extent>::operator[](this Span const& self, size_type position) noexcept -> reference {
    pltxt2htm_assert(position < self.size(), u8"Index of Span out of bound");
    return self.data_pointer[position];
}

template<typename T, ::std::size_t Extent>
constexpr auto Span<T, Extent>::front(this Span const& self) noexcept -> reference {
    pltxt2htm_assert(self.is_empty() == false, u8"front() called on an empty Span");
    return self.data_pointer[0];
}

template<typename T, ::std::size_t Extent>
constexpr auto Span<T, Extent>::back(this Span const& self) noexcept -> reference {
    pltxt2htm_assert(self.is_empty() == false, u8"back() called on an empty Span");
    return self.data_pointer[self.size() - 1];
}

template<typename T, ::std::size_t Extent>
constexpr auto Span<T, Extent>::subspan(this Span const& self, size_type position, size_type count) noexcept
    -> Span<T, dynamic_extent> {
    pltxt2htm_assert(position <= self.size(), u8"Subview position of Span out of bound");

    size_type const remaining_size{self.size() - position};
    if (count == dynamic_extent) {
        count = remaining_size;
    }
    else {
        pltxt2htm_assert(count <= remaining_size, u8"Subview size of Span out of bound");
    }

    return Span<T, dynamic_extent>{self.data_pointer + position, count};
}

template<typename T, ::std::size_t Extent>
template<::std::size_t Offset, ::std::size_t Count>
constexpr auto Span<T, Extent>::subspan(this Span const& self) noexcept
    -> Span<T, Count != dynamic_extent ? Count : (Extent != dynamic_extent ? Extent - Offset : dynamic_extent)> {
    static_assert(Offset <= Extent, "Span subview offset exceeds its static extent");
    static_assert(Count == dynamic_extent || Count <= Extent - Offset,
                  "Span subview count exceeds its remaining static extent");
    pltxt2htm_assert(Offset <= self.size(), u8"Subview position of Span out of bound");

    size_type const remaining_size{self.size() - Offset};
    using Result =
        Span<T, Count != dynamic_extent ? Count : (Extent != dynamic_extent ? Extent - Offset : dynamic_extent)>;
    if constexpr (Count == dynamic_extent) {
        return Result{self.data_pointer + Offset, remaining_size};
    }
    else {
        pltxt2htm_assert(Count <= remaining_size, u8"Subview size of Span out of bound");
        return Result{self.data_pointer + Offset, Count};
    }
}

template<typename T, ::std::size_t Extent>
constexpr auto Span<T, Extent>::first(this Span const& self, size_type count) noexcept -> Span<T, dynamic_extent> {
    pltxt2htm_assert(count <= self.size(), u8"first() count exceeds Span size");
    return Span<T, dynamic_extent>{self.data_pointer, count};
}

template<typename T, ::std::size_t Extent>
template<::std::size_t Count>
constexpr auto Span<T, Extent>::first(this Span const& self) noexcept -> Span<T, Count> {
    static_assert(Count <= Extent, "Span first() count exceeds its static extent");
    pltxt2htm_assert(Count <= self.size(), u8"first() count exceeds Span size");
    return Span<T, Count>{self.data_pointer, Count};
}

template<typename T, ::std::size_t Extent>
constexpr auto Span<T, Extent>::last(this Span const& self, size_type count) noexcept -> Span<T, dynamic_extent> {
    pltxt2htm_assert(count <= self.size(), u8"last() count exceeds Span size");
    return Span<T, dynamic_extent>{self.data_pointer + (self.size() - count), count};
}

template<typename T, ::std::size_t Extent>
template<::std::size_t Count>
constexpr auto Span<T, Extent>::last(this Span const& self) noexcept -> Span<T, Count> {
    static_assert(Count <= Extent, "Span last() count exceeds its static extent");
    pltxt2htm_assert(Count <= self.size(), u8"last() count exceeds Span size");
    return Span<T, Count>{self.data_pointer + (self.size() - Count), Count};
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_contracts.hh"
