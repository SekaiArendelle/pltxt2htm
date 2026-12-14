/**
 * @file demangle.hh
 * @brief Itanium C++ ABI symbol demangling for diagnostics.
 * @details Available when the Itanium ABI runtime provides <cxxabi.h>; other
 *          ABIs compile the function to a null-returning stub so callers stay
 *          free of preprocessor branches.
 */

#pragma once

#include <cstdlib>
#include <memory>

#include "../../container/impl/cstring_view_decl.hh"
#include "../../container/impl/string_decl.hh"

#if defined(__GXX_ABI_VERSION) && !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    #include <cxxabi.h>
#endif

namespace pltxt2htm::details {

/**
 * @brief Demangle an Itanium ABI symbol name.
 * @param name View of the NUL-terminated symbol name, mangled or plain; the
 *             view must cover the whole name.
 * @return Demangled text allocated with malloc(), or nullptr when the name is
 *         not mangled or the toolchain has no Itanium ABI demangler. The caller
 *         owns the result and releases it with std::free().
 * @details Demangling is best effort: encodings the C++ ABI runtime demangler
 *          does not support (for example GCC's class-type non-type template
 *          arguments) keep their raw spelling. Some symbol producers strip
 *          the leading underscore, so the prefixed spelling is also supported.
 * @note This header only declares the container it uses; the caller's
 *       translation unit must also provide the container definitions, for
 *       example by including container/string.hh and container/cstring_view.hh
 *       or stacktrace/stacktrace.hh.
 * @note Itanium ABI consumers must link the C++ ABI runtime for
 *       __cxa_demangle; builds that omit it (for example -nostdlib++) must not
 *       include this header or the stacktrace backends that use it.
 */
[[nodiscard]]
inline auto demangle_symbol_name([[maybe_unused]] ::pltxt2htm::container::CStringView name) noexcept -> char* {
#if defined(__GXX_ABI_VERSION) && !defined(_MSC_VER) && __has_include(<cxxabi.h>)
    // __cxa_demangle also accepts type encodings such as "i" (int).
    // Only try external names, including those missing their leading underscore.
    auto const* symbol = name.c_str();
    int status{};
    if (name.size() >= 2 && symbol[0] == '_' && symbol[1] == 'Z') {
        return ::abi::__cxa_demangle(symbol, nullptr, nullptr, ::std::addressof(status));
    }
    if (name.size() == 0 || symbol[0] != 'Z') {
        return nullptr;
    }
    ::pltxt2htm::container::String prefixed{"_"};
    prefixed.append(name.c_str(), name.c_str() + name.size());
    return ::abi::__cxa_demangle(prefixed.c_str(), nullptr, nullptr, ::std::addressof(status));
#else
    return nullptr;
#endif
}

} // namespace pltxt2htm::details
