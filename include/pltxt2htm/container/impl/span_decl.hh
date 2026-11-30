/**
 * @file span_decl.hh
 * @brief Declarations for container::Span.
 * @details Members that directly use contract macros are declared here and
 *          defined in span_def.inc. Inline members that call them, including
 *          constructors validating static extents, also need span_def.inc;
 *          include container/span.hh for the complete API.
 */

#pragma once

#include <concepts>
#include <cstddef>
#include <iterator>
#include <limits>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

#include "array_decl.hh"
#include "../../details/concepts.hh"
#include "../../details/contracts.hh"

#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::container {

/**
 * @brief Extent value selecting a Span whose element count is known only at run time.
 */
inline constexpr ::std::size_t dynamic_extent = ::std::numeric_limits<::std::size_t>::max();

template<typename T, ::std::size_t Extent = dynamic_extent>
class Span;

namespace details {

template<typename T>
inline constexpr bool is_span_v = false;

template<typename T, ::std::size_t Extent>
inline constexpr bool is_span_v<Span<T, Extent>> = true;

template<::std::size_t Extent>
struct SpanExtentStorage {
    static constexpr ::std::size_t value{Extent};

    constexpr SpanExtentStorage() noexcept = default;

    constexpr explicit SpanExtentStorage(::std::size_t count) noexcept;
};

template<>
struct SpanExtentStorage<dynamic_extent> {
    ::std::size_t value{};

    constexpr SpanExtentStorage() noexcept = default;

    constexpr explicit SpanExtentStorage(::std::size_t count) noexcept
        : value{count} {
    }
};

} // namespace details

/**
 * @brief Tests whether a type is a container::Span specialization.
 */
template<typename T>
concept is_span = details::is_span_v<::std::remove_cvref_t<T>>;

/**
 * @brief A non-owning view over a contiguous sequence of objects.
 * @tparam T Element type; qualify it as `const` to model a read-only view.
 * @tparam Extent Number of elements, or dynamic_extent when the size is known only at run time.
 *
 * Static extents store only a pointer; dynamic extents also store a size.
 * Unlike the owning containers, const-qualifying a Span does not propagate to the
 * referenced elements: a `Span<T> const` still yields `T&` on element access, which
 * matches `std::span` and keeps a mutable view usable after being handed around as a
 * const object. Use `Span<T const>` when the elements themselves must be read-only.
 */
template<typename T, ::std::size_t Extent>
class Span {
    static_assert(::std::is_object_v<T>, "Span element type must be an object type");

public:
    using element_type = T;
    using value_type = ::std::remove_cv_t<T>;
    using size_type = ::std::size_t;
    using difference_type = ::std::ptrdiff_t;
    using pointer = element_type*;
    using const_pointer = element_type const*;
    using reference = element_type&;
    using const_reference = element_type const&;
    using iterator = pointer;
    using reverse_iterator = ::std::reverse_iterator<iterator>;

#if __cpp_lib_ranges_as_const >= 202207L
    using const_iterator = ::std::const_iterator<iterator>;
    using const_reverse_iterator = ::std::const_iterator<reverse_iterator>;
#else
    // Some C++23 standard libraries do not yet provide std::const_iterator.
    using const_iterator = const_pointer;
    using const_reverse_iterator = ::std::reverse_iterator<const_iterator>;
#endif

    static constexpr size_type extent{Extent};

private:
    pointer data_pointer{};

#if __has_cpp_attribute(msvc::no_unique_address)
    [[msvc::no_unique_address]]
#else
    [[no_unique_address]]
#endif
    details::SpanExtentStorage<Extent> size_storage;

public:
    constexpr Span() noexcept
        requires (Extent == 0 || Extent == dynamic_extent)
    = default;

    /**
     * @brief Builds a view over the half-open iterator range `[first, last)`.
     * @pre `first` and `last` delimit one contiguous range, and `last - first`
     *      equals Extent when Extent is not dynamic_extent.
     */
    template<::std::contiguous_iterator First, ::std::sized_sentinel_for<First> Last>
    constexpr explicit(Extent != dynamic_extent) Span(First first, Last last) noexcept(noexcept(last - first))
        requires (::pltxt2htm::details::qualification_convertible_to<
                      ::std::remove_reference_t<::std::iter_reference_t<First>>, element_type> &&
                  !::std::is_convertible_v<Last, size_type>)
        : data_pointer{::std::to_address(first)},
          size_storage{static_cast<size_type>(last - first)} {
    }

    /**
     * @brief Builds a view of `count` elements starting at the contiguous iterator `first`.
     * @pre The range starting at `first` has at least `count` elements, and
     *      `count` equals Extent when Extent is not dynamic_extent.
     */
    template<::std::contiguous_iterator First>
    constexpr explicit(Extent != dynamic_extent) Span(First first, size_type count) noexcept
        requires (::pltxt2htm::details::qualification_convertible_to<
                     ::std::remove_reference_t<::std::iter_reference_t<First>>, element_type>)
        : data_pointer{::std::to_address(first)},
          size_storage{count} {
    }

