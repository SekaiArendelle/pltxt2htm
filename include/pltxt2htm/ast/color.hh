/**
 * @file color.hh
 * @brief A validated CSS/TMP color value stored as packed RGBA.
 * @details Color syntax accepts CSS named colors (case-insensitively), `transparent`, and
 *          #RGB, #RGBA, #RRGGBB, or #RRGGBBAA hexadecimal literals. Named colors are
 *          normalized to their standard sRGB values so backends can serialize a spelling
 *          supported by their target renderer.
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include "../container/optional.hh"
#include "../container/string.hh"
#include "../container/string_view.hh"

namespace pltxt2htm::details {

struct NamedColor {
    ::pltxt2htm::container::U8StringView name;
    ::std::uint32_t rgba;

    constexpr NamedColor(::pltxt2htm::container::U8StringView const name_, ::std::uint32_t const rgba_) noexcept
        : name{name_},
          rgba{rgba_} {
    }
};

inline constexpr ::std::array named_colors{
    NamedColor{u8"aliceblue", 0xF0F8FFFFU},
    NamedColor{u8"antiquewhite", 0xFAEBD7FFU},
    NamedColor{u8"aqua", 0x00FFFFFFU},
    NamedColor{u8"aquamarine", 0x7FFFD4FFU},
    NamedColor{u8"azure", 0xF0FFFFFFU},
    NamedColor{u8"beige", 0xF5F5DCFFU},
    NamedColor{u8"bisque", 0xFFE4C4FFU},
    NamedColor{u8"black", 0x000000FFU},
    NamedColor{u8"blanchedalmond", 0xFFEBCDFFU},
    NamedColor{u8"blue", 0x0000FFFFU},
    NamedColor{u8"blueviolet", 0x8A2BE2FFU},
    NamedColor{u8"brown", 0xA52A2AFFU},
    NamedColor{u8"burlywood", 0xDEB887FFU},
    NamedColor{u8"cadetblue", 0x5F9EA0FFU},
    NamedColor{u8"chartreuse", 0x7FFF00FFU},
    NamedColor{u8"chocolate", 0xD2691EFFU},
    NamedColor{u8"coral", 0xFF7F50FFU},
    NamedColor{u8"cornflowerblue", 0x6495EDFFU},
    NamedColor{u8"cornsilk", 0xFFF8DCFFU},
    NamedColor{u8"crimson", 0xDC143CFFU},
    NamedColor{u8"cyan", 0x00FFFFFFU},
    NamedColor{u8"darkblue", 0x00008BFFU},
    NamedColor{u8"darkcyan", 0x008B8BFFU},
    NamedColor{u8"darkgoldenrod", 0xB8860BFFU},
    NamedColor{u8"darkgray", 0xA9A9A9FFU},
    NamedColor{u8"darkgreen", 0x006400FFU},
    NamedColor{u8"darkgrey", 0xA9A9A9FFU},
    NamedColor{u8"darkkhaki", 0xBDB76BFFU},
    NamedColor{u8"darkmagenta", 0x8B008BFFU},
    NamedColor{u8"darkolivegreen", 0x556B2FFFU},
    NamedColor{u8"darkorange", 0xFF8C00FFU},
    NamedColor{u8"darkorchid", 0x9932CCFFU},
    NamedColor{u8"darkred", 0x8B0000FFU},
    NamedColor{u8"darksalmon", 0xE9967AFFU},
    NamedColor{u8"darkseagreen", 0x8FBC8FFFU},
    NamedColor{u8"darkslateblue", 0x483D8BFFU},
    NamedColor{u8"darkslategray", 0x2F4F4FFFU},
    NamedColor{u8"darkslategrey", 0x2F4F4FFFU},
    NamedColor{u8"darkturquoise", 0x00CED1FFU},
    NamedColor{u8"darkviolet", 0x9400D3FFU},
    NamedColor{u8"deeppink", 0xFF1493FFU},
    NamedColor{u8"deepskyblue", 0x00BFFFFFU},
    NamedColor{u8"dimgray", 0x696969FFU},
    NamedColor{u8"dimgrey", 0x696969FFU},
    NamedColor{u8"dodgerblue", 0x1E90FFFFU},
    NamedColor{u8"firebrick", 0xB22222FFU},
    NamedColor{u8"floralwhite", 0xFFFAF0FFU},
    NamedColor{u8"forestgreen", 0x228B22FFU},
    NamedColor{u8"fuchsia", 0xFF00FFFFU},
    NamedColor{u8"gainsboro", 0xDCDCDCFFU},
    NamedColor{u8"ghostwhite", 0xF8F8FFFFU},
    NamedColor{u8"goldenrod", 0xDAA520FFU},
    NamedColor{u8"gold", 0xFFD700FFU},
    NamedColor{u8"gray", 0x808080FFU},
    NamedColor{u8"green", 0x008000FFU},
    NamedColor{u8"greenyellow", 0xADFF2FFFU},
    NamedColor{u8"grey", 0x808080FFU},
    NamedColor{u8"honeydew", 0xF0FFF0FFU},
    NamedColor{u8"hotpink", 0xFF69B4FFU},
    NamedColor{u8"indianred", 0xCD5C5CFFU},
    NamedColor{u8"indigo", 0x4B0082FFU},
    NamedColor{u8"ivory", 0xFFFFF0FFU},
    NamedColor{u8"khaki", 0xF0E68CFFU},
    NamedColor{u8"lavenderblush", 0xFFF0F5FFU},
    NamedColor{u8"lavender", 0xE6E6FAFFU},
    NamedColor{u8"lawngreen", 0x7CFC00FFU},
    NamedColor{u8"lemonchiffon", 0xFFFACDFFU},
    NamedColor{u8"lightblue", 0xADD8E6FFU},
    NamedColor{u8"lightcoral", 0xF08080FFU},
    NamedColor{u8"lightcyan", 0xE0FFFFFFU},
    NamedColor{u8"lightgoldenrodyellow", 0xFAFAD2FFU},
    NamedColor{u8"lightgray", 0xD3D3D3FFU},
    NamedColor{u8"lightgreen", 0x90EE90FFU},
    NamedColor{u8"lightgrey", 0xD3D3D3FFU},
    NamedColor{u8"lightpink", 0xFFB6C1FFU},
    NamedColor{u8"lightsalmon", 0xFFA07AFFU},
    NamedColor{u8"lightseagreen", 0x20B2AAFFU},
    NamedColor{u8"lightskyblue", 0x87CEFAFFU},
    NamedColor{u8"lightslategray", 0x778899FFU},
    NamedColor{u8"lightslategrey", 0x778899FFU},
    NamedColor{u8"lightsteelblue", 0xB0C4DEFFU},
    NamedColor{u8"lightyellow", 0xFFFFE0FFU},
    NamedColor{u8"lime", 0x00FF00FFU},
    NamedColor{u8"limegreen", 0x32CD32FFU},
    NamedColor{u8"linen", 0xFAF0E6FFU},
    NamedColor{u8"magenta", 0xFF00FFFFU},
    NamedColor{u8"maroon", 0x800000FFU},
    NamedColor{u8"mediumaquamarine", 0x66CDAAFFU},
    NamedColor{u8"mediumblue", 0x0000CDFFU},
    NamedColor{u8"mediumorchid", 0xBA55D3FFU},
    NamedColor{u8"mediumpurple", 0x9370DBFFU},
    NamedColor{u8"mediumseagreen", 0x3CB371FFU},
    NamedColor{u8"mediumslateblue", 0x7B68EEFFU},
    NamedColor{u8"mediumspringgreen", 0x00FA9AFFU},
    NamedColor{u8"mediumturquoise", 0x48D1CCFFU},
    NamedColor{u8"mediumvioletred", 0xC71585FFU},
    NamedColor{u8"midnightblue", 0x191970FFU},
    NamedColor{u8"mintcream", 0xF5FFFAFFU},
    NamedColor{u8"mistyrose", 0xFFE4E1FFU},
    NamedColor{u8"moccasin", 0xFFE4B5FFU},
    NamedColor{u8"navajowhite", 0xFFDEADFFU},
    NamedColor{u8"navy", 0x000080FFU},
    NamedColor{u8"oldlace", 0xFDF5E6FFU},
    NamedColor{u8"olive", 0x808000FFU},
    NamedColor{u8"olivedrab", 0x6B8E23FFU},
    NamedColor{u8"orange", 0xFFA500FFU},
    NamedColor{u8"orangered", 0xFF4500FFU},
    NamedColor{u8"orchid", 0xDA70D6FFU},
    NamedColor{u8"palegoldenrod", 0xEEE8AAFFU},
    NamedColor{u8"palegreen", 0x98FB98FFU},
    NamedColor{u8"paleturquoise", 0xAFEEEEFFU},
    NamedColor{u8"palevioletred", 0xDB7093FFU},
    NamedColor{u8"papayawhip", 0xFFEFD5FFU},
    NamedColor{u8"peachpuff", 0xFFDAB9FFU},
    NamedColor{u8"peru", 0xCD853FFFU},
    NamedColor{u8"pink", 0xFFC0CBFFU},
    NamedColor{u8"plum", 0xDDA0DDFFU},
    NamedColor{u8"powderblue", 0xB0E0E6FFU},
    NamedColor{u8"purple", 0x800080FFU},
    NamedColor{u8"rebeccapurple", 0x663399FFU},
    NamedColor{u8"red", 0xFF0000FFU},
    NamedColor{u8"rosybrown", 0xBC8F8FFFU},
    NamedColor{u8"royalblue", 0x4169E1FFU},
    NamedColor{u8"saddlebrown", 0x8B4513FFU},
    NamedColor{u8"salmon", 0xFA8072FFU},
    NamedColor{u8"sandybrown", 0xF4A460FFU},
    NamedColor{u8"seagreen", 0x2E8B57FFU},
    NamedColor{u8"seashell", 0xFFF5EEFFU},
    NamedColor{u8"sienna", 0xA0522DFFU},
    NamedColor{u8"silver", 0xC0C0C0FFU},
    NamedColor{u8"skyblue", 0x87CEEBFFU},
    NamedColor{u8"slateblue", 0x6A5ACDFFU},
    NamedColor{u8"slategray", 0x708090FFU},
    NamedColor{u8"slategrey", 0x708090FFU},
    NamedColor{u8"snow", 0xFFFAFAFFU},
    NamedColor{u8"springgreen", 0x00FF7FFFU},
    NamedColor{u8"steelblue", 0x4682B4FFU},
    NamedColor{u8"tan", 0xD2B48CFFU},
    NamedColor{u8"teal", 0x008080FFU},
    NamedColor{u8"thistle", 0xD8BFD8FFU},
    NamedColor{u8"tomato", 0xFF6347FFU},
    NamedColor{u8"turquoise", 0x40E0D0FFU},
    NamedColor{u8"violet", 0xEE82EEFFU},
    NamedColor{u8"wheat", 0xF5DEB3FFU},
    NamedColor{u8"white", 0xFFFFFFFFU},
    NamedColor{u8"whitesmoke", 0xF5F5F5FFU},
    NamedColor{u8"yellow", 0xFFFF00FFU},
    NamedColor{u8"yellowgreen", 0x9ACD32FFU},
};

} // namespace pltxt2htm::details

namespace pltxt2htm {

/**
 * @brief An sRGB color, stored as a packed `0xRRGGBBAA` integer.
 * @details The CSS named-color set and `transparent` are normalized to sRGB RGBA values. This makes differently
 *          spelled colors compare by value and lets each backend emit a target-appropriate representation.
 *          Hexadecimal input accepts 3/4/6/8 digits.
 */
