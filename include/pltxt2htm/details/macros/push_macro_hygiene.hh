/**
 * @file push_macro_hygiene.hh
 * @brief Save and undefine conflicting macros from external headers.
 * @details Function-like min/max macros, such as those from windows.h, interfere
 *          with calls to std::min, std::max, and std::numeric_limits members.
 * @note This header is intentionally repeatable; do not add an include guard.
 *       Pair every inclusion with pop_macro_hygiene.hh to restore the previous macro state.
 */

#pragma push_macro("min")
#pragma push_macro("max")
#undef min
#undef max
