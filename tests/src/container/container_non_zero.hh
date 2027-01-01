#pragma once

#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>

#include <pltxt2htm/container/non_zero.hh>

#include <doctest_config.hh>

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

template<typename T>
concept can_form_non_zero = requires { typename ::pltxt2htm::container::NonZero<T>; };

using NonZeroUsize = ::pltxt2htm::container::NonZeroUsize;

template<typename T>
concept can_compare_non_zero_with = requires(NonZeroUsize const& value, T other) {
    { value == other } -> ::std::same_as<bool>;
    { other == value } -> ::std::same_as<bool>;
};

static_assert(::std::same_as<::pltxt2htm::container::NonZeroU8, ::pltxt2htm::container::NonZero<::std::uint8_t>>);
static_assert(::std::same_as<::pltxt2htm::container::NonZeroU16, ::pltxt2htm::container::NonZero<::std::uint16_t>>);
static_assert(::std::same_as<::pltxt2htm::container::NonZeroU32, ::pltxt2htm::container::NonZero<::std::uint32_t>>);
static_assert(::std::same_as<::pltxt2htm::container::NonZeroU64, ::pltxt2htm::container::NonZero<::std::uint64_t>>);
static_assert(::std::same_as<::pltxt2htm::container::NonZeroUsize, ::pltxt2htm::container::NonZero<::std::size_t>>);
static_assert(can_form_non_zero<unsigned char>);
static_assert(can_form_non_zero<unsigned short>);
static_assert(can_form_non_zero<unsigned>);
static_assert(can_form_non_zero<unsigned long>);
static_assert(can_form_non_zero<unsigned long long>);
static_assert(!can_form_non_zero<bool>);
static_assert(!can_form_non_zero<int>);
static_assert(!can_form_non_zero<unsigned const>);

static_assert(!::std::default_initializable<NonZeroUsize>);
static_assert(!::std::is_aggregate_v<NonZeroUsize>);
static_assert(!::std::is_constructible_v<NonZeroUsize, ::std::size_t>);
static_assert(::std::is_convertible_v<NonZeroUsize, ::std::size_t>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::uint8_t>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::uint32_t>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::uint64_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::int32_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, ::std::int64_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU64, ::std::uint32_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU64, ::std::int64_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZeroU8, bool>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::NonZero<char16_t>, char32_t>);
static_assert(!::std::is_convertible_v<::pltxt2htm::container::NonZero<char32_t>, char16_t>);
static_assert(can_compare_non_zero_with<unsigned char>);
static_assert(can_compare_non_zero_with<unsigned short>);
static_assert(can_compare_non_zero_with<unsigned>);
static_assert(can_compare_non_zero_with<unsigned long>);
static_assert(can_compare_non_zero_with<unsigned long long>);
static_assert(can_compare_non_zero_with<signed char>);
static_assert(can_compare_non_zero_with<short>);
static_assert(can_compare_non_zero_with<int>);
static_assert(can_compare_non_zero_with<long>);
static_assert(can_compare_non_zero_with<long long>);
static_assert(can_compare_non_zero_with<bool>);
static_assert(can_compare_non_zero_with<float>);
static_assert(can_compare_non_zero_with<double>);
static_assert(can_compare_non_zero_with<long double>);
static_assert(!can_compare_non_zero_with<int*>);
static_assert(!can_compare_non_zero_with<::std::nullptr_t>);
static_assert(::std::is_trivially_move_constructible_v<NonZeroUsize>);
static_assert(::std::is_trivially_move_assignable_v<NonZeroUsize>);
static_assert(::std::is_nothrow_move_constructible_v<NonZeroUsize>);
static_assert(::std::is_nothrow_move_assignable_v<NonZeroUsize>);
static_assert(!::std::is_assignable_v<NonZeroUsize&&, NonZeroUsize>);
static_assert(::std::same_as<decltype(::std::declval<NonZeroUsize const&>().get()), ::std::size_t>);

template<typename T>
    requires can_form_non_zero<T>
consteval auto has_zero_overhead_representation() noexcept -> bool {
    using NonZero = ::pltxt2htm::container::NonZero<T>;

    return ::std::is_trivially_copyable_v<NonZero> && ::std::is_standard_layout_v<NonZero> &&
           sizeof(NonZero) == sizeof(T) && alignof(NonZero) == alignof(T);
}

