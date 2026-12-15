/**
 * @file format.hh
 * @brief Decimal conversion between numeric values and text.
 * @details Formatting appends the decimal representation of a value to a string
 *          (append_decimal); parsing reads a decimal prefix from a string view
 *          (try_parse_decimal). The per-type, per-direction implementations live
 *          in format/details/; this header is the public entry point.
 */

#pragma once

#include "impl/decimal_result.hh"
#include "impl/integer.hh"
#include "impl/floating.hh"
#include "impl/parse_integer.hh"
#include "impl/parse_floating.hh"