    /**
     * @brief Builds a view over a built-in array, including a string literal's terminator.
     */
    template<::std::size_t N>
    constexpr Span(::std::type_identity_t<element_type> (&array)[N]) noexcept
        requires (Extent == dynamic_extent || Extent == N)
        : data_pointer{array},
          size_storage{N} {
    }

    template<typename U, ::std::size_t N>
    constexpr Span(Array<U, N>& array) noexcept
        requires ((Extent == dynamic_extent || Extent == N) &&
                  ::pltxt2htm::details::qualification_convertible_to<U, element_type>)
        : data_pointer{array.data()},
          size_storage{N} {
    }

    template<typename U, ::std::size_t N>
    constexpr Span(Array<U, N> const& array) noexcept
        requires ((Extent == dynamic_extent || Extent == N) &&
                  ::pltxt2htm::details::qualification_convertible_to<U const, element_type>)
        : data_pointer{array.data()},
          size_storage{N} {
    }

    /**
     * @brief Converts a view of a more qualified element type.
     * @details Converting between different statically known extents is rejected;
     *          converting a dynamically sized view to a statically sized one is
     *          explicit and checks the size at run time.
     */
    template<typename U, ::std::size_t OtherExtent>
    constexpr explicit(Extent != dynamic_extent && OtherExtent == dynamic_extent)
        Span(Span<U, OtherExtent> const& other) noexcept
        requires (::pltxt2htm::details::qualification_convertible_to<U, element_type> &&
                  (Extent == dynamic_extent || OtherExtent == dynamic_extent || Extent == OtherExtent))
        : data_pointer{other.data()},
          size_storage{other.size()} {
    }

    /**
     * @brief Builds a view over a contiguous sized range.
     * @details As with std::span, non-borrowed rvalues are accepted only for
     *          const elements. The caller must keep the referenced storage alive.
     */
    template<typename Range>
    constexpr explicit(Extent != dynamic_extent)
        Span(Range&& range) noexcept(noexcept(::std::ranges::data(range)) && noexcept(::std::ranges::size(range)))
        requires (!is_span<Range> && !is_array<Range> && !::std::is_array_v<::std::remove_cvref_t<Range>> &&
                  ::std::ranges::contiguous_range<Range> && ::std::ranges::sized_range<Range> &&
                  (::std::ranges::borrowed_range<Range> || ::std::is_const_v<element_type>) &&
                  ::pltxt2htm::details::qualification_convertible_to<
                      ::std::remove_reference_t<::std::ranges::range_reference_t<Range>>, element_type>)
        : data_pointer{::std::ranges::data(range)},
          size_storage{static_cast<size_type>(::std::ranges::size(range))} {
    }

    [[nodiscard]]
    constexpr auto data(this Span const& self) noexcept -> pointer {
        return self.data_pointer;
    }

    [[nodiscard]]
    constexpr auto size(this Span const& self) noexcept -> size_type {
        return self.size_storage.value;
    }

    [[nodiscard]]
    constexpr auto size_bytes(this Span const& self) noexcept -> size_type {
        return self.size() * sizeof(element_type);
    }

    [[nodiscard]]
    constexpr auto is_empty(this Span const& self) noexcept -> bool {
        return self.size() == 0;
    }

    /**
     * @brief Tests whether the view has no elements, for downstream users only.
     * @return true when size() is zero.
     */
#if defined(PLTXT2HTM_INTERNAL_USE)
    constexpr auto empty(this Span const&) noexcept -> bool = delete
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
    constexpr auto empty(this Span const& self) noexcept -> bool {
        return self.is_empty();
    }
#endif

    [[nodiscard]]
    constexpr auto begin(this Span const& self) noexcept -> iterator {
        return self.data_pointer;
    }

    [[nodiscard]]
    constexpr auto cbegin(this Span const& self) noexcept -> const_iterator {
        return self.begin();
    }

    [[nodiscard]]
    constexpr auto end(this Span const& self) noexcept -> iterator {
        if (self.data_pointer == nullptr) {
            return nullptr;
        }
        return self.data_pointer + self.size();
    }

    [[nodiscard]]
    constexpr auto cend(this Span const& self) noexcept -> const_iterator {
        return self.end();
    }

    [[nodiscard]]
    constexpr auto rbegin(this Span const& self) noexcept -> reverse_iterator {
        return reverse_iterator{self.end()};
    }

    [[nodiscard]]
    constexpr auto crbegin(this Span const& self) noexcept -> const_reverse_iterator {
        return self.rbegin();
    }

    [[nodiscard]]
    constexpr auto rend(this Span const& self) noexcept -> reverse_iterator {
        return reverse_iterator{self.begin()};
    }

    [[nodiscard]]
    constexpr auto crend(this Span const& self) noexcept -> const_reverse_iterator {
        return self.rend();
    }