static_assert(has_zero_overhead_representation<unsigned char>());
static_assert(has_zero_overhead_representation<unsigned short>());
static_assert(has_zero_overhead_representation<unsigned>());
static_assert(has_zero_overhead_representation<unsigned long>());
static_assert(has_zero_overhead_representation<unsigned long long>());
static_assert(has_zero_overhead_representation<::std::size_t>());

consteval auto test_constexpr_non_zero() noexcept -> bool {
    auto const value = NonZeroUsize::from(42);
    auto const equal_value = NonZeroUsize::from(42);
    auto const maximum = NonZeroUsize::from(::std::numeric_limits<::std::size_t>::max());
    auto const u8_maximum = ::pltxt2htm::container::NonZeroU8::from(::std::numeric_limits<::std::uint8_t>::max());
    auto const one = ::pltxt2htm::container::NonZeroU8::from(1);

    return value.get() == 42 && value == equal_value && value == 42 && 42 == value && value == 42U && 42U == value &&
           value != 41 && 41 != value && value != -1 && -1 != value && maximum != -1 && -1 != maximum &&
           u8_maximum == 255LL && 255LL == u8_maximum && u8_maximum == 255ULL && 255ULL == u8_maximum &&
           u8_maximum != 257 && 257 != u8_maximum && u8_maximum != 511U && 511U != u8_maximum && one == true &&
           true == one && value != true && true != value && value == 42.0 && 42.0 == value && value != 42.5 &&
           42.5 != value && u8_maximum == 255.0 && 255.0 == u8_maximum;
}

static_assert(test_constexpr_non_zero());

consteval auto test_non_zero_conversions() noexcept -> bool {
    auto const u8_value = ::pltxt2htm::container::NonZeroU8::from(200);
    auto const u64_value = ::pltxt2htm::container::NonZeroU64::from(0x100000002ULL);
    auto const c16_value = ::pltxt2htm::container::NonZero<char16_t>::from(u'a');
    ::std::uint8_t const implicit_u8 = u8_value;
    ::std::int32_t const converted_signed = static_cast<::std::int32_t>(u8_value);
    ::std::uint32_t const narrowed = static_cast<::std::uint32_t>(u64_value);
    return implicit_u8 == 200 && converted_signed == 200 && narrowed == 2 && static_cast<bool>(u8_value) &&
           static_cast<::std::uint64_t>(u64_value) == 0x100000002ULL && static_cast<char32_t>(c16_value) == U'a';
}

static_assert(test_non_zero_conversions());