class Color {
    ::std::uint32_t rgba{0x000000FFU};

    [[nodiscard]]
    static constexpr auto hex_digit(char8_t const chr) noexcept -> ::std::uint8_t {
        if (chr >= u8'0' && chr <= u8'9') {
            return static_cast<::std::uint8_t>(chr - u8'0');
        }
        if (chr >= u8'a' && chr <= u8'f') {
            return static_cast<::std::uint8_t>(chr - u8'a' + 10);
        }
        if (chr >= u8'A' && chr <= u8'F') {
            return static_cast<::std::uint8_t>(chr - u8'A' + 10);
        }
        return 0xFFU;
    }

    [[nodiscard]]
    static constexpr auto equal_ascii_case_insensitive(::pltxt2htm::container::U8StringView lhs,
                                                       ::pltxt2htm::container::U8StringView rhs) noexcept -> bool {
        if (lhs.size() != rhs.size()) {
            return false;
        }
        for (::std::size_t index{}; index < lhs.size(); ++index) {
            auto chr = lhs[index];
            if (chr >= u8'A' && chr <= u8'Z') {
                chr = static_cast<char8_t>(chr - u8'A' + u8'a');
            }
            if (chr != rhs[index]) {
                return false;
            }
        }
        return true;
    }

    constexpr explicit Color(::std::uint32_t const rgba_) noexcept
        : rgba(rgba_) {
    }

public:
    constexpr Color() noexcept = default;

