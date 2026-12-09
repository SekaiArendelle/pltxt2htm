/**
 * @file rich_text.hh
 * @brief Header-only rich-text layout over a platform-independent TextSurface.
 */

#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <limits>
#include <utility>

#include "geometry.hh"
#include "../ast/ast.hh"

namespace pltxt2htm::gui {

struct Font {
    ::pltxt2htm::container::U8StringView family{u8"sans-serif"};
    double size{16.0};
    bool bold{};
    bool italic{};

    [[nodiscard]]
    constexpr auto operator==(this Font const&, Font const&) noexcept -> bool = default;
};

struct Style {
    Font font{};
    Color foreground{};
    Color background{0, 0, 0, 0};
    bool underline{};
    bool strikethrough{};
    double baseline_shift{}; ///< Positive shifts upward, in device-independent units.
    ::pltxt2htm::container::U8StringView link{}; ///< Semantic URL, without HTML escaping.

    [[nodiscard]]
    constexpr auto operator==(this Style const&, Style const&) noexcept -> bool = default;
};

/// Advance width and distances above/below the baseline, including for empty text.
/// All fields returned by a surface must be finite and non-negative.
struct TextMetrics {
    double width{};
    double ascent{};
    double descent{};
    double line_gap{};
};

/**
 * @brief A synchronous, non-throwing drawing contract; no inheritance is required.
 * @details measure() shapes UTF-8 using the supplied font. draw_text() takes a baseline
 *          origin and paints glyphs in style.foreground with style.font. The renderer
 *          paints backgrounds, underlines and strikes separately, and has already applied
 *          baseline_shift to the origin. style.link is metadata for the host (for example,
 *          recording hit regions); the renderer never opens URLs. draw_rect() fills a
 *          rectangle, and draw_line() strokes a segment with the given color and thickness.
 *          Colors use straight alpha. All views passed to a surface are borrowed only for
 *          the duration of that call; a surface retaining text or URLs must copy them.
 */
template<typename Surface>
concept TextSurface = requires(Surface& surface, ::pltxt2htm::container::U8StringView text, Font const& font,
                               Style const& style, Point point, Rect rect, Color color) {
    { surface.measure(text, font) } noexcept -> ::std::same_as<TextMetrics>;
    { surface.draw_text(point, text, style) } noexcept -> ::std::same_as<void>;
    { surface.draw_rect(rect, color) } noexcept -> ::std::same_as<void>;
    { surface.draw_line(point, point, color, 1.0) } noexcept -> ::std::same_as<void>;
};

struct RenderOptions {
    Point origin{};
    Style style{};
    double max_width{}; ///< Zero means unbounded; otherwise the width used for alignment and margins.
    ::pltxt2htm::TextAlign align{::pltxt2htm::TextAlign::left};
    double line_spacing{1.0}; ///< Multiplier >= 1, applied to the measured line height.
    double list_indent{24.0};
    ::std::size_t tab_spaces{4}; ///< Tabs expand to this many ordinary spaces, not tab stops.
    Color link_color{0, 102, 204, 255};
    Color code_background{240, 240, 240, 255};
    ::pltxt2htm::container::U8StringView code_font_family{u8"monospace"};
};

struct RenderResult {
    Rect bounds{}; ///< Logical advance/line bounds, including indentation; not glyph ink bounds.
    ::std::size_t line_count{};
    ::std::size_t text_runs{}; ///< Number of draw_text calls.
};

namespace details {

[[nodiscard]]
constexpr auto ascii_lower(char8_t value) noexcept -> char8_t {
    return value >= u8'A' && value <= u8'Z' ? static_cast<char8_t>(value + (u8'a' - u8'A')) : value;
}

[[nodiscard]]
constexpr auto color_name_equal(::pltxt2htm::container::U8StringView left,
                                ::pltxt2htm::container::U8StringView right) noexcept -> bool {
    if (left.size() != right.size()) {
        return false;
    }
    for (::std::size_t index{}; index < left.size(); ++index) {
        if (::pltxt2htm::gui::details::ascii_lower(left[index]) != right[index]) {
            return false;
        }
    }
    return true;
}

[[nodiscard]]
constexpr auto hex_digit(char8_t value) noexcept -> int {
    if (value >= u8'0' && value <= u8'9') {
        return value - u8'0';
    }
    value = ::pltxt2htm::gui::details::ascii_lower(value);
    return value >= u8'a' && value <= u8'f' ? value - u8'a' + 10 : -1;
}

[[nodiscard]]
constexpr auto color_space(char8_t value) noexcept -> bool {
    return value == u8' ' || value == u8'\t' || value == u8'\r' || value == u8'\n';
}

} // namespace details

/**
 * @brief Parse #RGB, #RGBA, #RRGGBB or #RRGGBBAA (alpha is last), or a color name.
 * @details Names are ASCII case-insensitive: the CSS basic sixteen, grey, orange and
 *          transparent. Surrounding ASCII space/tab/CR/LF is ignored. Any other string,
 *          including malformed hex, returns fallback unchanged. No CSS functions are parsed.
 */
[[nodiscard]]
constexpr auto parse_color(::pltxt2htm::container::U8StringView text, Color fallback = {}) noexcept -> Color {
    while (text.is_empty() == false && ::pltxt2htm::gui::details::color_space(text.front())) {
        text = text.subview(1);
    }
    while (text.is_empty() == false && ::pltxt2htm::gui::details::color_space(text.back())) {
        text = text.subview(0, text.size() - 1);
    }
    if (text.is_empty()) {
        return fallback;
    }
    if (text.front() == u8'#') {
        text = text.subview(1);
        auto const short_form = text.size() == 3 || text.size() == 4;
        if (short_form == false && text.size() != 6 && text.size() != 8) {
            return fallback;
        }
        unsigned channels[4]{0, 0, 0, 255};
        auto const count = short_form ? text.size() : text.size() / 2;
        for (::std::size_t index{}; index < count; ++index) {
            auto const high = ::pltxt2htm::gui::details::hex_digit(text[index * (short_form ? 1 : 2)]);
            auto const low = short_form ? high : ::pltxt2htm::gui::details::hex_digit(text[index * 2 + 1]);
            if (high < 0 || low < 0) {
                return fallback;
            }
            channels[index] = static_cast<unsigned>(high * 16 + low);
        }
        return Color{static_cast<::std::uint_least8_t>(channels[0]), static_cast<::std::uint_least8_t>(channels[1]),
                     static_cast<::std::uint_least8_t>(channels[2]), static_cast<::std::uint_least8_t>(channels[3])};
    }

    struct NamedColor {
        ::pltxt2htm::container::U8StringView name;
        Color color;
    };

    constexpr NamedColor colors[]{
        {u8"black", {0, 0, 0}},         {u8"silver", {192, 192, 192}}, {u8"gray", {128, 128, 128}},
        {u8"white", {255, 255, 255}},   {u8"maroon", {128, 0, 0}},     {u8"red", {255, 0, 0}},
        {u8"purple", {128, 0, 128}},    {u8"fuchsia", {255, 0, 255}},  {u8"green", {0, 128, 0}},
        {u8"lime", {0, 255, 0}},        {u8"olive", {128, 128, 0}},    {u8"yellow", {255, 255, 0}},
        {u8"navy", {0, 0, 128}},        {u8"blue", {0, 0, 255}},       {u8"teal", {0, 128, 128}},
        {u8"aqua", {0, 255, 255}},      {u8"grey", {128, 128, 128}},   {u8"orange", {255, 165, 0}},
        {u8"transparent", {0, 0, 0, 0}}};
    for (auto const& entry : colors) {
        if (::pltxt2htm::gui::details::color_name_equal(text, entry.name)) {
            return entry.color;
        }
    }
    return fallback;
}

namespace details {

[[nodiscard]]
constexpr auto resolve_length(double value, ::pltxt2htm::Unit unit, double em, double percent_base) noexcept -> double {
    switch (unit) {
    case ::pltxt2htm::Unit::px: {
        return value;
    }
    case ::pltxt2htm::Unit::em: {
        return value * em;
    }
    case ::pltxt2htm::Unit::percent: {
        return value * percent_base / 100.0;
    }
    }
    return value;
}

[[nodiscard]]
constexpr auto sized_style(Style style, ::pltxt2htm::FontSize size) noexcept -> Style {
    style.font.size = (::std::min)(::pltxt2htm::FontSize::max_value,
                                   ::pltxt2htm::gui::details::resolve_length(size.get_value(), size.get_unit(),
                                                                             style.font.size, style.font.size));
    return style;
}

[[nodiscard]]
constexpr auto script_style(Style style, bool super) noexcept -> Style {
    style.baseline_shift += style.font.size * (super ? 0.35 : -0.2);
    style.font.size *= 0.75;
    return style;
}

struct Layout {
    double left{};
    double right{};
    ::pltxt2htm::TextAlign align{::pltxt2htm::TextAlign::left};
};

struct ListState {
    bool ordered{};
    ::std::size_t next{1};
    double item_indent{}; ///< Body offset of the preceding item, for parser-produced sibling sublists.
};

[[nodiscard]]
constexpr auto list_number(::std::size_t number) noexcept -> ::pltxt2htm::container::U8String {
    char8_t buffer[::std::numeric_limits<::std::size_t>::digits10 + 1]{};
    auto position = sizeof(buffer);
    do {
        buffer[--position] = static_cast<char8_t>(u8'0' + number % 10);
        number /= 10;
    } while (number != 0);
    auto result = ::pltxt2htm::container::U8String{
        ::pltxt2htm::container::U8StringView{buffer + position, sizeof(buffer) - position}};
    result.push_back(u8'.');
    return result;
}

template<TextSurface Surface>
class Renderer {
    struct Run {
        ::pltxt2htm::container::U8String text;
        Style style;
        TextMetrics metrics;
        double x;
    };