namespace non_zero_tests {

using ::pltxt2htm::container::NonZeroU8;
using ::pltxt2htm::container::NonZeroU16;
using ::pltxt2htm::container::NonZeroU32;
using ::pltxt2htm::container::NonZeroU64;

static_assert(::std::is_convertible_v<NonZeroU8, NonZeroU32>);
static_assert(!::std::is_convertible_v<NonZeroU32, NonZeroU8>);
static_assert(::std::is_assignable_v<NonZeroU32&, NonZeroU8>);
static_assert(!::std::is_assignable_v<NonZeroU8&, NonZeroU32>);
static_assert(!::std::is_assignable_v<NonZeroU32&, unsigned>);

constexpr auto a = NonZeroU8::from(12);
constexpr auto b = NonZeroU16::from(2);
constexpr auto wide = NonZeroU64::from(268);
constexpr NonZeroU64 widened = a;
static_assert(NonZeroU8{wide} == a && a == widened && widened == a);
static_assert(a < wide && wide > a && a >= b && b <= a && a != wide);
static_assert(a > -1 && -1 < a && a > true && false < a && a < 257 && 257U > a);
static_assert(NonZeroU64::from(::std::numeric_limits<::std::uint64_t>::max()) > -1);
static_assert(a < 12.5 && 12.5 > a && (a <=> 12.0f) == ::std::partial_ordering::equivalent);
static_assert((a <=> ::std::numeric_limits<double>::quiet_NaN()) == ::std::partial_ordering::unordered);
static_assert(::std::same_as<decltype(a <=> b), ::std::strong_ordering>);
static_assert(::std::same_as<decltype(a <=> 1.0), ::std::partial_ordering>);

static_assert(::std::same_as<decltype(a + a), int>);
static_assert(::std::same_as<decltype(a + wide), ::std::uint64_t>);
static_assert(a + wide == 280 && wide + a == 280 && a / wide == 0 && wide / a == 22);
static_assert(wide - a == 256 && wide % a == 4 && a % wide == 12);
static_assert((wide & a) == 12 && (a | wide) == 268 && (a ^ wide) == 256);
static_assert((wide >> b) == 67 && (wide << b) == 1072);
static_assert(a + (-15) == -3 && -15 + a == -3 && a / (-3) == -4 && -25 / a == -2);
static_assert(::std::same_as<decltype(1U << wide), unsigned>);
static_assert(::std::same_as<decltype(a >> wide), int>);
static_assert(+a == 12 && -a == -12 && ~a == ~12 && !a == false);
static_assert(a + b == 14 && a - b == 10 && a * b == 24 && a / b == 6 && a % b == 0);
static_assert(a - a == 0 && a * 0 == 0 && a / 257U == 0 && a % 257U == 12);
static_assert(3 + a == 15 && 3 - a == -9 && 3 * a == 36 && 25 / a == 2 && 25 % a == 1);
static_assert((a & b) == 0 && (a | b) == 14 && (a ^ a) == 0 && (a << b) == 48 && (a >> b) == 3);
static_assert((3 & b) == 2 && (1 | b) == 3 && (3 ^ b) == 1 && (3 << b) == 12 && (8 >> b) == 2);
static_assert((a << 8) == 3072 && (a >> 8) == 0);

template<typename T>
concept can_add = requires(T value) {
    a + value;
    value + a;
};
static_assert(can_add<int> && can_add<NonZeroU32> && !can_add<::std::nullptr_t>);
static_assert(::std::same_as<decltype(++::std::declval<NonZeroU8&>()), NonZeroU8&>);
static_assert(::std::same_as<decltype(::std::declval<NonZeroU8&>()--), NonZeroU8>);

template<typename T>
constexpr auto compound_operations(T value) noexcept -> bool {
    static_assert(::std::same_as<decltype(value += b), T&>);
    (value += b) *= b;
    if (value != 28) {
        return false;
    }
    value -= b;
    value /= b;
    value %= a;
    if (value != 1) {
        return false;
    }
    value |= a;
    value ^= b;
    value &= a;
    if (value != 12) {
        return false;
    }
    value <<= b;
    if (value != 48) {
        return false;
    }
    value >>= b;
    return value == 12;
}

static_assert(compound_operations(a) && compound_operations(12));

constexpr auto mutations() noexcept -> bool {
    auto value = a;
    value %= 257U;
    auto larger = wide;
    larger = value;
    return larger == 12 && ++value == 13 && value++ == 13 && value == 14 && --value == 13 && value-- == 13 &&
           value == a;
}

static_assert(mutations());

#if !defined(PLTXT2HTM_CONTRACTS) || PLTXT2HTM_CONTRACTS != 2
template<unsigned N>
concept can_narrow = requires { typename ::std::integral_constant<unsigned, NonZeroU8{NonZeroU32::from(N)}.get()>; };

template<unsigned N>
constexpr auto add_to_one() noexcept -> unsigned {
    auto value = NonZeroU8::from(1);
    value += N;
    return value.get();
}

template<unsigned N>
concept can_add_to_one = requires { typename ::std::integral_constant<unsigned, add_to_one<N>()>; };
static_assert(can_narrow<257> && !can_narrow<256>);
static_assert(can_add_to_one<254> && !can_add_to_one<255>);

template<int N>
concept can_divide = requires { typename ::std::integral_constant<int, a / N>; };
template<int N>
concept can_modulo = requires { typename ::std::integral_constant<int, a % N>; };
template<int N>
concept can_shift = requires { typename ::std::integral_constant<int, (a << N)>; };
static_assert(can_divide<2> && !can_divide<0> && can_modulo<2> && !can_modulo<0>);
constexpr auto promoted_width = ::std::numeric_limits<unsigned>::digits;
static_assert(can_shift<promoted_width - 1> && !can_shift<promoted_width> && !can_shift<-1>);

constexpr auto increment(NonZeroU8 value) noexcept -> unsigned {
    return (++value).get();
}

constexpr auto decrement(NonZeroU8 value) noexcept -> unsigned {
    return (--value).get();
}

constexpr auto double_value(NonZeroU8 value) noexcept -> unsigned {
    return (value *= 2).get();
}

template<auto operation, unsigned N>
concept can_mutate = requires { typename ::std::integral_constant<unsigned, operation(NonZeroU8::from(N))>; };
static_assert(can_mutate<increment, 254> && !can_mutate<increment, 255>);
static_assert(can_mutate<decrement, 2> && !can_mutate<decrement, 1>);
static_assert(can_mutate<double_value, 129> && !can_mutate<double_value, 128>);
#endif

TEST_CASE("NonZero integer operations") {
    CHECK(compound_operations(a));
    CHECK(compound_operations(12));
    CHECK(mutations());
}

static_assert(::std::is_convertible_v<NonZeroU8, NonZeroU64>);
static_assert(::std::is_assignable_v<NonZeroU64&, NonZeroU8>);
static_assert(::std::is_constructible_v<NonZeroU8, NonZeroU64>);
static_assert(!::std::is_convertible_v<NonZeroU64, NonZeroU8>);
static_assert(!::std::is_assignable_v<NonZeroU8&, NonZeroU64>);
static_assert(!::std::is_assignable_v<NonZeroU8&, unsigned>);

constexpr auto byte = NonZeroU8::from(255);
constexpr auto wide_bit = NonZeroU64::from(256);
constexpr NonZeroU64 widened_byte = byte;
static_assert(byte == widened_byte && widened_byte == byte && byte != wide_bit);
static_assert(byte < wide_bit && wide_bit > byte && widened_byte >= byte && byte <= widened_byte);
static_assert(byte < 256 && 256 > byte && byte > true && false < byte);
static_assert(-1 < NonZeroU64::from(::std::numeric_limits<::std::uint64_t>::max()));
static_assert(byte < 255.5 && 255.5 > byte && (byte <=> 255.0f) == ::std::partial_ordering::equivalent);
static_assert((byte <=> ::std::numeric_limits<double>::quiet_NaN()) == ::std::partial_ordering::unordered);

static_assert(::std::same_as<decltype(byte | byte), NonZeroU8>);
static_assert(::std::same_as<decltype(byte | wide_bit), NonZeroU64>);
static_assert(::std::same_as<decltype(wide_bit | byte), NonZeroU64>);
static_assert(::std::same_as<decltype(byte | ::std::uint8_t{}), NonZeroU8>);
static_assert(::std::same_as<decltype(::std::uint8_t{} | byte), NonZeroU8>);
static_assert(::std::same_as<decltype(byte | 1), int>);
static_assert(::std::same_as<decltype(1 | byte), int>);
static_assert((byte | wide_bit) == 511 && (wide_bit | byte) == 511);
constexpr auto code = ::pltxt2htm::container::NonZero<char16_t>::from(256);
constexpr auto word = NonZeroU16::from(1);
static_assert(::std::same_as<decltype(code | word), decltype(word | code)>);
static_assert((code | word).get() == 257 && (word | code).get() == 257);
static_assert(::std::same_as<decltype(byte | ::std::uint16_t{}), NonZeroU16>);
static_assert(::std::same_as<decltype(::std::uint16_t{} | byte), NonZeroU16>);
static_assert(::std::same_as<decltype(word | ::std::uint8_t{}), NonZeroU16>);
static_assert(::std::same_as<decltype(::std::uint8_t{} | word), NonZeroU16>);
static_assert((byte | ::std::uint16_t{256}) == 511 && (::std::uint16_t{256} | byte) == 511);

template<typename L, typename R>
concept can_or_assign = requires(L& left, R right) {
    { left |= right } -> ::std::same_as<L&>;
};

static_assert(can_or_assign<NonZeroU16, NonZeroU8>);
static_assert(can_or_assign<NonZeroU8, ::std::uint8_t>);
static_assert(!can_or_assign<NonZeroU8, NonZeroU16>);
static_assert(!can_or_assign<NonZeroU8, ::std::uint16_t>);

constexpr auto test_preserving_operations() noexcept -> bool {
    auto value = NonZeroU16::from(1);
    value = NonZeroU8::from(2);
    (value |= ::std::uint16_t{256}) |= NonZeroU8::from(1);
    auto const high = NonZeroU8::from(128);
    return value == 259 && (high | ::std::uint8_t{}) == high && (::std::uint8_t{1} | high) == 129;
}

static_assert(test_preserving_operations());

TEST_CASE("NonZero widening and bitwise OR") {
    CHECK(test_preserving_operations());
}

} // namespace non_zero_tests

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
