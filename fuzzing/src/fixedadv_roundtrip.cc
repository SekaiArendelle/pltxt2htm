// Roundtrip / idempotency fuzzer for pltxt2fixedadv_html.
//
// The pltext-to-HTML converter also accepts inline HTML as input, so its
// output can be fed back as input for a second pass.  If the conversion is
// idempotent, the two passes should produce identical HTML:
//
//   f(pltext) == f(f(pltext))
//
// A mismatch indicates either:
//   - XSS-like problems: content "leaks" through differently on the second pass
//   - Incomplete HTML syntax support: the parser does not fully understand the
//     HTML that the backend itself emits
//
// Both cases need fixing, so we abort to let libFuzzer save the input.

#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fast_io/fast_io.h>
#include <pltxt2htm/pltxt2htm.hh>
#include <pltxt2htm/details/parser/html_parser.hh>

namespace {

constexpr void append_hex_bytes(::pltxt2htm::container::U8String& output, ::std::uint8_t const* const data,
                                ::std::size_t const size) noexcept {
    constexpr ::pltxt2htm::container::U8StringView hex_digits{u8"0123456789abcdef"};
    output.reserve(output.size() + size * 3);
    for (::std::size_t index{}; index < size; ++index) {
        if (index != 0) {
            output.push_back(u8' ');
        }
        auto const byte = data[index];
        output.push_back(hex_digits[byte >> 4]);
        output.push_back(hex_digits[byte & 0x0FU]);
    }
}

} // namespace

extern "C" int LLVMFuzzerTestOneInput(::std::uint8_t const* const data, ::std::size_t const size) noexcept {
    ::pltxt2htm::container::U8String str(size + 1);
    ::std::memcpy(str.data(), data, size);

    auto html1_ast = ::pltxt2htm::parse_pltxt(::pltxt2htm::container::U8StringView{str});
    ::pltxt2htm::optimize_ast(html1_ast);
    auto const html1 = ::pltxt2htm::details::plweb_text_backend<::pltxt2htm::details::PlWebTextBackendMode::roundtrip>(
        html1_ast, u8"https://plweb.turtlesim.com", u8"_", u8"_", u8"_", u8"_");

    auto const html2_ast = ::pltxt2htm::details::parse_pltxt_html(::pltxt2htm::container::U8StringView{html1});
    auto const html2 =
        ::pltxt2htm::details::plweb_text_backend<::pltxt2htm::details::PlWebTextBackendMode::fixedadv_html>(
            html2_ast, u8"_", u8"_", u8"_", u8"_", u8"_");

    if (html1 != html2) {
        ::pltxt2htm::container::U8String original_bytes{};
        append_hex_bytes(original_bytes, data, size);
        ::fast_io::perr(::fast_io::u8c_stderr(),
                        u8"Mismatch detected in roundtrip conversion:\n"
                        u8"Original pltext: ",
                        str,
                        u8"\n"
                        u8"Original input bytes: ",
                        original_bytes,
                        u8"\n"
                        u8"First pass HTML: ",
                        html1,
                        u8"\n"
                        u8"Second pass HTML: ",
                        html2, u8"\n");
        ::std::fflush(stderr);
        ::std::abort();
    }

    return 0;
}
