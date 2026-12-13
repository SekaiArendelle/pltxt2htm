/**
 * @file text_surface.hh
 * @brief macOS CoreText/CoreGraphics TextSurface, usable from ordinary C++23.
 * @details Link CoreFoundation, CoreGraphics and CoreText. No Objective-C runtime
 *          bridge or AppKit dependency is needed for the drawing surface.
 *
 *          begin() retains a CGContext for one synchronous frame. Coordinates and
 *          font sizes are logical points; the caller's CTM supplies Retina scaling.
 *          Pass flipped=true for a context whose user space already has y downward
 *          (for example, a flipped NSView). Otherwise the surface flips about the
 *          supplied logical height. The caller's clip and transform are respected;
 *          graphics state, text state and the current path are preserved by draws.
 *
 *          measure() works without a frame. Text is shaped by CoreText, including
 *          fallback fonts; malformed UTF-8 prefixes become U+FFFD and embedded NULs
 *          are preserved. The generic renderer owns decorations and baseline_shift;
 *          draw_text() paints only glyphs at the supplied baseline. Images and math
 *          retain the generic renderer's text fallback. No URLs are opened.
 *
 *          Use each surface and its context on one thread at a time. Check end()
 *          and last_error() for failures in the non-throwing drawing contract.
 */
#pragma once

#if defined(__APPLE__) && defined(__MACH__)

    #include <TargetConditionals.h>

    #if TARGET_OS_OSX

        #include <CoreFoundation/CoreFoundation.h>
        #include <CoreGraphics/CoreGraphics.h>
        #include <CoreText/CoreText.h>

        #include <limits>
        #include <utility>

        #include "../rich_text.hh"
        #include "../../details/utf8.hh"

namespace pltxt2htm::gui::macos {

enum class Error {
    none,
    invalid_argument,
    invalid_state,
    allocation_failed,
    invalid_metrics,
};

struct Failure {
    Error code{};
    char const* operation{}; ///< Static diagnostic text, or nullptr on success.
};

namespace details {

/// Adopts a CoreFoundation Create/Copy reference; moving transfers ownership.
template<typename Reference>
class CfPtr {
    Reference pointer{};

public:
    constexpr CfPtr() noexcept = default;

    constexpr explicit CfPtr(Reference owned) noexcept
        : pointer{owned} {
    }

    CfPtr(CfPtr const&) = delete;
    auto operator=(CfPtr const&) & -> CfPtr& = delete;

    constexpr CfPtr(CfPtr&& other) noexcept
        : pointer{::std::exchange(other.pointer, nullptr)} {
    }

    constexpr auto operator=(this CfPtr& self, CfPtr&& other) noexcept -> CfPtr& {
        auto moved = CfPtr{::std::move(other)};
        ::std::swap(self.pointer, moved.pointer);
        return self;
    }

    constexpr ~CfPtr() {
        if (pointer != nullptr) {
            ::CFRelease(pointer);
        }
    }

    [[nodiscard]]
    constexpr auto get(this CfPtr const& self) noexcept -> Reference {
        return self.pointer;
    }

    [[nodiscard]]
    constexpr explicit operator bool(this CfPtr const& self) noexcept {
        return self.pointer != nullptr;
    }
};

[[nodiscard]]
constexpr auto finite(double value) noexcept -> bool {
    constexpr auto limit = (::std::numeric_limits<CGFloat>::max)();
    return value >= -limit && value <= limit; // Rejects NaN and infinities.
}

[[nodiscard]]
constexpr auto font_family(::pltxt2htm::container::U8StringView family) noexcept
    -> ::pltxt2htm::container::U8StringView {
    if (family.is_empty() || family == u8"sans-serif") {
        return u8"Helvetica";
    }
    if (family == u8"serif") {
        return u8"Times";
    }
    return family == u8"monospace" ? ::pltxt2htm::container::U8StringView{u8"Menlo"} : family;
}

/// Callers check that the UTF-8 byte count fits CFIndex before conversion.
[[nodiscard]]
constexpr auto make_string(::pltxt2htm::container::U8StringView text) noexcept -> CfPtr<CFStringRef> {
    auto units = ::pltxt2htm::container::Vector<UniChar>{};
    units.reserve(text.size());
    while (text.is_empty() == false) {
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(text);
        auto const scalar = decoded.valid ? decoded.code_point : char32_t{0xFFFD};
        if (scalar <= 0xFFFF) {
            units.push_back(static_cast<UniChar>(scalar));
        }
        else {
            auto const pair = scalar - 0x10000;
            units.push_back(static_cast<UniChar>(0xD800 + (pair >> 10)));
            units.push_back(static_cast<UniChar>(0xDC00 + (pair & 0x3FF)));
        }
        text = text.subview(decoded.consumed_size);
    }
    return CfPtr<CFStringRef>{
        ::CFStringCreateWithCharacters(kCFAllocatorDefault, units.data(), static_cast<CFIndex>(units.size()))};
}

/// CoreText can change arbitrary context state. Text state and paths also need
/// explicit restoration: they are not all part of the CGContext graphics stack.
class ContextState {
    CGContextRef context;
    CGAffineTransform text_matrix;
    CGPoint text_position;
    CGPathRef path;

public:
    constexpr explicit ContextState(CGContextRef value) noexcept
        : context{value},
          text_matrix{::CGContextGetTextMatrix(value)},
          text_position{::CGContextGetTextPosition(value)},
          path{::CGContextCopyPath(value)} {
        ::CGContextSaveGState(context);
    }

