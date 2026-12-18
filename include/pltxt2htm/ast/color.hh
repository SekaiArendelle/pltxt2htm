/**
 * @file color.hh
 * @brief A validated CSS/TMP color value stored as packed RGBA.
 * @details Color syntax accepts CSS named colors (case-insensitively), `transparent`, and
 *          #RGB, #RGBA, #RRGGBB, or #RRGGBBAA hexadecimal literals. Named colors are
 *          normalized to their standard sRGB values so backends can serialize a spelling
 *          supported by their target renderer.
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include "../container/array.hh"
#include "../container/optional.hh"
#include "../container/string.hh"
#include "../container/string_view.hh"
#include "../details/ascii.hh"

namespace pltxt2htm {

struct ColorInitResult;

/**
 * @brief An sRGB color, stored as a packed `0xRRGGBBAA` integer.
 * @details The CSS named-color set and `transparent` are normalized to sRGB RGBA values. This makes differently
 *          spelled colors compare by value and lets each backend emit a target-appropriate representation.
 *          Hexadecimal input accepts 3/4/6/8 digits.
 */
class Color {
    struct NamedColor {
        ::pltxt2htm::container::U8StringView name;
        ::std::uint32_t rgba;
    };

    static constexpr auto named_colors = ::pltxt2htm::container::Array{
        NamedColor{.name = u8"aliceblue", .rgba = 0xF0F8FFFFU},
        NamedColor{.name = u8"antiquewhite", .rgba = 0xFAEBD7FFU},
        NamedColor{.name = u8"aqua", .rgba = 0x00FFFFFFU},
        NamedColor{.name = u8"aquamarine", .rgba = 0x7FFFD4FFU},
        NamedColor{.name = u8"azure", .rgba = 0xF0FFFFFFU},
        NamedColor{.name = u8"beige", .rgba = 0xF5F5DCFFU},
        NamedColor{.name = u8"bisque", .rgba = 0xFFE4C4FFU},
        NamedColor{.name = u8"black", .rgba = 0x000000FFU},
        NamedColor{.name = u8"blanchedalmond", .rgba = 0xFFEBCDFFU},
        NamedColor{.name = u8"blue", .rgba = 0x0000FFFFU},
        NamedColor{.name = u8"blueviolet", .rgba = 0x8A2BE2FFU},
        NamedColor{.name = u8"brown", .rgba = 0xA52A2AFFU},
        NamedColor{.name = u8"burlywood", .rgba = 0xDEB887FFU},
        NamedColor{.name = u8"cadetblue", .rgba = 0x5F9EA0FFU},
        NamedColor{.name = u8"chartreuse", .rgba = 0x7FFF00FFU},
        NamedColor{.name = u8"chocolate", .rgba = 0xD2691EFFU},
        NamedColor{.name = u8"coral", .rgba = 0xFF7F50FFU},
        NamedColor{.name = u8"cornflowerblue", .rgba = 0x6495EDFFU},
        NamedColor{.name = u8"cornsilk", .rgba = 0xFFF8DCFFU},
        NamedColor{.name = u8"crimson", .rgba = 0xDC143CFFU},
        NamedColor{.name = u8"cyan", .rgba = 0x00FFFFFFU},
        NamedColor{.name = u8"darkblue", .rgba = 0x00008BFFU},
        NamedColor{.name = u8"darkcyan", .rgba = 0x008B8BFFU},
        NamedColor{.name = u8"darkgoldenrod", .rgba = 0xB8860BFFU},
        NamedColor{.name = u8"darkgray", .rgba = 0xA9A9A9FFU},
        NamedColor{.name = u8"darkgreen", .rgba = 0x006400FFU},
        NamedColor{.name = u8"darkgrey", .rgba = 0xA9A9A9FFU},
        NamedColor{.name = u8"darkkhaki", .rgba = 0xBDB76BFFU},
        NamedColor{.name = u8"darkmagenta", .rgba = 0x8B008BFFU},
        NamedColor{.name = u8"darkolivegreen", .rgba = 0x556B2FFFU},
        NamedColor{.name = u8"darkorange", .rgba = 0xFF8C00FFU},
        NamedColor{.name = u8"darkorchid", .rgba = 0x9932CCFFU},
        NamedColor{.name = u8"darkred", .rgba = 0x8B0000FFU},
        NamedColor{.name = u8"darksalmon", .rgba = 0xE9967AFFU},
        NamedColor{.name = u8"darkseagreen", .rgba = 0x8FBC8FFFU},
        NamedColor{.name = u8"darkslateblue", .rgba = 0x483D8BFFU},
        NamedColor{.name = u8"darkslategray", .rgba = 0x2F4F4FFFU},
        NamedColor{.name = u8"darkslategrey", .rgba = 0x2F4F4FFFU},
        NamedColor{.name = u8"darkturquoise", .rgba = 0x00CED1FFU},
        NamedColor{.name = u8"darkviolet", .rgba = 0x9400D3FFU},
        NamedColor{.name = u8"deeppink", .rgba = 0xFF1493FFU},
        NamedColor{.name = u8"deepskyblue", .rgba = 0x00BFFFFFU},
        NamedColor{.name = u8"dimgray", .rgba = 0x696969FFU},
        NamedColor{.name = u8"dimgrey", .rgba = 0x696969FFU},
        NamedColor{.name = u8"dodgerblue", .rgba = 0x1E90FFFFU},
        NamedColor{.name = u8"firebrick", .rgba = 0xB22222FFU},
        NamedColor{.name = u8"floralwhite", .rgba = 0xFFFAF0FFU},
        NamedColor{.name = u8"forestgreen", .rgba = 0x228B22FFU},
        NamedColor{.name = u8"fuchsia", .rgba = 0xFF00FFFFU},
        NamedColor{.name = u8"gainsboro", .rgba = 0xDCDCDCFFU},
        NamedColor{.name = u8"ghostwhite", .rgba = 0xF8F8FFFFU},
        NamedColor{.name = u8"goldenrod", .rgba = 0xDAA520FFU},
        NamedColor{.name = u8"gold", .rgba = 0xFFD700FFU},
        NamedColor{.name = u8"gray", .rgba = 0x808080FFU},
        NamedColor{.name = u8"green", .rgba = 0x008000FFU},
        NamedColor{.name = u8"greenyellow", .rgba = 0xADFF2FFFU},
        NamedColor{.name = u8"grey", .rgba = 0x808080FFU},
        NamedColor{.name = u8"honeydew", .rgba = 0xF0FFF0FFU},
        NamedColor{.name = u8"hotpink", .rgba = 0xFF69B4FFU},
        NamedColor{.name = u8"indianred", .rgba = 0xCD5C5CFFU},
        NamedColor{.name = u8"indigo", .rgba = 0x4B0082FFU},
        NamedColor{.name = u8"ivory", .rgba = 0xFFFFF0FFU},
        NamedColor{.name = u8"khaki", .rgba = 0xF0E68CFFU},
        NamedColor{.name = u8"lavenderblush", .rgba = 0xFFF0F5FFU},
        NamedColor{.name = u8"lavender", .rgba = 0xE6E6FAFFU},
        NamedColor{.name = u8"lawngreen", .rgba = 0x7CFC00FFU},
        NamedColor{.name = u8"lemonchiffon", .rgba = 0xFFFACDFFU},
        NamedColor{.name = u8"lightblue", .rgba = 0xADD8E6FFU},
        NamedColor{.name = u8"lightcoral", .rgba = 0xF08080FFU},
        NamedColor{.name = u8"lightcyan", .rgba = 0xE0FFFFFFU},
        NamedColor{.name = u8"lightgoldenrodyellow", .rgba = 0xFAFAD2FFU},
        NamedColor{.name = u8"lightgray", .rgba = 0xD3D3D3FFU},
        NamedColor{.name = u8"lightgreen", .rgba = 0x90EE90FFU},
        NamedColor{.name = u8"lightgrey", .rgba = 0xD3D3D3FFU},
        NamedColor{.name = u8"lightpink", .rgba = 0xFFB6C1FFU},
        NamedColor{.name = u8"lightsalmon", .rgba = 0xFFA07AFFU},
        NamedColor{.name = u8"lightseagreen", .rgba = 0x20B2AAFFU},
        NamedColor{.name = u8"lightskyblue", .rgba = 0x87CEFAFFU},
        NamedColor{.name = u8"lightslategray", .rgba = 0x778899FFU},
        NamedColor{.name = u8"lightslategrey", .rgba = 0x778899FFU},
        NamedColor{.name = u8"lightsteelblue", .rgba = 0xB0C4DEFFU},
        NamedColor{.name = u8"lightyellow", .rgba = 0xFFFFE0FFU},
        NamedColor{.name = u8"lime", .rgba = 0x00FF00FFU},
        NamedColor{.name = u8"limegreen", .rgba = 0x32CD32FFU},
        NamedColor{.name = u8"linen", .rgba = 0xFAF0E6FFU},
        NamedColor{.name = u8"magenta", .rgba = 0xFF00FFFFU},
        NamedColor{.name = u8"maroon", .rgba = 0x800000FFU},
        NamedColor{.name = u8"mediumaquamarine", .rgba = 0x66CDAAFFU},
        NamedColor{.name = u8"mediumblue", .rgba = 0x0000CDFFU},
        NamedColor{.name = u8"mediumorchid", .rgba = 0xBA55D3FFU},
        NamedColor{.name = u8"mediumpurple", .rgba = 0x9370DBFFU},
        NamedColor{.name = u8"mediumseagreen", .rgba = 0x3CB371FFU},
        NamedColor{.name = u8"mediumslateblue", .rgba = 0x7B68EEFFU},
        NamedColor{.name = u8"mediumspringgreen", .rgba = 0x00FA9AFFU},
        NamedColor{.name = u8"mediumturquoise", .rgba = 0x48D1CCFFU},
        NamedColor{.name = u8"mediumvioletred", .rgba = 0xC71585FFU},
        NamedColor{.name = u8"midnightblue", .rgba = 0x191970FFU},
        NamedColor{.name = u8"mintcream", .rgba = 0xF5FFFAFFU},
        NamedColor{.name = u8"mistyrose", .rgba = 0xFFE4E1FFU},
        NamedColor{.name = u8"moccasin", .rgba = 0xFFE4B5FFU},
        NamedColor{.name = u8"navajowhite", .rgba = 0xFFDEADFFU},
        NamedColor{.name = u8"navy", .rgba = 0x000080FFU},
        NamedColor{.name = u8"oldlace", .rgba = 0xFDF5E6FFU},
        NamedColor{.name = u8"olive", .rgba = 0x808000FFU},
        NamedColor{.name = u8"olivedrab", .rgba = 0x6B8E23FFU},
        NamedColor{.name = u8"orange", .rgba = 0xFFA500FFU},
        NamedColor{.name = u8"orangered", .rgba = 0xFF4500FFU},
        NamedColor{.name = u8"orchid", .rgba = 0xDA70D6FFU},
        NamedColor{.name = u8"palegoldenrod", .rgba = 0xEEE8AAFFU},
        NamedColor{.name = u8"palegreen", .rgba = 0x98FB98FFU},
        NamedColor{.name = u8"paleturquoise", .rgba = 0xAFEEEEFFU},
        NamedColor{.name = u8"palevioletred", .rgba = 0xDB7093FFU},
        NamedColor{.name = u8"papayawhip", .rgba = 0xFFEFD5FFU},
        NamedColor{.name = u8"peachpuff", .rgba = 0xFFDAB9FFU},
        NamedColor{.name = u8"peru", .rgba = 0xCD853FFFU},
        NamedColor{.name = u8"pink", .rgba = 0xFFC0CBFFU},
        NamedColor{.name = u8"plum", .rgba = 0xDDA0DDFFU},
        NamedColor{.name = u8"powderblue", .rgba = 0xB0E0E6FFU},
        NamedColor{.name = u8"purple", .rgba = 0x800080FFU},
        NamedColor{.name = u8"rebeccapurple", .rgba = 0x663399FFU},
        NamedColor{.name = u8"red", .rgba = 0xFF0000FFU},
        NamedColor{.name = u8"rosybrown", .rgba = 0xBC8F8FFFU},
        NamedColor{.name = u8"royalblue", .rgba = 0x4169E1FFU},
        NamedColor{.name = u8"saddlebrown", .rgba = 0x8B4513FFU},
        NamedColor{.name = u8"salmon", .rgba = 0xFA8072FFU},
        NamedColor{.name = u8"sandybrown", .rgba = 0xF4A460FFU},
        NamedColor{.name = u8"seagreen", .rgba = 0x2E8B57FFU},
        NamedColor{.name = u8"seashell", .rgba = 0xFFF5EEFFU},
        NamedColor{.name = u8"sienna", .rgba = 0xA0522DFFU},
        NamedColor{.name = u8"silver", .rgba = 0xC0C0C0FFU},
        NamedColor{.name = u8"skyblue", .rgba = 0x87CEEBFFU},
        NamedColor{.name = u8"slateblue", .rgba = 0x6A5ACDFFU},
        NamedColor{.name = u8"slategray", .rgba = 0x708090FFU},
        NamedColor{.name = u8"slategrey", .rgba = 0x708090FFU},
        NamedColor{.name = u8"snow", .rgba = 0xFFFAFAFFU},
        NamedColor{.name = u8"springgreen", .rgba = 0x00FF7FFFU},
        NamedColor{.name = u8"steelblue", .rgba = 0x4682B4FFU},
        NamedColor{.name = u8"tan", .rgba = 0xD2B48CFFU},
        NamedColor{.name = u8"teal", .rgba = 0x008080FFU},
        NamedColor{.name = u8"thistle", .rgba = 0xD8BFD8FFU},
        NamedColor{.name = u8"tomato", .rgba = 0xFF6347FFU},
        NamedColor{.name = u8"turquoise", .rgba = 0x40E0D0FFU},
        NamedColor{.name = u8"violet", .rgba = 0xEE82EEFFU},
        NamedColor{.name = u8"wheat", .rgba = 0xF5DEB3FFU},
        NamedColor{.name = u8"white", .rgba = 0xFFFFFFFFU},
        NamedColor{.name = u8"whitesmoke", .rgba = 0xF5F5F5FFU},
        NamedColor{.name = u8"yellow", .rgba = 0xFFFF00FFU},
        NamedColor{.name = u8"yellowgreen", .rgba = 0x9ACD32FFU},
    };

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
     * @brief Parse a CSS color prefix: a named color, `transparent`, or a hexadecimal color.
     * @return The parsed color and number of consumed characters, or nullopt if no color starts the input.
     */
    [[nodiscard]]
    static constexpr auto try_init(::pltxt2htm::container::U8StringView value) noexcept
        -> ::pltxt2htm::container::Optional<ColorInitResult>;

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
    constexpr auto operator==(this Color const& self, Color const& other) noexcept -> bool = default;
};