    /**
     * @brief Parse a CSS named color, `transparent`, or a 3/4/6/8-digit hexadecimal color.
     * @return The parsed color, or nullopt if the spelling is not supported.
     */
    [[nodiscard]]
    static constexpr auto try_init(::pltxt2htm::container::U8StringView value) noexcept
        -> ::pltxt2htm::container::Optional<Color> {
        if (value.is_empty() == false && value[0] == u8'#') {
            auto const digits = value.subview(1);
            auto const digit_count = digits.size();
            if (digit_count != 3 && digit_count != 4 && digit_count != 6 && digit_count != 8) {
                return ::pltxt2htm::container::nullopt;
            }
            auto const short_form = digit_count == 3 || digit_count == 4;
            auto const has_alpha = digit_count == 4 || digit_count == 8;
            auto const channel_count = has_alpha ? 4U : 3U;
            ::std::uint32_t rgba_value{};
            for (::std::size_t index{}; index < channel_count; ++index) {
                auto const high = Color::hex_digit(digits[short_form ? index : index * 2]);
                if (high == 0xFFU) {
                    return ::pltxt2htm::container::nullopt;
                }
                auto channel = static_cast<::std::uint8_t>(high << 4);
                if (short_form) {
                    channel = static_cast<::std::uint8_t>(channel | high);
                }
                else {
                    auto const low = Color::hex_digit(digits[index * 2 + 1]);
                    if (low == 0xFFU) {
                        return ::pltxt2htm::container::nullopt;
                    }
                    channel = static_cast<::std::uint8_t>(channel | low);
                }
                rgba_value = (rgba_value << 8) | channel;
            }
            if (has_alpha == false) {
                rgba_value = (rgba_value << 8) | 0xFFU;
            }
            return Color{rgba_value};
        }

        if (Color::equal_ascii_case_insensitive(value, ::pltxt2htm::container::U8StringView{u8"transparent"})) {
            return Color{0x00000000U};
        }
        for (auto const& named_color : ::pltxt2htm::details::named_colors) {
            if (Color::equal_ascii_case_insensitive(value, named_color.name)) {
                return Color{named_color.rgba};
            }
        }
        return ::pltxt2htm::container::nullopt;
    }

