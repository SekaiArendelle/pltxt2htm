/**
 * @file push_features.hh
 * @brief Scoped compiler feature query macros with no header dependencies.
 * @note This header is intentionally repeatable; do not add an include guard.
 *       Pair every inclusion with pop_features.hh to restore the previous macro state.
 */

#pragma push_macro("PLTXT2HTM_HAS_BUILTIN")
#undef PLTXT2HTM_HAS_BUILTIN

// A compiler without __has_builtin cannot confirm support through this query.
#if defined(__has_builtin)
    #define PLTXT2HTM_HAS_BUILTIN(builtin) __has_builtin(builtin)
#else
    #define PLTXT2HTM_HAS_BUILTIN(builtin) 0
#endif

#pragma push_macro("PLTXT2HTM_CONTINUE_LABEL")
#undef PLTXT2HTM_CONTINUE_LABEL

// Labeled `continue` is C++29; fall back to `goto` when it is unavailable.
#if defined(__cpp_break_label) && __cpp_break_label >= 202611L
    #define PLTXT2HTM_CONTINUE_LABEL(label) continue label
#else
    #define PLTXT2HTM_CONTINUE_LABEL(label) goto label
#endif