struct ColorInitResult {
    ::std::size_t advance_count;
    Color color;
};

constexpr auto Color::try_init(::pltxt2htm::container::U8StringView value) noexcept
    -> ::pltxt2htm::container::Optional<ColorInitResult> {
    if (value.is_empty()) {
        return ::pltxt2htm::container::nullopt;
    }

    if (value[0] == u8'#') {
        ::std::uint8_t digits[8]{};
        ::std::size_t digit_count{};
        while (digit_count < 8 && digit_count + 1 < value.size()) {
            auto const digit = Color::hex_digit(value[digit_count + 1]);
            if (digit == 0xFFU) {
                break;
            }
            digits[digit_count] = digit;
            ++digit_count;
        }
        if (digit_count == 8 && digit_count + 1 < value.size() && Color::hex_digit(value[digit_count + 1]) != 0xFFU) {
            return ::pltxt2htm::container::nullopt;
        }
        if (digit_count != 3 && digit_count != 4 && digit_count != 6 && digit_count != 8) {
            return ::pltxt2htm::container::nullopt;
        }

        bool const short_form = digit_count == 3 || digit_count == 4;
        bool const has_alpha = digit_count == 4 || digit_count == 8;
        auto const channel_count = has_alpha ? 4U : 3U;
        ::std::uint32_t rgba_value{};
        for (::std::size_t index{}; index < channel_count; ++index) {
            auto channel = static_cast<::std::uint8_t>(digits[short_form ? index : index * 2] << 4);
            if (short_form) {
                channel = static_cast<::std::uint8_t>(channel | digits[index]);
            }
            else {
                channel = static_cast<::std::uint8_t>(channel | digits[index * 2 + 1]);
            }
            rgba_value = (rgba_value << 8) | channel;
        }
        if (has_alpha == false) {
            rgba_value = (rgba_value << 8) | 0xFFU;
        }
        return ColorInitResult{.advance_count = digit_count + 1, .color = Color{rgba_value}};
    }

    constexpr auto transparent_name = ::pltxt2htm::container::U8StringView{u8"transparent"};
    if (value.size() >= transparent_name.size() &&
        Color::equal_ascii_case_insensitive(value.subview(0, transparent_name.size()), transparent_name) &&
        (value.size() == transparent_name.size() ||
         ::pltxt2htm::details::is_ascii_alpha(value[transparent_name.size()]) == false)) {
        return ColorInitResult{.advance_count = transparent_name.size(), .color = Color{0x00000000U}};
    }
    for (auto const& named_color : named_colors) {
        auto const name_size = named_color.name.size();
        if (value.size() < name_size ||
            Color::equal_ascii_case_insensitive(value.subview(0, name_size), named_color.name) == false) {
            continue;
        }
        if (value.size() > name_size && ::pltxt2htm::details::is_ascii_alpha(value[name_size])) {
            continue;
        }
        return ColorInitResult{.advance_count = name_size, .color = Color{named_color.rgba}};
    }
    return ::pltxt2htm::container::nullopt;
}

} // namespace pltxt2htm
