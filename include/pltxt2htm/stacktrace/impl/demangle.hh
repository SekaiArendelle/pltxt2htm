/**
 * @file demangle.hh
 * @brief Itanium C++ ABI symbol demangling for diagnostics.
 */

#pragma once

#include "../../container/impl/cstring_view_decl.hh"
#include "../../container/impl/string_decl.hh"

#if defined(__GXX_ABI_VERSION) && !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    #include <cstdlib>
    #include <cxxabi.h>
    #include <fast_io/fast_io_core.h>
#endif

namespace pltxt2htm::details {

/**
 * @brief Demangle an Itanium ABI symbol name.
 * @param name View of the NUL-terminated symbol name, mangled or plain; the
 *             view must cover the whole name.
 * @return An owning string with the demangled name, or the original spelling
 *         if demangling fails or is unavailable.
 * @note Include stacktrace/stacktrace.hh for the container definitions.
 * @note Itanium ABI consumers must link the C++ ABI runtime for
 *       __cxa_demangle; builds that omit it (for example -nostdlib++) must not
 *       include this header or the stacktrace backends that use it.
 */
[[nodiscard]]
constexpr auto demangle_symbol_name(::pltxt2htm::container::CStringView name) noexcept
    -> ::pltxt2htm::container::String {
#if defined(__GXX_ABI_VERSION) && !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    // __cxa_demangle also accepts type encodings such as "i" (int).
    auto const* symbol = name.c_str();
    if (name.size() >= 2 && symbol[0] == '_' && symbol[1] == 'Z') {
        if (auto* const demangled = ::abi::__cxa_demangle(symbol, nullptr, nullptr, nullptr)) {
            ::pltxt2htm::container::String result{demangled, demangled + ::fast_io::cstr_len(demangled)};
            ::std::free(demangled);
            return result;
        }
    }
#endif
    return ::pltxt2htm::container::String{name.begin(), name.end()};
}

} // namespace pltxt2htm::details
