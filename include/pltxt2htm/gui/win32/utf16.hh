/** @file utf16.hh @brief Windows-only owning UTF-8 to UTF-16 conversion. */
#pragma once

#if defined(_WIN32) || defined(_WIN64)

    #include "../../details/utf8.hh"

namespace pltxt2htm::gui::win32 {

/// Replaces each invalid UTF-8 prefix (as defined by the library decoder) with
/// U+FFFD. Embedded NULs are preserved; callers pass an explicit length for text.
/// The result owns its storage and includes BasicString's trailing NUL.
[[nodiscard]]
constexpr auto to_utf16(::pltxt2htm::container::U8StringView text) noexcept -> ::pltxt2htm::container::WString {
    static_assert(sizeof(wchar_t) == 2);
    auto result = ::pltxt2htm::container::WString{};
    result.reserve(text.size());
    while (text.is_empty() == false) {
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(text);
        auto const scalar = decoded.valid ? decoded.code_point : char32_t{0xFFFD};
        if (scalar <= 0xFFFF) {
            result.push_back(static_cast<wchar_t>(scalar));
        }
        else {
            auto const pair = scalar - 0x10000;
            result.push_back(static_cast<wchar_t>(0xD800 + (pair >> 10)));
            result.push_back(static_cast<wchar_t>(0xDC00 + (pair & 0x3FF)));
        }
        text = text.subview(decoded.consumed_size);
    }
    return result;
}

} // namespace pltxt2htm::gui::win32

#endif
