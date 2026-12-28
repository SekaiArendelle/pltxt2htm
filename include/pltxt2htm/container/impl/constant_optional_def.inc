/**
 * @file constant_optional_def.inc
 * @brief Contract-checked definitions for details::ConstantOptional.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::details {

template<typename T>
constexpr auto ConstantOptional<T>::value(this auto&& self) noexcept -> decltype(auto) {
    pltxt2htm_assert(self.has_value(), u8"constant optional does not contain a value");
    return ::std::forward_like<decltype(self)>(self.storage.value_storage);
}

} // namespace pltxt2htm::details

#include "../../details/macros/pop_contracts.hh"