    Surface& surface;
    RenderOptions const& options;
    ::pltxt2htm::container::Vector<Run> runs{};
    RenderResult result{};
    Layout line_layout{};
    double width{};
    double ascent{};
    double descent{};
    double gap{};
    double y{};
    bool marker_pending{};

    [[nodiscard]]
    constexpr auto available(this Renderer const& self, Layout layout) noexcept -> double {
        return (::std::max)(0.0, self.options.max_width - layout.left - layout.right);
    }

    constexpr void flush(this Renderer& self, Style const& style, Layout layout, bool force = false) noexcept {
        if (self.runs.is_empty()) {
            if (force == false) {
                return;
            }
            self.line_layout = layout;
            auto const metrics = self.surface.measure({}, style.font);
            self.ascent = metrics.ascent;
            self.descent = metrics.descent;
            self.gap = metrics.line_gap;
        }
        auto offset = 0.0;
        if (self.options.max_width > 0) {
            auto const extra = (::std::max)(0.0, self.available(self.line_layout) - self.width);
            if (self.line_layout.align == ::pltxt2htm::TextAlign::center) {
                offset = extra / 2.0;
            }
            else if (self.line_layout.align == ::pltxt2htm::TextAlign::right) {
                offset = extra;
            }
        }
        auto const left = self.options.origin.x + self.line_layout.left + offset;
        auto const top = self.options.origin.y + self.y;
        for (auto const& run : self.runs) {
            auto const baseline = Point{left + run.x, top + self.ascent - run.style.baseline_shift};
            if (run.style.background.alpha != 0) {
                self.surface.draw_rect(Rect{{baseline.x, baseline.y - run.metrics.ascent},
                                            {run.metrics.width, run.metrics.ascent + run.metrics.descent}},
                                       run.style.background);
            }
            self.surface.draw_text(baseline, run.text, run.style);
            ++self.result.text_runs;
            auto const thickness = (::std::max)(1.0, run.style.font.size / 16.0);
            if (run.style.underline) {
                auto const underline_y = baseline.y + run.metrics.descent * 0.5;
                self.surface.draw_line({baseline.x, underline_y}, {baseline.x + run.metrics.width, underline_y},
                                       run.style.foreground, thickness);
            }
            if (run.style.strikethrough) {
                auto const strike_y = baseline.y - run.metrics.ascent * 0.35;
                self.surface.draw_line({baseline.x, strike_y}, {baseline.x + run.metrics.width, strike_y},
                                       run.style.foreground, thickness);
            }
        }
        self.result.bounds.size.width =
            (::std::max)(self.result.bounds.size.width, self.line_layout.left + offset + self.width);
        self.y += (self.ascent + self.descent + self.gap) * self.options.line_spacing;
        self.result.bounds.size.height = self.y;
        ++self.result.line_count;
        self.runs.clear();
        self.width = self.ascent = self.descent = self.gap = 0.0;
        self.marker_pending = false;
    }