    /**
     * @brief Construct an opaque sRGB color from red, green, and blue channels.
     */
    [[nodiscard]]
    static constexpr auto from_rgb(::std::uint8_t const red, ::std::uint8_t const green,
                                   ::std::uint8_t const blue) noexcept -> Color {
        return Color{(static_cast<::std::uint32_t>(red) << 24) | (static_cast<::std::uint32_t>(green) << 16) |
                     (static_cast<::std::uint32_t>(blue) << 8) | 0xFFU};
    }

    /**
     * @brief Construct an sRGB color from red, green, blue, and alpha channels.
     */
    [[nodiscard]]
    static constexpr auto from_rgba(::std::uint8_t const red, ::std::uint8_t const green, ::std::uint8_t const blue,
                                    ::std::uint8_t const alpha) noexcept -> Color {
        return Color{(static_cast<::std::uint32_t>(red) << 24) | (static_cast<::std::uint32_t>(green) << 16) |
                     (static_cast<::std::uint32_t>(blue) << 8) | alpha};
    }

    [[nodiscard]]
    constexpr auto get_rgba(this Color const& self) noexcept -> ::std::uint32_t {
        return self.rgba;
    }

    [[nodiscard]]
    constexpr auto get_css_name(this Color const& self) noexcept -> ::pltxt2htm::container::U8StringView {
        if (self.rgba == 0) {
            return ::pltxt2htm::container::U8StringView{u8"transparent"};
        }
        for (auto const& named_color : ::pltxt2htm::details::named_colors) {
            if (self.rgba == named_color.rgba) {
                return named_color.name;
            }
        }
        return {};
    }

    [[nodiscard]]
    constexpr auto to_hex_string(this Color const& self) noexcept -> ::pltxt2htm::container::U8String {
        constexpr auto hex_digits = ::pltxt2htm::container::U8StringView{u8"0123456789ABCDEF"};
        ::pltxt2htm::container::U8String result{};
        result.push_back(u8'#');
        constexpr ::std::uint8_t shifts[]{24, 16, 8};
        for (auto const shift : shifts) {
            auto const byte = static_cast<::std::uint8_t>((self.rgba >> shift) & 0xFFU);
            result.push_back(hex_digits[byte >> 4]);
            result.push_back(hex_digits[byte & 0x0FU]);
        }
        auto const alpha = static_cast<::std::uint8_t>(self.rgba & 0xFFU);
        if (alpha != 0xFFU) {
            result.push_back(hex_digits[alpha >> 4]);
            result.push_back(hex_digits[alpha & 0x0FU]);
        }
        return result;
    }

    [[nodiscard]]
    constexpr auto to_css_string(this Color const& self) noexcept -> ::pltxt2htm::container::U8String {
        auto const name = self.get_css_name();
        if (name.is_empty() == false) {
            return ::pltxt2htm::container::U8String{name};
        }
        return self.to_hex_string();
    }

    /**
     * @brief Return the numeric color spelling used by Unity TextMeshPro.
     * @details Hexadecimal output avoids relying on TMP's color-name table, which can differ from CSS.
     */
    [[nodiscard]]
    constexpr auto to_unity_string(this Color const& self) noexcept -> ::pltxt2htm::container::U8String {
        return self.to_hex_string();
    }

    [[nodiscard]]
    constexpr auto operator==(this Color const& self, Color const& other) noexcept -> bool = default;
};

} // namespace pltxt2htm
