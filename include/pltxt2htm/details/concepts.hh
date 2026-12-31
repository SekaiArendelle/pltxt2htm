/**
 * @file concepts.hh
 * @brief Shared concepts and type traits for pltxt2htm implementation details.
 */

#pragma once

#include <cstddef>
#include <concepts>
#include <ranges>
#include <iterator>
#include <type_traits>
#include <utility>

#include "macros/push_features.hh"

namespace pltxt2htm::details {

/**
 * @brief Type of an integer operand after the built-in integral promotions.
 * @details T must be an integer type, optionally cv/ref-qualified. Native extended
 * integer types are supported even when std::integral does not recognize them.
 */
template<typename T>
using integral_promotion_t = decltype(+::std::declval<T>());

#if defined(__cpp_pack_indexing) && __cpp_pack_indexing >= 202311L
template<::std::size_t I, typename... Args>
    requires (I < sizeof...(Args))
using pack_indexing_t =
    #if defined(__clang__)
        #pragma clang diagnostic push
        #pragma clang diagnostic ignored "-Wc++26-extensions"
    #endif
    Args...[I];
    #if defined(__clang__)
        #pragma clang diagnostic pop
    #endif
#else // ^^^ __cpp_pack_indexing >= 202311L / vvv __cpp_pack_indexing < 202311L
template<::std::size_t I, typename First, typename... Rest>
    requires (I <= sizeof...(Rest))
struct PackIndexingBeforeCxx26 {
    using type = typename PackIndexingBeforeCxx26<I - 1, Rest...>::type;
};

template<typename First, typename... Rest>
struct PackIndexingBeforeCxx26<0, First, Rest...> {
    using type = First;
};

template<::std::size_t I, typename... Args>
    requires (I < sizeof...(Args))
using pack_indexing_t = typename PackIndexingBeforeCxx26<I, Args...>::type;
#endif // ^^^ __cpp_pack_indexing < 202311L

template<typename T>
concept is_char_type = ::std::same_as<T, char> || ::std::same_as<T, wchar_t> || ::std::same_as<T, char8_t> ||
                       ::std::same_as<T, char16_t> || ::std::same_as<T, char32_t>;

/**
 * @brief Identity or legal cv-qualification conversion between object types.
 * @details Tests conversion between pointers to unknown-bound arrays, as in
 * std::span's constructor constraints. This permits identity and legal cv
 * qualification conversions, such as int to int const, but rejects Derived
 * to Base even when Derived* converts to Base*: base subobjects of a Derived
 * array do not form a Base array. From and To are element types; callers
 * remove references without discarding cv qualifiers.
 */
template<typename From, typename To>
concept qualification_convertible_to = ::std::is_convertible_v<From (*)[], To (*)[]>;

/**
 * @brief The equality test performed by container comparisons is nothrow.
 * @details Checks the element `==` together with both boolean tests applied to
 * its result: `static_cast<bool>`, which Vector's operator== uses, and `!`,
 * which std::equal applies inside Array's and Deque's operator== and which may
 * dispatch to the result type's own `operator!`. The element `!=` is not part
 * of the test: container `a != b` is rewritten from `a == b`, and no
 * comparison body compares with `!=`.
 */
template<typename T>
concept nothrow_equality_comparable = requires(T const& left, T const& right) {
    { static_cast<bool>(left == right) } noexcept -> ::std::same_as<bool>;
    { !(left == right) } noexcept;
};

/**
 * @brief Three-way comparison that completes without throwing.
 */
template<typename T>
concept nothrow_three_way_comparable = requires(T const& left, T const& right) {
    { left <=> right } noexcept;
};

/**
 * @brief Iterating the given iterator/sentinel pair cannot throw.
 * @details Refinement of std::sentinel_for that additionally requires
 * the operations a range loop performs - dereference, increment, and
 * the sentinel comparison - to complete without throwing. Element
 * construction and iterator copies are container-specific and are
 * checked by the caller.
 */
template<typename Iterator, typename Sentinel>
concept nothrow_sentinel_iteration = requires(Iterator& iterator, Sentinel& sentinel) {
    requires ::std::sentinel_for<Sentinel, Iterator>;
    { *iterator } noexcept;
    { ++iterator } noexcept;
    { static_cast<bool>(iterator != sentinel) } noexcept;
};

/**
 * @brief Calling begin() and end() on an lvalue of Range cannot throw.
 */
template<typename Range>
concept nothrow_range_access = requires(Range& range) {
    { ::std::ranges::begin(range) } noexcept;
    { ::std::ranges::end(range) } noexcept;
};

/**
 * @brief An iterator/sentinel pair whose traversal completes without throwing.
 * @details Counterpart of the standard's exposition-only nothrow-input-range,
 * with these deliberate differences: the boundaries are given as an
 * iterator/sentinel pair instead of a range, the no-throw requirement is
 * checked syntactically rather than left as a semantic precondition, and the
 * standard's lvalue/value-type restriction that excludes proxy iterators is
 * omitted because container loops construct elements from `*iterator`.
 * Only traversal is covered here. Element construction and boundary ownership
 * (copying or moving the iterator and sentinel) are container-specific and are
 * composed by the caller, so an iterator with a throwing or deleted copy is
 * still a valid input range for a consumer that only iterates (a same-type
 * sentinel separately requires copyability through std::sentinel_for).
 */
template<typename Iterator, typename Sentinel>
concept nothrow_input_range = ::std::input_iterator<Iterator> && nothrow_sentinel_iteration<Iterator, Sentinel>;

/**
 * @brief A nothrow-input-range whose boundaries can also be moved without throwing.
 * @details Used where an implementation moves its by-value iterator and
 * sentinel into another range, for example when materializing a temporary.
 * Kept separate from nothrow_input_range so that traversal-only consumers do
 * not reject iterators with throwing copies or moves.
 */
template<typename Iterator, typename Sentinel>
concept nothrow_move_input_range =
    nothrow_input_range<Iterator, Sentinel> && ::std::is_nothrow_move_constructible_v<Iterator> &&
    ::std::is_nothrow_move_constructible_v<Sentinel>;

template<typename T, typename U>
concept reference_constructs_from_temporary =
#if defined(__cpp_lib_reference_from_temporary) && __cpp_lib_reference_from_temporary >= 202202L
    ::std::reference_constructs_from_temporary_v<T, U>;
#elif PLTXT2HTM_HAS_BUILTIN(__reference_constructs_from_temporary)
    __reference_constructs_from_temporary(T, U);
#else
    #error "compiler too old for reference_constructs_from_temporary_v"
#endif

} // namespace pltxt2htm::details

#include "macros/pop_features.hh"
