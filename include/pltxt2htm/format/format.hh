/**
 * @file format.hh
 * @brief Decimal conversion between numeric values and text.
 * @details Formatting appends the decimal representation of a value to a string
 *          (append_decimal); parsing reads a decimal prefix from a string view
 *          (try_parse_decimal). The per-type, per-direction implementations live
 *          in format/details/; this header is the public entry point.
 */

#pragma once

#include "details/decimal_result.hh"
#include "details/integer.hh"
#include "details/floating.hh"
#include "details/parse_integer.hh"
#include "details/parse_floating.hh"
