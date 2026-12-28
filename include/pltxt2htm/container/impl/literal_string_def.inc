/**
 * @file literal_string_def.inc
 * @brief Contract-checked definitions for details::BasicLiteralString.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::details {

template<typename CharType, ::std::size_t N>
[[nodiscard]]
constexpr auto&& BasicLiteralString<CharType, N>::operator[](this is_literal_string auto&& self,
                                                             ::std::size_t index) noexcept {
    pltxt2htm_assert(index < N, u8"Index of BasicLiteralString out of bound");
    return self.storage[index];
}

} // namespace pltxt2htm::details

#include "../../details/macros/pop_contracts.hh"
