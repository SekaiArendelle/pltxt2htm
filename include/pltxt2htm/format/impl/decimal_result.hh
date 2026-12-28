/**
 * @file decimal_result.hh
 * @brief Result type shared by the decimal parsing interfaces.
 */

#pragma once

#include <cstddef>

namespace pltxt2htm::format {

/**
 * @brief Result of parsing an ASCII decimal value.
 * @tparam T The parsed value type: float or double for the fractional decimal
 *         parser, an integral type for the integer parser.
 */
template<typename T>
struct TryParseDecimalResult {
    ::std::size_t consumed;
    T value;
};

} // namespace pltxt2htm::format