    ContextState(ContextState const&) = delete;
    auto operator=(ContextState const&) & -> ContextState& = delete;

    constexpr ~ContextState() {
        ::CGContextRestoreGState(context);
        ::CGContextSetTextMatrix(context, text_matrix);
        ::CGContextSetTextPosition(context, text_position.x, text_position.y);
        ::CGContextBeginPath(context);
        if (path != nullptr) {
            ::CGContextAddPath(context, path);
            ::CGPathRelease(path);
        }
    }
};

} // namespace details

class TextSurface {
    CGContextRef context{};
    Size extent{};
    bool flipped{};
    details::CfPtr<CTFontRef> font{};
    ::pltxt2htm::container::U8String cached_family{};
    double cached_size{};
    bool cached_bold{};
    bool cached_italic{};
    Failure error{};

    constexpr auto fail(this TextSurface& self, Error code, char const* operation) noexcept -> bool {
        self.error = {code, operation};
        return false;
    }

    [[nodiscard]]
    constexpr auto ensure_font(this TextSurface& self, Font const& value) noexcept -> bool {
        if (value.size <= 0 || details::finite(value.size) == false) {
            return self.fail(Error::invalid_argument, "font: invalid size");
        }
        auto const family = details::font_family(value.family);
        if (family.size() > static_cast<::std::size_t>((::std::numeric_limits<CFIndex>::max)())) {
            return self.fail(Error::invalid_argument, "font: family exceeds CFIndex");
        }
        for (auto const unit : family) {
            if (unit == 0) {
                return self.fail(Error::invalid_argument, "font: embedded NUL in family");
            }
        }
        if (self.font && self.cached_family == family && self.cached_size == value.size &&
            self.cached_bold == value.bold && self.cached_italic == value.italic) {
            return true;
        }
        auto const name = details::make_string(family);
        if (!name) {
            return self.fail(Error::allocation_failed, "CFStringCreateWithCharacters (font)");
        }
        auto replacement = details::CfPtr<CTFontRef>{::CTFontCreateWithName(name.get(), value.size, nullptr)};
        if (!replacement) {
            return self.fail(Error::allocation_failed, "CTFontCreateWithName");
        }
        auto const traits = static_cast<CTFontSymbolicTraits>((value.bold ? kCTFontBoldTrait : 0u) |
                                                              (value.italic ? kCTFontItalicTrait : 0u));
        auto styled = details::CfPtr<CTFontRef>{::CTFontCreateCopyWithSymbolicTraits(
            replacement.get(), 0, nullptr, traits, kCTFontBoldTrait | kCTFontItalicTrait)};
        // Some families have no matching face; keep the usable original font.
        if (styled) {
            replacement = ::std::move(styled);
        }
        self.font = ::std::move(replacement);
        self.cached_family = ::pltxt2htm::container::U8String{family};
        self.cached_size = value.size;
        self.cached_bold = value.bold;
        self.cached_italic = value.italic;
        return true;
    }

    struct PreparedLine {
        details::CfPtr<CTLineRef> line{};
        TextMetrics metrics{};
    };

