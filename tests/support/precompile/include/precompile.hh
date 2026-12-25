#pragma once

#include <pltxt2htm/container/string.hh>

namespace pltxt2htm_test {

[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
auto inline_pltxt4unittest(::pltxt2htm::container::U8StringView) noexcept -> ::pltxt2htm::container::U8String;

[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
auto pltxt4htmlunittest(::pltxt2htm::container::U8StringView) noexcept -> ::pltxt2htm::container::U8String;

[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
auto pltxt2common_htmld(::pltxt2htm::container::U8StringView) noexcept -> ::pltxt2htm::container::U8String;

[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
auto pltxt2fixedadv_htmld(::pltxt2htm::container::U8StringView) noexcept -> ::pltxt2htm::container::U8String;

[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
auto pltxt2plunity_introduction(::pltxt2htm::container::U8StringView) noexcept -> ::pltxt2htm::container::U8String;
[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
auto pltxt2plunity_introduction(::pltxt2htm::container::U8StringView, ::pltxt2htm::container::U8StringView,
                                ::pltxt2htm::container::U8StringView, ::pltxt2htm::container::U8StringView,
                                ::pltxt2htm::container::U8StringView) noexcept -> ::pltxt2htm::container::U8String;

[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
auto pltxt2fixedadv_htmld(::pltxt2htm::container::U8StringView pltext, ::pltxt2htm::container::U8StringView host,
                          ::pltxt2htm::container::U8StringView project, ::pltxt2htm::container::U8StringView visitor,
                          ::pltxt2htm::container::U8StringView author, ::pltxt2htm::container::U8StringView coauthors)
    -> ::pltxt2htm::container::U8String;

[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
auto pltxt2roundtrip_htmld(::pltxt2htm::container::U8StringView pltext,
                           ::pltxt2htm::container::U8StringView host = u8"_",
                           ::pltxt2htm::container::U8StringView project = u8"_",
                           ::pltxt2htm::container::U8StringView visitor = u8"_",
                           ::pltxt2htm::container::U8StringView author = u8"_",
                           ::pltxt2htm::container::U8StringView coauthors = u8"_") noexcept
    -> ::pltxt2htm::container::U8String;

} // namespace pltxt2htm_test
