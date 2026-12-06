#include <cstdlib>
#include <memory>
#include <pltxt2htm/container/array.hh>
#include <pltxt2htm/pltxt2htm.h>

#include "parsers.hh"
#include "python_abi.hh"

namespace pltxt2htm::py {

::_object* common_parser([[maybe_unused]] ::_object* self, ::_object* args, ::_object* kwargs) noexcept {
    constexpr auto kwlist = ::pltxt2htm::container::Array{"text", nullptr};
#ifndef NDEBUG
    char const* text = nullptr;
#else
    #if __has_cpp_attribute(indeterminate)
    char const* text [[indeterminate]];
    #else
    char const* text;
    #endif
#endif
    if (!::pltxt2htm_py_parse_tuple_and_keywords(args, kwargs, "s", kwlist.data(), ::std::addressof(text)))
        [[unlikely]] {
        return nullptr;
    }
    char8_t const* html = ::pltxt2htm::common_parser(reinterpret_cast<char8_t const*>(text));
    ::_object* result = ::pltxt2htm_py_unicode_from_string(reinterpret_cast<char const*>(html));
    ::free(static_cast<void*>(const_cast<char8_t*>(html)));
    return result;
}

::_object* fixedadv_parser([[maybe_unused]] ::_object* self, ::_object* args, ::_object* kwargs) noexcept {
    constexpr auto kwlist =
        ::pltxt2htm::container::Array{"text", "host", "project", "visitor", "author", "coauthors", nullptr};
#ifndef NDEBUG
    char const* text = nullptr;
    char const* host = nullptr;
    char const* project = nullptr;
    char const* visitor = nullptr;
    char const* author = nullptr;
    char const* coauthors = nullptr;
#else
    #if __has_cpp_attribute(indeterminate)
    char const* text [[indeterminate]];
    char const* host [[indeterminate]];
    char const* project [[indeterminate]];
    char const* visitor [[indeterminate]];
    char const* author [[indeterminate]];
    char const* coauthors [[indeterminate]];
    #else
    char const* text;
    char const* host;
    char const* project;
    char const* visitor;
    char const* author;
    char const* coauthors;
    #endif
#endif
    if (!::pltxt2htm_py_parse_tuple_and_keywords(args, kwargs, "ssssss", kwlist.data(), ::std::addressof(text),
                                                 ::std::addressof(host), ::std::addressof(project),
                                                 ::std::addressof(visitor), ::std::addressof(author),
                                                 ::std::addressof(coauthors))) [[unlikely]] {
        return nullptr;
    }
    char8_t const* html = ::pltxt2htm::fixedadv_parser(
        reinterpret_cast<char8_t const*>(text), reinterpret_cast<char8_t const*>(host),
        reinterpret_cast<char8_t const*>(project), reinterpret_cast<char8_t const*>(visitor),
        reinterpret_cast<char8_t const*>(author), reinterpret_cast<char8_t const*>(coauthors));
    ::_object* result = ::pltxt2htm_py_unicode_from_string(reinterpret_cast<char const*>(html));
    ::free(static_cast<void*>(const_cast<char8_t*>(html)));
    return result;
}

} // namespace pltxt2htm::py