    [[nodiscard]]
    constexpr auto prepare(this TextSurface& self, ::pltxt2htm::container::U8StringView text, Font const& value,
                           PreparedLine& prepared) noexcept -> bool {
        if (text.size() > static_cast<::std::size_t>((::std::numeric_limits<CFIndex>::max)())) {
            return self.fail(Error::invalid_argument, "text: length exceeds CFIndex");
        }
        if (self.ensure_font(value) == false) {
            return false;
        }
        auto const string = details::make_string(text);
        if (!string) {
            return self.fail(Error::allocation_failed, "CFStringCreateWithCharacters (text)");
        }
        void const* keys[]{kCTFontAttributeName, kCTForegroundColorFromContextAttributeName};
        void const* values[]{self.font.get(), kCFBooleanTrue};
        auto const attributes = details::CfPtr<CFDictionaryRef>{
            ::CFDictionaryCreate(kCFAllocatorDefault, keys, values, 2, ::std::addressof(kCFTypeDictionaryKeyCallBacks),
                                 ::std::addressof(kCFTypeDictionaryValueCallBacks))};
        if (!attributes) {
            return self.fail(Error::allocation_failed, "CFDictionaryCreate (text attributes)");
        }
        auto const attributed = details::CfPtr<CFAttributedStringRef>{
            ::CFAttributedStringCreate(kCFAllocatorDefault, string.get(), attributes.get())};
        if (!attributed) {
            return self.fail(Error::allocation_failed, "CFAttributedStringCreate");
        }
        prepared.line = details::CfPtr<CTLineRef>{::CTLineCreateWithAttributedString(attributed.get())};
        if (!prepared.line) {
            return self.fail(Error::allocation_failed, "CTLineCreateWithAttributedString");
        }
        CGFloat ascent{}, descent{}, leading{};
        auto const width = ::CTLineGetTypographicBounds(prepared.line.get(), ::std::addressof(ascent),
                                                        ::std::addressof(descent), ::std::addressof(leading));
        // The line width already includes trailing whitespace. Empty lines still
        // need font metrics, and fallback glyphs may be taller than the base font.
        prepared.metrics = {width, (::std::max)(ascent, ::CTFontGetAscent(self.font.get())),
                            (::std::max)(descent, ::CTFontGetDescent(self.font.get())),
                            (::std::max)({0.0, leading, ::CTFontGetLeading(self.font.get())})};
        auto const& metrics = prepared.metrics;
        if (details::finite(metrics.width) == false || metrics.width < 0 || details::finite(metrics.ascent) == false ||
            metrics.ascent < 0 || details::finite(metrics.descent) == false || metrics.descent < 0 ||
            details::finite(metrics.line_gap) == false || metrics.line_gap < 0) {
            return self.fail(Error::invalid_metrics, "CoreText: invalid text metrics");
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto active(this TextSurface& self) noexcept -> bool {
        return self.context != nullptr || self.fail(Error::invalid_state, "draw: begin() is required");
    }

    constexpr void orient(this TextSurface& self) noexcept {
        if (self.flipped == false) {
            ::CGContextTranslateCTM(self.context, 0, self.extent.height);
            ::CGContextScaleCTM(self.context, 1, -1);
        }
    }

public:
    constexpr TextSurface() noexcept = default;
    TextSurface(TextSurface const&) = delete;
    TextSurface(TextSurface&&) = delete;
    auto operator=(TextSurface const&) & -> TextSurface& = delete;
    auto operator=(TextSurface&&) & -> TextSurface& = delete;

    constexpr ~TextSurface() {
        if (context != nullptr) {
            ::CGContextRelease(context);
        }
    }

    [[nodiscard]]
    constexpr auto last_error(this TextSurface const& self) noexcept -> Failure {
        return self.error;
    }

    constexpr void clear_error(this TextSurface& self) noexcept {
        self.error = {};
    }

    /// logical_size is in points, not backing pixels. The context is retained
    /// until end(); any externally supplied backing storage must remain alive.
    [[nodiscard]]
    constexpr auto begin(this TextSurface& self, CGContextRef target, Size logical_size, bool flipped = false) noexcept
        -> bool {
        if (self.context != nullptr) {
            return self.fail(Error::invalid_state, "begin: a frame is already active");
        }
        if (target == nullptr || logical_size.width < 0 || logical_size.height < 0 ||
            details::finite(logical_size.width) == false || details::finite(logical_size.height) == false) {
            return self.fail(Error::invalid_argument, "begin: invalid context or logical size");
        }
        self.context = ::CGContextRetain(target);
        self.extent = logical_size;
        self.flipped = flipped;
        self.error = {};
        return true;
    }

    /// Releases the frame's context reference even when a draw failed. No flush
    /// is needed: presentation and the context lifetime belong to the caller.
    [[nodiscard]]
    constexpr auto end(this TextSurface& self) noexcept -> bool {
        if (self.context == nullptr) {
            return self.fail(Error::invalid_state, "end: no active frame");
        }
        ::CGContextRelease(::std::exchange(self.context, nullptr));
        return self.error.code == Error::none;
    }

    constexpr void clear(this TextSurface& self, Color color = {255, 255, 255}) noexcept {
        if (self.active() == false) {
            return;
        }
        self.draw_rect({{}, self.extent}, color);
    }

    [[nodiscard]]
    constexpr auto measure(this TextSurface& self, ::pltxt2htm::container::U8StringView text,
                           Font const& value) noexcept -> TextMetrics {
        if (value.size == 0) {
            return {};
        }
        auto prepared = PreparedLine{};
        return self.prepare(text, value, prepared) ? prepared.metrics : TextMetrics{};
    }

    constexpr void draw_text(this TextSurface& self, Point baseline, ::pltxt2htm::container::U8StringView text,
                             Style const& style) noexcept {
        if (text.is_empty() || style.font.size == 0 || style.foreground.alpha == 0) {
            return;
        }
        if (self.active() == false) {
            return;
        }
        if (details::finite(baseline.x) == false || details::finite(baseline.y) == false) {
            self.fail(Error::invalid_argument, "draw_text: invalid baseline");
            return;
        }
        auto prepared = PreparedLine{};
        if (self.prepare(text, style.font, prepared) == false) {
            return;
        }
        auto const state = details::ContextState{self.context};
        self.orient();
        // CoreText requires a y-up text coordinate system, including for marks.
        // Flip the local CTM about the baseline, leaving the text matrix upright.
        ::CGContextTranslateCTM(self.context, baseline.x, baseline.y);
        ::CGContextScaleCTM(self.context, 1, -1);
        ::CGContextSetTextMatrix(self.context, CGAffineTransformIdentity);
        ::CGContextSetTextPosition(self.context, 0, 0);
        ::CGContextSetTextDrawingMode(self.context, kCGTextFill);
        auto const color = style.foreground;
        ::CGContextSetRGBFillColor(self.context, color.red / 255.0, color.green / 255.0, color.blue / 255.0,
                                   color.alpha / 255.0);
        ::CTLineDraw(prepared.line.get(), self.context);
    }

    constexpr void draw_rect(this TextSurface& self, Rect rect, Color color) noexcept {
        if (color.alpha == 0 || rect.size.width == 0 || rect.size.height == 0) {
            return;
        }
        if (self.active() == false) {
            return;
        }
        if (rect.size.width < 0 || rect.size.height < 0 || details::finite(rect.origin.x) == false ||
            details::finite(rect.origin.y) == false || details::finite(rect.origin.x + rect.size.width) == false ||
            details::finite(rect.origin.y + rect.size.height) == false) {
            self.fail(Error::invalid_argument, "draw_rect: invalid rectangle");
            return;
        }
        auto const state = details::ContextState{self.context};
        self.orient();
        ::CGContextSetRGBFillColor(self.context, color.red / 255.0, color.green / 255.0, color.blue / 255.0,
                                   color.alpha / 255.0);
        ::CGContextFillRect(self.context,
                            ::CGRectMake(rect.origin.x, rect.origin.y, rect.size.width, rect.size.height));
    }

    constexpr void draw_line(this TextSurface& self, Point from, Point to, Color color, double thickness) noexcept {
        if (color.alpha == 0 || thickness == 0) {
            return;
        }
        if (self.active() == false) {
            return;
        }
        if (thickness < 0 || details::finite(thickness) == false || details::finite(from.x) == false ||
            details::finite(from.y) == false || details::finite(to.x) == false || details::finite(to.y) == false) {
            self.fail(Error::invalid_argument, "draw_line: invalid segment or thickness");
            return;
        }
        auto const state = details::ContextState{self.context};
        self.orient();
        ::CGContextSetRGBStrokeColor(self.context, color.red / 255.0, color.green / 255.0, color.blue / 255.0,
                                     color.alpha / 255.0);
        ::CGContextSetLineWidth(self.context, thickness);
        ::CGContextSetLineCap(self.context, kCGLineCapButt);
        ::CGContextSetLineDash(self.context, 0, nullptr, 0);
        CGPoint const points[]{{from.x, from.y}, {to.x, to.y}};
        ::CGContextStrokeLineSegments(self.context, points, 2);
    }
};

static_assert(::pltxt2htm::gui::TextSurface<TextSurface>);

} // namespace pltxt2htm::gui::macos

    #endif // TARGET_OS_OSX
#endif // __APPLE__ && __MACH__
