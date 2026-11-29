/**
 * @file pop_macro_hygiene.hh
 * @brief Restore the macro state saved by push_macro_hygiene.hh.
 * @note This header is intentionally repeatable; do not add an include guard.
 */

#pragma pop_macro("max")
#pragma pop_macro("min")