    constexpr void text(this Renderer& self, ::pltxt2htm::container::U8StringView value, Style const& style,
                        Layout layout) noexcept {
        if (value.is_empty() || style.font.size == 0) {
            return;
        }
        if (self.runs.is_empty()) {
            self.line_layout = layout;
        }
        if (self.marker_pending) {
            self.width = (::std::max)(self.width, layout.left - self.line_layout.left);
            self.line_layout.right = layout.right;
            self.line_layout.align = layout.align;
            self.marker_pending = false;
        }
        auto const metrics = self.surface.measure(value, style.font);
        self.runs.push_back(Run{::pltxt2htm::container::U8String{value}, style, metrics, self.width});
        self.width += metrics.width;
        self.ascent = (::std::max)(self.ascent, metrics.ascent + style.baseline_shift);
        self.descent = (::std::max)(self.descent, metrics.descent - style.baseline_shift);
        self.gap = (::std::max)(self.gap, metrics.line_gap);
    }

    constexpr void rule(this Renderer& self, Style const& style, Layout layout) noexcept {
        self.flush(style, layout);
        auto const length = self.options.max_width > 0 ? self.available(layout) : style.font.size * 4;
        auto const start =
            Point{self.options.origin.x + layout.left, self.options.origin.y + self.y + style.font.size / 2};
        self.surface.draw_line(start, {start.x + length, start.y}, style.foreground, 1.0);
        self.y += style.font.size * self.options.line_spacing;
        self.result.bounds.size.width = (::std::max)(self.result.bounds.size.width, layout.left + length);
        self.result.bounds.size.height = self.y;
        ++self.result.line_count;
    }

