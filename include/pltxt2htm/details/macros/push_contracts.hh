/**
 * @file push_contracts.hh
 * @brief Scoped macro definitions for pltxt2htm contracts
 * @details This header defines assumption, assertion, and unreachable macros.
 *          It should be paired with pop_contracts.hh to properly manage macro scope.
 * @note This header may be included multiple times with pop_contracts.hh,
 *       therefore, do not use `#pragma once`
 * @warning Always include pop_contracts.hh after this file to restore previous macro state
 */

#include <source_location>
#if !defined(PLTXT2HTM_CONTRACTS) || PLTXT2HTM_CONTRACTS == 0
    #include "../panic.hh"
#endif
#include "../trap.hh"

#pragma push_macro("pltxt2htm_assume")
#undef pltxt2htm_assume
#if defined(__has_cpp_attribute) && !defined(__clang__)
    #if __has_cpp_attribute(assume)
        #define pltxt2htm_assume(condition) [[assume(condition)]]
    #endif
#endif
#if !defined(pltxt2htm_assume)
    // Clang ignores assumptions containing function calls. This fallback preserves
    // the optimizer hint, but unlike [[assume]], it evaluates the condition.
    #define pltxt2htm_assume(condition) \
        do { \
            if ((condition) == false) [[unlikely]] { \
                ::pltxt2htm::details::unreachable(); \
            } \
        } while (0)
#endif

/**
 * @brief Assert whether the condition expression is true, if not, print
 *        the message and terminate the program.
 *
 * This macro evaluates the given condition and if it evaluates to false,
 * it will call panic() to terminate the program with diagnostic information.
 * The mode is selected at preprocessing time from the `PLTXT2HTM_CONTRACTS`
 * macro: enforce (default or `0`) panics with diagnostics, quick_enforce
 * (`1`) traps without diagnostics, and ignore (`2`) replaces the assertion
 * with an optimizer assumption. Invalid macro values are rejected by the
 * `#error` below. `contracts.hh` also validates the value when defining
 * `contract_mode` for code that uses it.
 *
 * @param condition The condition expression to evaluate
 * @param message A descriptive error message to display if the assertion fails
 *
 * @note This macro behaves like a standard assert but uses the pltxt2htm
 *       panic mechanism for error reporting.
 *
 * @see pltxt2htm::details::panic()
 */
#pragma push_macro("pltxt2htm_assert")
#undef pltxt2htm_assert
#if !defined(PLTXT2HTM_CONTRACTS) || PLTXT2HTM_CONTRACTS == 0
    #define pltxt2htm_assert(condition, message) \
        do { \
            if ((condition) == false) [[unlikely]] { \
                constexpr auto source_location = ::std::source_location::current(); \
                ::pltxt2htm::details::panic< \
                    ::pltxt2htm::details::U8LiteralString{u8"\"assert(" #condition ")\" failed"}, \
                    ::pltxt2htm::details::U8LiteralString{u8"" __FILE__}, source_location.line(), \
                    source_location.column(), pltxt2htm::details::U8LiteralString{message}>(); \
            } \
        } while (0)
#elif PLTXT2HTM_CONTRACTS == 1
    #define pltxt2htm_assert(condition, message) \
        do { \
            if ((condition) == false) [[unlikely]] { \
                ::pltxt2htm::details::trap(); \
            } \
        } while (0)
#elif PLTXT2HTM_CONTRACTS == 2
    #define pltxt2htm_assert(condition, message) pltxt2htm_assume(condition)
#else
    #error "PLTXT2HTM_CONTRACTS must be 0 (enforce), 1 (quick_enforce), or 2 (ignore)"
#endif

/**
 * @brief Mark a code path as unreachable; calls panic, trap, or unreachable builtin.
 * @param message Diagnostic message string literal.
 * @note The mode is selected at preprocessing time from the `PLTXT2HTM_CONTRACTS`
 *       macro, see the pltxt2htm_assert documentation. In enforce mode this invokes
 *       ::pltxt2htm::details::panic; in quick_enforce mode it calls
 *       ::pltxt2htm::details::trap without diagnostics; in ignore mode it uses
 *       ::pltxt2htm::details::unreachable().
 */
#pragma push_macro("pltxt2htm_unreachable")
#undef pltxt2htm_unreachable
#if !defined(PLTXT2HTM_CONTRACTS) || PLTXT2HTM_CONTRACTS == 0
    #define pltxt2htm_unreachable(message) \
        do { \
            constexpr auto source_location = ::std::source_location::current(); \
            ::pltxt2htm::details::panic<::pltxt2htm::details::U8LiteralString{u8"unreachable code reached"}, \
                                        ::pltxt2htm::details::U8LiteralString{u8"" __FILE__}, source_location.line(), \
                                        source_location.column(), ::pltxt2htm::details::U8LiteralString{message}>(); \
        } while (0)
#elif PLTXT2HTM_CONTRACTS == 1
    #define pltxt2htm_unreachable(message) ::pltxt2htm::details::trap()
#elif PLTXT2HTM_CONTRACTS == 2
    #define pltxt2htm_unreachable(message) ::pltxt2htm::details::unreachable()
#else
    #error "PLTXT2HTM_CONTRACTS must be 0 (enforce), 1 (quick_enforce), or 2 (ignore)"
#endif
