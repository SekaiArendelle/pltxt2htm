/**
 * @file push_min_max.hh
 * @brief Save and undefine min and max without introducing header dependencies.
 * @details Function-like min/max macros, such as those from windows.h, interfere
 *          with calls to std::min, std::max, and std::numeric_limits members.
 * @note This header is intentionally repeatable; do not add an include guard.
 *       Pair every inclusion with pop_min_max.hh to restore the previous macro state.
 */

#pragma push_macro("min")
#pragma push_macro("max")
#undef min
#undef max
