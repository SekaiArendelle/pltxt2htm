/**
 * @file literal_string_decl.hh
 * @brief Declarations for details::BasicLiteralString and compile-time string utilities.
 * @details Contract-checked members are declared here and defined in
 *          literal_string_def.inc. Members defined inline that call those members
 *          also need literal_string_def.inc in the same translation unit; include
 *          container/literal_string.hh for the complete API.
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <limits>
#include <type_traits>
#include <utility>

namespace pltxt2htm::details {

template<typename, ::std::size_t>
class BasicLiteralString;

template<::std::size_t N>
using LiteralString = BasicLiteralString<char, N>;

template<::std::size_t N>
using U8LiteralString = BasicLiteralString<char8_t, N>;

template<typename CharType, ::std::size_t N>
BasicLiteralString(CharType const (&str)[N]) -> BasicLiteralString<CharType, N - 1>;

namespace details {

template<typename T>
constexpr bool is_literal_string_ = false;

template<typename CharType, ::std::size_t N>
constexpr bool is_literal_string_<BasicLiteralString<CharType, N>> = true;

} // namespace details

template<typename T>
concept is_literal_string = ::pltxt2htm::details::details::is_literal_string_<::std::remove_cvref_t<T>>;

template<typename CharType, ::std::size_t N>
class BasicLiteralString {
public:
    // A zero-length literal string would need a zero-length array member, which is a
    // non-standard extension, and its empty prefix would vacuously match every input.
    static_assert(N != 0, "BasicLiteralString must hold at least one character");

    using value_type = CharType;
    using size_type = ::std::size_t;
    using difference_type = ::std::ptrdiff_t;
    using iterator = value_type*;
    using const_iterator = value_type const*;
    using reference = value_type&;
    using const_reference = value_type const&;
    using pointer = value_type*;
    using const_pointer = value_type const*;

    value_type storage[N]{};

    constexpr BasicLiteralString() noexcept = default;

    template<::std::size_t M>
    constexpr BasicLiteralString(CharType const (&str)[M]) noexcept {
        static_assert(N + 1 == M);
        for (::std::size_t i{}; i < N; ++i) {
            this->storage[i] = str[i];
        }
    }

    template<::std::size_t M>
    [[nodiscard]]
    constexpr auto operator==(this BasicLiteralString<value_type, N> const& self,
                              BasicLiteralString<value_type, M> const& other) noexcept {
        if constexpr (N != M) {
            return false;
        }
        else {
            return ::std::equal(self.cbegin(), self.cend(), other.data());
        }
    }

    /**
     * @brief Indexed character access, bounds-checked according to the build-wide contract setting.
     * @param[in] index Zero-based character position.
     * @return Forwarding reference to the requested character.
     * @pre index is less than N.
     */
    [[nodiscard]]
    constexpr auto&& operator[](this is_literal_string auto&& self, ::std::size_t index) noexcept;

    [[nodiscard]]
    static constexpr ::std::size_t size() noexcept {
        return N;
    }

    [[nodiscard]]
    constexpr auto begin(this is_literal_string auto const& self) noexcept -> const_iterator {
        return const_iterator(self.storage);
    }

    [[nodiscard]]
    constexpr auto cbegin(this is_literal_string auto const& self) noexcept -> const_iterator {
        return const_iterator(self.storage);
    }

    [[nodiscard]]
    constexpr auto end(this is_literal_string auto const& self) noexcept -> const_iterator {
        return const_iterator(self.storage + N);
    }

    [[nodiscard]]
    constexpr auto cend(this is_literal_string auto const& self) noexcept -> const_iterator {
        return const_iterator(self.storage + N);
    }

    [[nodiscard]]
    constexpr auto data(this is_literal_string auto const& self) noexcept -> const_pointer {
        return const_pointer(self.storage);
    }

    [[nodiscard]]
    constexpr auto cdata(this is_literal_string auto const& self) noexcept -> const_pointer {
        return const_pointer(self.storage);
    }
};

template<U8LiteralString str, ::std::size_t M = 0>
[[nodiscard]]
consteval auto shrink_string_literal_impl() noexcept {
    if constexpr (M >= str.size()) {
        return str;
    }
    else if constexpr (str.storage[M] == 0) {
        char8_t result[M + 1]{};
        ::std::reverse_copy(str.cbegin(), str.cbegin() + M, result);
        return U8LiteralString{result};
    }
    else {
        return ::pltxt2htm::details::shrink_string_literal_impl<str, M + 1>();
    }
}

/**
 * @brief Render a non-negative integer as its decimal digits, least significant digit first.
 * @param[in] number The value to render; zero yields a single `'0'` digit.
 * @return The digits, least significant first; the remaining elements are value-initialized to
 *         `char8_t{0}`, the terminator that `shrink_string_literal_impl` scans for.
 * @note The caller is expected to shrink the result with `shrink_string_literal_impl`.
 */
[[nodiscard]]
consteval auto uint_to_literal_string_impl(unsigned number) noexcept {
    using result_type = U8LiteralString<::std::numeric_limits<decltype(number)>::digits10 + 2>;
    auto result = result_type{};
    ::std::size_t index{};
    do {
        result.storage[index++] = static_cast<char8_t>(number % 10 + '0');
        number /= 10;
    } while (number);
    return result;
}

template<unsigned number>
[[nodiscard]]
consteval auto uint_to_literal_string() noexcept {
    constexpr auto result = ::pltxt2htm::details::uint_to_literal_string_impl(number);
    return ::pltxt2htm::details::shrink_string_literal_impl<result>();
}

template<typename result_type>
consteval void concat_memcpy(::pltxt2htm::details::is_literal_string auto const& args, ::std::size_t& index,
                             result_type& result) noexcept {
    auto const args_size = args.size();
    for (::std::size_t i{}; i < args_size; ++i) {
        result.storage[i + index] = args.storage[i];
    }
    index += args_size;
}

/**
 * @brief Concatenate multiple LiteralStrings into one
 * @tparam Args Types of the input strings
 * @param[in] args The strings to concatenate
 * @return A new LiteralString containing all input strings concatenated
 */
template<::pltxt2htm::details::is_literal_string Arg, ::pltxt2htm::details::is_literal_string... Args>
    requires (::std::is_same_v<typename Arg::value_type, typename Args::value_type> && ...)
[[nodiscard]]
consteval auto concat(Arg const& arg, Args const&... args) noexcept {
    auto result = BasicLiteralString<typename Arg::value_type, arg.size() + (args.size() + ...)>{};
    ::std::size_t index{};
    ::pltxt2htm::details::concat_memcpy(arg, index, result);
    (::pltxt2htm::details::concat_memcpy(args, index, result), ...);

    return result;
}

} // namespace pltxt2htm::details