    /**
     * @brief Indexed element access, bounds-checked according to the build-wide
     * contract setting.
     * @param position Zero-based element position.
     * @return Reference to the requested element; a const Span still yields a
     *         mutable reference when T is not const-qualified.
     * @pre position is a valid element position.
     */
    [[nodiscard]]
    constexpr auto operator[](this Span const& self, size_type position) noexcept -> reference;

    /**
     * @return Reference to the first element.
     * @pre The view is not empty.
     */
    [[nodiscard]]
    constexpr auto front(this Span const& self) noexcept -> reference;

    /**
     * @return Reference to the last element.
     * @pre The view is not empty.
     */
    [[nodiscard]]
    constexpr auto back(this Span const& self) noexcept -> reference;

    /**
     * @brief Returns the subview of `count` elements starting at `position`.
     * @param position Offset of the first element of the subview.
     * @param count Number of elements, or dynamic_extent for the remainder.
     * @pre position <= size() and count <= size() - position.
     */
    [[nodiscard]]
    constexpr auto subspan(this Span const& self, size_type position, size_type count = dynamic_extent) noexcept
        -> Span<T, dynamic_extent>;

    /**
     * @brief Returns a subview whose extent is computed at compile time.
     */
    template<::std::size_t Offset, ::std::size_t Count = dynamic_extent>
    [[nodiscard]]
    constexpr auto subspan(this Span const& self) noexcept
        -> Span<T, Count != dynamic_extent ? Count : (Extent != dynamic_extent ? Extent - Offset : dynamic_extent)>;

    /**
     * @brief Returns the first `count` elements.
     * @pre count <= size().
     */
    [[nodiscard]]
    constexpr auto first(this Span const& self, size_type count) noexcept -> Span<T, dynamic_extent>;

    template<::std::size_t Count>
    [[nodiscard]]
    constexpr auto first(this Span const& self) noexcept -> Span<T, Count>;

    /**
     * @brief Returns the last `count` elements.
     * @pre count <= size().
     */
    [[nodiscard]]
    constexpr auto last(this Span const& self, size_type count) noexcept -> Span<T, dynamic_extent>;

    template<::std::size_t Count>
    [[nodiscard]]
    constexpr auto last(this Span const& self) noexcept -> Span<T, Count>;
};

/**
 * @brief Deduces a dynamically sized view from an iterator range, or from a
 *        pointer and a size, keeping the element qualification.
 */
template<::std::contiguous_iterator First, typename Last>
Span(First, Last) -> Span<::std::remove_reference_t<::std::iter_reference_t<First>>>;

/**
 * @brief Deduces a statically sized view from a built-in array, including a
 *        string literal's terminator.
 */
template<typename T, ::std::size_t N>
Span(T (&)[N]) -> Span<T, N>;

template<typename T, ::std::size_t N>
Span(Array<T, N>&) -> Span<T, N>;

template<typename T, ::std::size_t N>
Span(Array<T, N> const&) -> Span<T const, N>;

/**
 * @brief Deduces a dynamically sized view from a contiguous range.
 */
template<::std::ranges::contiguous_range Range>
Span(Range&&) -> Span<::std::remove_reference_t<::std::ranges::range_reference_t<Range>>>;

/**
 * @brief Views the object representation of the referenced elements as bytes.
 */
template<typename T, ::std::size_t Extent>
[[nodiscard]]
constexpr auto as_bytes(Span<T, Extent> view) noexcept
    -> Span<::std::byte const, Extent == dynamic_extent ? dynamic_extent : Extent * sizeof(T)>
    requires (!::std::is_volatile_v<T>)
{
    using Result = Span<::std::byte const, Extent == dynamic_extent ? dynamic_extent : Extent * sizeof(T)>;
    return Result{reinterpret_cast<::std::byte const*>(view.data()), view.size_bytes()};
}

/**
 * @brief Views the object representation of mutable elements as writable bytes.
 */
template<typename T, ::std::size_t Extent>
[[nodiscard]]
constexpr auto as_writable_bytes(Span<T, Extent> view) noexcept
    -> Span<::std::byte, Extent == dynamic_extent ? dynamic_extent : Extent * sizeof(T)>
    requires (!::std::is_const_v<T> && !::std::is_volatile_v<T>)
{
    using Result = Span<::std::byte, Extent == dynamic_extent ? dynamic_extent : Extent * sizeof(T)>;
    return Result{reinterpret_cast<::std::byte*>(view.data()), view.size_bytes()};
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_macro_hygiene.hh"

namespace std::ranges {

template<typename T, ::std::size_t Extent>
inline constexpr bool enable_borrowed_range<::pltxt2htm::container::Span<T, Extent>> = true;

template<typename T, ::std::size_t Extent>
inline constexpr bool enable_view<::pltxt2htm::container::Span<T, Extent>> = true;

} // namespace std::ranges