    template<::pltxt2htm::NodeKind Kind, typename Node>
    constexpr void node(this Renderer& self, Node const& active, Style style, Layout layout, ListState* list) noexcept {
        using K = ::pltxt2htm::NodeKind;
        if constexpr (Kind == K::invalid_utf8) {
            self.text(u8"\uFFFD", style, layout);
        }
        else if constexpr (Kind == K::line_break || Kind == K::html_br) {
            self.flush(style, layout, true);
        }
        else if constexpr (Kind == K::space) {
            self.text(u8" ", style, layout);
        }
        else if constexpr (Kind == K::tab) {
            auto spaces = ::pltxt2htm::container::U8String{};
            for (::std::size_t index{}; index < self.options.tab_spaces; ++index) {
                spaces.push_back(u8' ');
            }
            self.text(spaces, style, layout);
        }
        else if constexpr (Kind == K::less_than) {
            self.text(u8"<", style, layout);
        }
        else if constexpr (Kind == K::greater_than) {
            self.text(u8">", style, layout);
        }
        else if constexpr (Kind == K::ampersand) {
            self.text(u8"&", style, layout);
        }
        else if constexpr (Kind == K::single_quote) {
            self.text(u8"'", style, layout);
        }
        else if constexpr (Kind == K::double_quote) {
            self.text(u8"\"", style, layout);
        }
        else if constexpr (Kind == K::md_escape) {
            auto const character = active.get_character();
            self.text(::pltxt2htm::container::U8StringView{::std::addressof(character), 1}, style, layout);
        }
        else if constexpr (Kind == K::html_hr || Kind == K::md_hr) {
            self.rule(style, layout);
        }
        else if constexpr (Kind == K::html_img || Kind == K::md_image) {
            self.text(active.get_alt().as_string(), style, layout);
        }
        else if constexpr (Kind == K::url) {
            style.link = active.as_string();
            style.foreground = self.options.link_color;
            style.underline = true;
            self.text(active.as_string(), style, layout);
        }
        else if constexpr (requires { active.get_subast(); }) {
            constexpr auto heading =
                (Kind >= K::html_h1 && Kind <= K::html_h6) || (Kind >= K::md_atx_h1 && Kind <= K::md_atx_h6);
            constexpr auto block = heading || Kind == K::html_p || Kind == K::html_div || Kind == K::unity_align ||
                                   Kind == K::unity_margin || Kind == K::list_ul || Kind == K::list_ol ||
                                   Kind == K::list_li || Kind == K::list_li_checkbox || Kind == K::html_blockquote ||
                                   Kind == K::md_block_quotes || Kind == K::code_fence;
            if constexpr (block) {
                // Keep an item's marker beside its first paragraph/heading, even through
                // transparent containers. A nested list still starts a separate line.
                if (self.marker_pending == false || Kind == K::list_ul || Kind == K::list_ol || Kind == K::list_li ||
                    Kind == K::list_li_checkbox) {
                    self.flush(style, layout);
                }
            }
            if constexpr (::pltxt2htm::details::is_em_like(Kind)) {
                style.font.italic = true;
            }
            if constexpr (::pltxt2htm::details::is_strong_like(Kind)) {
                style.font.bold = true;
            }
            if constexpr (Kind == K::html_u) {
                style.underline = true;
            }
            if constexpr (Kind == K::html_s || Kind == K::html_del || Kind == K::md_del) {
                style.strikethrough = true;
            }
            if constexpr (Kind == K::html_sup || Kind == K::html_sub) {
                style = ::pltxt2htm::gui::details::script_style(style, Kind == K::html_sup);
            }
            if constexpr (Kind == K::unity_color || Kind == K::html_span) {
                style.foreground = ::pltxt2htm::gui::parse_color(active.get_color(), style.foreground);
            }
            if constexpr (Kind == K::unity_size) {
                style = ::pltxt2htm::gui::details::sized_style(style, active.get_font_size());
            }
            if constexpr (Kind == K::html_span) {
                auto const size = active.get_font_size();
                if (size.has_value()) {
                    style = ::pltxt2htm::gui::details::sized_style(style, size.value());
                }
                auto const vertical = active.get_vertical_align();
                if (vertical.has_value()) {
                    auto const& value = vertical.value();
                    if (value.get_kind() == ::pltxt2htm::VerticalAlignKind::length) {
                        auto const length = value.get_length();
                        style.baseline_shift += ::pltxt2htm::gui::details::resolve_length(
                            static_cast<double>(length.value), length.unit, style.font.size, style.font.size);
                    }
                    else if (value.get_keyword() == ::pltxt2htm::VerticalAlignKeyword::super ||
                             value.get_keyword() == ::pltxt2htm::VerticalAlignKeyword::sub) {
                        style = ::pltxt2htm::gui::details::script_style(
                            style, value.get_keyword() == ::pltxt2htm::VerticalAlignKeyword::super);
                    }
                }
            }
            if constexpr (Kind == K::unity_voffset) {
                auto const value = active.get_value();
                style.baseline_shift += ::pltxt2htm::gui::details::resolve_length(
                    static_cast<double>(value.value), value.unit, style.font.size, style.font.size);
            }
            if constexpr (Kind == K::html_mark || Kind == K::unity_mark) {
                style.background = ::pltxt2htm::gui::parse_color(active.get_background_color(), style.background);
            }
            if constexpr (Kind == K::html_code || Kind == K::code_fence || Kind == K::md_code_span_1_backtick ||
                          Kind == K::md_code_span_2_backtick || Kind == K::md_code_span_3_backtick) {
                style.font.family = self.options.code_font_family;
                style.background = self.options.code_background;
            }
            if constexpr (requires { active.get_url(); }) {
                style.link = active.get_url().as_string();
                style.foreground = self.options.link_color;
                style.underline = true;
            }
            if constexpr (heading) {
                constexpr double scales[]{2.0, 1.5, 1.17, 1.0, 0.83, 0.67};
                constexpr auto level = Kind >= K::html_h1 && Kind <= K::html_h6
                                           ? static_cast<unsigned>(Kind) - static_cast<unsigned>(K::html_h1)
                                           : static_cast<unsigned>(Kind) - static_cast<unsigned>(K::md_atx_h1);
                style = ::pltxt2htm::gui::details::sized_style(
                    style, ::pltxt2htm::FontSize{scales[level], ::pltxt2htm::Unit::em});
                style.font.bold = true;
            }
            if constexpr (Kind == K::unity_align || Kind == K::html_p) {
                layout.align = active.get_align();
            }
            if constexpr (Kind == K::unity_margin || Kind == K::html_div) {
                auto const percent_base = self.available(layout);
                auto const left = active.get_left();
                auto const right = active.get_right();
                if (left.has_value()) {
                    auto const value = left.value();
                    layout.left += ::pltxt2htm::gui::details::resolve_length(static_cast<double>(value.value),
                                                                             value.unit, style.font.size, percent_base);
                }
                if (right.has_value()) {
                    auto const value = right.value();
                    layout.right += ::pltxt2htm::gui::details::resolve_length(
                        static_cast<double>(value.value), value.unit, style.font.size, percent_base);
                }
            }
            if constexpr (Kind == K::html_blockquote || Kind == K::md_block_quotes) {
                layout.left += self.options.list_indent;
            }
            if constexpr (Kind == K::list_ul || Kind == K::list_ol) {
                if (list != nullptr) {
                    // The parser stores sublists beside the preceding ListLi rather than
                    // inside it. Hand-built sublists inside an item already inherit its left.
                    layout.left += list->item_indent;
                }
                auto nested = ListState{Kind == K::list_ol, 1, self.options.list_indent};
                if constexpr (Kind == K::list_ol) {
                    nested.next = active.get_start();
                }
                layout.align = ::pltxt2htm::TextAlign::left;
                self.walk(active.get_subast(), style, layout, ::std::addressof(nested));
            }
            else if constexpr (Kind == K::list_li || Kind == K::list_li_checkbox) {
                auto marker = ::pltxt2htm::container::U8String{u8"\u2022"};
                if constexpr (Kind == K::list_li_checkbox) {
                    marker = ::pltxt2htm::container::U8String{active.is_checked() ? u8"[x]" : u8"[ ]"};
                }
                else if (list != nullptr && list->ordered) {
                    marker = ::pltxt2htm::gui::details::list_number(list->next);
                }
                if (list != nullptr && list->next != (::std::numeric_limits<::std::size_t>::max)()) {
                    ++list->next;
                }
                self.text(marker, style, layout);
                auto const indent = (::std::max)(self.options.list_indent, self.width + style.font.size * 0.25);
                self.width = self.runs.is_empty() ? 0.0 : indent;
                self.marker_pending = self.runs.is_empty() == false;
                if (list != nullptr) {
                    list->item_indent = indent;
                }
                layout.left += indent;
                self.walk(active.get_subast(), style, layout);
            }
            else {
                self.walk(active.get_subast(), style, layout, list);
            }
            if constexpr (block) {
                self.flush(style, layout);
            }
        }
        // Semantic leaves without text have no visual representation. Every container
        // above, including tables and Physics-Lab references, recurses through get_subast().
    }

    constexpr void dispatch(this Renderer& self, ::pltxt2htm::PlTxtNode const& value, Style style, Layout layout,
                            ListState* list) noexcept {
        switch (value.get_node_kind()) {
        case ::pltxt2htm::NodeKind::text: {
            // Consecutive text nodes are joined by walk(), including split UTF-8 code points.
            return;
        }
        case ::pltxt2htm::NodeKind::invalid_utf8: {
            auto const& active = value.as_invalid_utf8();
            self.template node<::pltxt2htm::NodeKind::invalid_utf8>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::group: {
            auto const& active = value.as_group();
            self.template node<::pltxt2htm::NodeKind::group>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::line_break: {
            auto const& active = value.as_line_break();
            self.template node<::pltxt2htm::NodeKind::line_break>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_br: {
            auto const& active = value.as_html_br();
            self.template node<::pltxt2htm::NodeKind::html_br>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::space: {
            auto const& active = value.as_space();
            self.template node<::pltxt2htm::NodeKind::space>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::less_than: {
            auto const& active = value.as_less_than();
            self.template node<::pltxt2htm::NodeKind::less_than>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::greater_than: {
            auto const& active = value.as_greater_than();
            self.template node<::pltxt2htm::NodeKind::greater_than>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::tab: {
            auto const& active = value.as_tab();
            self.template node<::pltxt2htm::NodeKind::tab>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::ampersand: {
            auto const& active = value.as_ampersand();
            self.template node<::pltxt2htm::NodeKind::ampersand>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::single_quote: {
            auto const& active = value.as_single_quote();
            self.template node<::pltxt2htm::NodeKind::single_quote>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::double_quote: {
            auto const& active = value.as_double_quote();
            self.template node<::pltxt2htm::NodeKind::double_quote>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_hr: {
            auto const& active = value.as_html_hr();
            self.template node<::pltxt2htm::NodeKind::html_hr>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_h1: {
            auto const& active = value.as_html_h1();
            self.template node<::pltxt2htm::NodeKind::html_h1>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_h2: {
            auto const& active = value.as_html_h2();
            self.template node<::pltxt2htm::NodeKind::html_h2>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_h3: {
            auto const& active = value.as_html_h3();
            self.template node<::pltxt2htm::NodeKind::html_h3>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_h4: {
            auto const& active = value.as_html_h4();
            self.template node<::pltxt2htm::NodeKind::html_h4>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_h5: {
            auto const& active = value.as_html_h5();
            self.template node<::pltxt2htm::NodeKind::html_h5>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_h6: {
            auto const& active = value.as_html_h6();
            self.template node<::pltxt2htm::NodeKind::html_h6>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_p: {
            auto const& active = value.as_html_p();
            self.template node<::pltxt2htm::NodeKind::html_p>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_del: {
            auto const& active = value.as_html_del();
            self.template node<::pltxt2htm::NodeKind::html_del>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_sup: {
            auto const& active = value.as_html_sup();
            self.template node<::pltxt2htm::NodeKind::html_sup>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_sub: {
            auto const& active = value.as_html_sub();
            self.template node<::pltxt2htm::NodeKind::html_sub>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_note: {
            auto const& active = value.as_html_note();
            self.template node<::pltxt2htm::NodeKind::html_note>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_em: {
            auto const& active = value.as_html_em();
            self.template node<::pltxt2htm::NodeKind::html_em>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_strong: {
            auto const& active = value.as_html_strong();
            self.template node<::pltxt2htm::NodeKind::html_strong>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_mark: {
            auto const& active = value.as_html_mark();
            self.template node<::pltxt2htm::NodeKind::html_mark>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_span: {
            auto const& active = value.as_html_span();
            self.template node<::pltxt2htm::NodeKind::html_span>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_div: {
            auto const& active = value.as_html_div();
            self.template node<::pltxt2htm::NodeKind::html_div>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_a: {
            auto const& active = value.as_html_a();
            self.template node<::pltxt2htm::NodeKind::html_a>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::list_ul: {
            auto const& active = value.as_list_ul();
            self.template node<::pltxt2htm::NodeKind::list_ul>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::list_ol: {
            auto const& active = value.as_list_ol();
            self.template node<::pltxt2htm::NodeKind::list_ol>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::list_li: {
            auto const& active = value.as_list_li();
            self.template node<::pltxt2htm::NodeKind::list_li>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::list_li_checkbox: {
            auto const& active = value.as_list_li_checkbox();
            self.template node<::pltxt2htm::NodeKind::list_li_checkbox>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_code: {
            auto const& active = value.as_html_code();
            self.template node<::pltxt2htm::NodeKind::html_code>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_blockquote: {
            auto const& active = value.as_html_blockquote();
            self.template node<::pltxt2htm::NodeKind::html_blockquote>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_col: {
            auto const& active = value.as_table_col();
            self.template node<::pltxt2htm::NodeKind::table_col>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_img: {
            auto const& active = value.as_html_img();
            self.template node<::pltxt2htm::NodeKind::html_img>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table: {
            auto const& active = value.as_table();
            self.template node<::pltxt2htm::NodeKind::table>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_caption: {
            auto const& active = value.as_table_caption();
            self.template node<::pltxt2htm::NodeKind::table_caption>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_colgroup: {
            auto const& active = value.as_table_colgroup();
            self.template node<::pltxt2htm::NodeKind::table_colgroup>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_thead: {
            auto const& active = value.as_table_thead();
            self.template node<::pltxt2htm::NodeKind::table_thead>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_tbody: {
            auto const& active = value.as_table_tbody();
            self.template node<::pltxt2htm::NodeKind::table_tbody>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_tfoot: {
            auto const& active = value.as_table_tfoot();
            self.template node<::pltxt2htm::NodeKind::table_tfoot>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_tr: {
            auto const& active = value.as_table_tr();
            self.template node<::pltxt2htm::NodeKind::table_tr>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_th: {
            auto const& active = value.as_table_th();
            self.template node<::pltxt2htm::NodeKind::table_th>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::table_td: {
            auto const& active = value.as_table_td();
            self.template node<::pltxt2htm::NodeKind::table_td>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_atx_h1: {
            auto const& active = value.as_md_atx_h1();
            self.template node<::pltxt2htm::NodeKind::md_atx_h1>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_atx_h2: {
            auto const& active = value.as_md_atx_h2();
            self.template node<::pltxt2htm::NodeKind::md_atx_h2>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_atx_h3: {
            auto const& active = value.as_md_atx_h3();
            self.template node<::pltxt2htm::NodeKind::md_atx_h3>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_atx_h4: {
            auto const& active = value.as_md_atx_h4();
            self.template node<::pltxt2htm::NodeKind::md_atx_h4>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_atx_h5: {
            auto const& active = value.as_md_atx_h5();
            self.template node<::pltxt2htm::NodeKind::md_atx_h5>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_atx_h6: {
            auto const& active = value.as_md_atx_h6();
            self.template node<::pltxt2htm::NodeKind::md_atx_h6>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_escape: {
            auto const& active = value.as_md_escape();
            self.template node<::pltxt2htm::NodeKind::md_escape>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_hr: {
            auto const& active = value.as_md_hr();
            self.template node<::pltxt2htm::NodeKind::md_hr>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::code_fence: {
            auto const& active = value.as_code_fence();
            self.template node<::pltxt2htm::NodeKind::code_fence>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_code_span_1_backtick: {
            auto const& active = value.as_md_code_span_1_backtick();
            self.template node<::pltxt2htm::NodeKind::md_code_span_1_backtick>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_code_span_2_backtick: {
            auto const& active = value.as_md_code_span_2_backtick();
            self.template node<::pltxt2htm::NodeKind::md_code_span_2_backtick>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_code_span_3_backtick: {
            auto const& active = value.as_md_code_span_3_backtick();
            self.template node<::pltxt2htm::NodeKind::md_code_span_3_backtick>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_single_emphasis_asterisk: {
            auto const& active = value.as_md_single_emphasis_asterisk();
            self.template node<::pltxt2htm::NodeKind::md_single_emphasis_asterisk>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_double_emphasis_asterisk: {
            auto const& active = value.as_md_double_emphasis_asterisk();
            self.template node<::pltxt2htm::NodeKind::md_double_emphasis_asterisk>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_triple_emphasis_asterisk: {
            auto const& active = value.as_md_triple_emphasis_asterisk();
            self.template node<::pltxt2htm::NodeKind::md_triple_emphasis_asterisk>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_single_emphasis_underscore: {
            auto const& active = value.as_md_single_emphasis_underscore();
            self.template node<::pltxt2htm::NodeKind::md_single_emphasis_underscore>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_double_emphasis_underscore: {
            auto const& active = value.as_md_double_emphasis_underscore();
            self.template node<::pltxt2htm::NodeKind::md_double_emphasis_underscore>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_triple_emphasis_underscore: {
            auto const& active = value.as_md_triple_emphasis_underscore();
            self.template node<::pltxt2htm::NodeKind::md_triple_emphasis_underscore>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_del: {
            auto const& active = value.as_md_del();
            self.template node<::pltxt2htm::NodeKind::md_del>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_link: {
            auto const& active = value.as_md_link();
            self.template node<::pltxt2htm::NodeKind::md_link>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::url: {
            auto const& active = value.as_url();
            self.template node<::pltxt2htm::NodeKind::url>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_image: {
            auto const& active = value.as_md_image();
            self.template node<::pltxt2htm::NodeKind::md_image>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_block_quotes: {
            auto const& active = value.as_md_block_quotes();
            self.template node<::pltxt2htm::NodeKind::md_block_quotes>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_latex_inline: {
            auto const& active = value.as_md_latex_inline();
            self.template node<::pltxt2htm::NodeKind::md_latex_inline>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::md_latex_block: {
            auto const& active = value.as_md_latex_block();
            self.template node<::pltxt2htm::NodeKind::md_latex_block>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_color: {
            auto const& active = value.as_unity_color();
            self.template node<::pltxt2htm::NodeKind::unity_color>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_a: {
            auto const& active = value.as_pl_a();
            self.template node<::pltxt2htm::NodeKind::pl_a>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_experiment: {
            auto const& active = value.as_pl_experiment();
            self.template node<::pltxt2htm::NodeKind::pl_experiment>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_discussion: {
            auto const& active = value.as_pl_discussion();
            self.template node<::pltxt2htm::NodeKind::pl_discussion>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_experiments: {
            auto const& active = value.as_pl_experiments();
            self.template node<::pltxt2htm::NodeKind::pl_experiments>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_discussions: {
            auto const& active = value.as_pl_discussions();
            self.template node<::pltxt2htm::NodeKind::pl_discussions>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_user: {
            auto const& active = value.as_pl_user();
            self.template node<::pltxt2htm::NodeKind::pl_user>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_trigger: {
            auto const& active = value.as_pl_trigger();
            self.template node<::pltxt2htm::NodeKind::pl_trigger>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_internal: {
            auto const& active = value.as_pl_internal();
            self.template node<::pltxt2htm::NodeKind::pl_internal>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_external: {
            auto const& active = value.as_pl_external();
            self.template node<::pltxt2htm::NodeKind::pl_external>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_link: {
            auto const& active = value.as_unity_link();
            self.template node<::pltxt2htm::NodeKind::unity_link>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_size: {
            auto const& active = value.as_unity_size();
            self.template node<::pltxt2htm::NodeKind::unity_size>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_voffset: {
            auto const& active = value.as_unity_voffset();
            self.template node<::pltxt2htm::NodeKind::unity_voffset>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_align: {
            auto const& active = value.as_unity_align();
            self.template node<::pltxt2htm::NodeKind::unity_align>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_mark: {
            auto const& active = value.as_unity_mark();
            self.template node<::pltxt2htm::NodeKind::unity_mark>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_margin: {
            auto const& active = value.as_unity_margin();
            self.template node<::pltxt2htm::NodeKind::unity_margin>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_i: {
            auto const& active = value.as_unity_i();
            self.template node<::pltxt2htm::NodeKind::unity_i>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::unity_b: {
            auto const& active = value.as_unity_b();
            self.template node<::pltxt2htm::NodeKind::unity_b>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_u: {
            auto const& active = value.as_html_u();
            self.template node<::pltxt2htm::NodeKind::html_u>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::html_s: {
            auto const& active = value.as_html_s();
            self.template node<::pltxt2htm::NodeKind::html_s>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_macro_project: {
            auto const& active = value.as_pl_macro_project();
            self.template node<::pltxt2htm::NodeKind::pl_macro_project>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_macro_visitor: {
            auto const& active = value.as_pl_macro_visitor();
            self.template node<::pltxt2htm::NodeKind::pl_macro_visitor>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_macro_author: {
            auto const& active = value.as_pl_macro_author();
            self.template node<::pltxt2htm::NodeKind::pl_macro_author>(active, style, layout, list);
            return;
        }
        case ::pltxt2htm::NodeKind::pl_macro_coauthors: {
            auto const& active = value.as_pl_macro_coauthors();
            self.template node<::pltxt2htm::NodeKind::pl_macro_coauthors>(active, style, layout, list);
            return;
        }
        }
    }

public:
    constexpr Renderer(Surface& surface_, RenderOptions const& options_) noexcept
        : surface(surface_),
          options(options_) {
        result.bounds.origin = options.origin;
    }

    constexpr void walk(this Renderer& self, ::pltxt2htm::Ast const& ast, Style style, Layout layout,
                        ListState* list = nullptr) noexcept {
        auto const count = ast.size();
        for (::std::size_t index{}; index < count;) {
            if (ast[index].get_node_kind() == ::pltxt2htm::NodeKind::text) {
                auto joined = ::pltxt2htm::container::U8String{};
                do {
                    auto const& active = ast[index].as_text();
                    joined.append(::pltxt2htm::container::U8StringView{active.begin(), active.size()});
                    ++index;
                } while (index < count && ast[index].get_node_kind() == ::pltxt2htm::NodeKind::text);
                // Ast::append_text may split a code point across its fixed-capacity Text nodes.
                // Literal newlines/tabs are also accepted for caller-constructed Text nodes.
                auto remaining = ::pltxt2htm::container::U8StringView{joined};
                while (remaining.is_empty() == false) {
                    ::std::size_t length{};
                    while (length < remaining.size() && remaining[length] != u8'\n' && remaining[length] != u8'\t') {
                        ++length;
                    }
                    self.text(remaining.subview(0, length), style, layout);
                    remaining = remaining.subview(length);
                    if (remaining.is_empty() == false) {
                        if (remaining.front() == u8'\n') {
                            self.flush(style, layout, true);
                        }
                        else {
                            self.template node<::pltxt2htm::NodeKind::tab>(::pltxt2htm::Tab{}, style, layout, list);
                        }
                        remaining = remaining.subview(1);
                    }
                }
            }
            else {
                self.dispatch(ast[index], style, layout, list);
                ++index;
            }
        }
    }

    [[nodiscard]]
    constexpr auto finish(this Renderer& self) noexcept -> RenderResult {
        self.flush(self.options.style, {});
        return self.result;
    }
};

} // namespace details

/**
 * @brief Render an AST using only measure/draw_text/draw_rect/draw_line calls.
 * @pre Options use finite coordinates, non-negative max_width/list_indent, line_spacing >= 1,
 *      and a font size in [0, FontSize::max_value]. Font family views remain alive during the call.
 * @details MVP: explicit breaks and block boundaries determine lines; there is no automatic
 *          wrapping, clipping, bidi paragraph layout or CSS box model. Shaping within each run
 *          belongs to the surface. Alignment and margin tags start/end lines; justify falls
 *          back to left, and center/right fall back to left without max_width. Percent font
 *          sizes are relative to the inherited size, percent margins to the enclosing width
 *          (zero when unbounded). Relative font sizes saturate at FontSize::max_value.
 *          Sup/sub use 75% size with +35%/-20% of the parent size as additive baseline shifts;
 *          voffset and numeric vertical-align add offsets. Other vertical-align keywords
 *          preserve the inherited baseline. These are approximations, not CSS inline-box layout.
 *          Empty blocks add no line; explicit breaks always terminate one (no extra trailing
 *          empty line). Unknown visual semantics recurse into child ASTs; semantic leaves are
 *          omitted and images display alt text. Rendering is recursive, so AST nesting must fit
 *          the caller's stack. No platform APIs, font loading, URL activation or I/O are used here.
 */
template<typename Surface>
[[nodiscard]]
constexpr auto render_ast(::pltxt2htm::Ast const& ast, Surface& surface, RenderOptions const& options = {}) noexcept
    -> RenderResult
    requires (TextSurface<Surface>)
{
    auto renderer = ::pltxt2htm::gui::details::Renderer<Surface>{surface, options};
    renderer.walk(ast, options.style, {0, 0, options.align});
    return renderer.finish();
}

} // namespace pltxt2htm::gui
