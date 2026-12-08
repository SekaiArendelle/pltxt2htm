/**
 * @file text_surface.hh
 * @brief Windows-only, SDK-free Direct2D/DirectWrite TextSurface; no GDI rendering.
 * @details Link user32, d2d1 and dwrite. All operations belong to the creating
 *          thread. initialize()/begin()/end() report HRESULTs; last_error() also
 *          diagnoses failures in the non-throwing generic surface contract.
 *          On D2DERR_RECREATE_TARGET, end() drops the target AND its brush; the
 *          next begin() recreates them. Formats/layouts are device independent.
 *          Resize failures also discard the possibly unusable target.
 *
 *          This MVP paints shaped text and flat primitives. The generic renderer
 *          owns backgrounds, underline/strike lines and baseline_shift/voffset;
 *          draw_text must not apply them a second time. Voffset is limited to that
 *          baseline translation; there is no independent per-glyph positioning.
 *          Images use the renderer's alt text; complex resources and LaTeX need
 *          separate renderers. There is no inline-object/image decoder, math engine
 *          or resource loader.
 */
#pragma once

#if defined(_WIN32) || defined(_WIN64)

    #include <limits>

    #include "../rich_text.hh"
    #include "com_ptr.hh"
    #include "utf16.hh"

namespace pltxt2htm::gui::win32 {

struct Failure {
    abi::Hresult code{};
    char const* operation{}; ///< Static diagnostic text, or nullptr on success.
};

namespace details {

[[nodiscard]]
constexpr auto fits_float(double value) noexcept -> bool {
    constexpr auto limit = static_cast<double>((::std::numeric_limits<float>::max)());
    return value >= -limit && value <= limit; // Also rejects NaN and infinities.
}

[[nodiscard]]
constexpr auto color_f(Color value) noexcept -> abi::ColorF {
    return {value.red / 255.0f, value.green / 255.0f, value.blue / 255.0f, value.alpha / 255.0f};
}

[[nodiscard]]
constexpr auto font_family(::pltxt2htm::container::U8StringView family) noexcept
    -> ::pltxt2htm::container::U8StringView {
    if (family.is_empty() || family == u8"sans-serif") {
        return u8"Segoe UI";
    }
    if (family == u8"serif") {
        return u8"Times New Roman";
    }
    return family == u8"monospace" ? ::pltxt2htm::container::U8StringView{u8"Consolas"} : family;
}

} // namespace details

class TextSurface {
    ComPtr<abi::D2dFactory> factory{};
    ComPtr<abi::WriteFactory> write_factory{};
    ComPtr<abi::HwndTarget> target{};
    ComPtr<abi::SolidBrush> brush{};
    ComPtr<abi::TextFormat> format{};
    ::pltxt2htm::container::U8String cached_family{};
    double cached_size{};
    bool cached_bold{};
    bool cached_italic{};
    abi::sys::WindowHandle window{};
    abi::SizeU pixels{};
    float dpi_x{96};
    float dpi_y{96};
    bool drawing{};
    bool recreation_pending{};
    Failure error{};

    struct PreparedLayout {
        // Reverse destruction order keeps text alive until AFTER layout Release.
        ::pltxt2htm::container::WString text{};
        ComPtr<abi::TextLayout> layout{};
        TextMetrics metrics{};
    };

    constexpr auto check(this TextSurface& self, abi::Hresult code, char const* operation) noexcept -> bool {
        if (abi::failed(code)) {
            self.error = {code, operation};
            self.recreation_pending = self.recreation_pending || code == abi::recreate_target;
            return false;
        }
        return true;
    }

    constexpr void discard_target(this TextSurface& self) noexcept {
        self.brush.reset();
        self.target.reset();
        self.recreation_pending = false;
    }

    [[nodiscard]]
    constexpr auto ensure_target(this TextSurface& self) noexcept -> bool {
        if (self.target) {
            return true;
        }
        if (self.window == nullptr || !self.factory || self.pixels.width == 0 || self.pixels.height == 0) {
            return self.check(abi::unexpected, "begin: no window, factory or nonzero client size");
        }
        auto const properties = abi::TargetProperties{0, {0, 0}, self.dpi_x, self.dpi_y, 0, 0};
        auto const hwnd_properties = abi::HwndProperties{self.window, self.pixels, 0};
        auto const result = self.factory->vtable->create_hwnd_render_target(
            self.factory.get(), ::std::addressof(properties), ::std::addressof(hwnd_properties), self.target.put());
        if (self.check(result, "ID2D1Factory::CreateHwndRenderTarget") == false) {
            self.discard_target();
            return false;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto ensure_brush(this TextSurface& self, Color color) noexcept -> bool {
        if (self.drawing == false) {
            return self.check(abi::unexpected, "draw: begin() is required");
        }
        if (self.recreation_pending) {
            return false; // EndDraw still needs to run, but this frame cannot recover.
        }
        auto const value = details::color_f(color);
        if (self.brush) {
            self.brush->vtable->set_color(self.brush.get(), ::std::addressof(value));
            return true;
        }
        if (self.check(self.target->vtable->target.create_solid_color_brush(self.target.get(), ::std::addressof(value),
                                                                            nullptr, self.brush.put()),
                       "ID2D1RenderTarget::CreateSolidColorBrush") == false) {
            self.brush.reset();
            return false;
        }
        return true;
    }

    [[nodiscard]]
    constexpr auto ensure_format(this TextSurface& self, Font const& font) noexcept -> bool {
        if (!self.write_factory || font.size <= 0 || details::fits_float(font.size) == false) {
            return self.check(abi::invalid_argument, "measure: no DirectWrite factory or invalid font size");
        }
        auto const family = details::font_family(font.family);
        for (auto const unit : family) {
            if (unit == 0) {
                return self.check(abi::invalid_argument, "font family contains an embedded NUL");
            }
        }
        if (self.format && self.cached_family == family && self.cached_size == font.size &&
            self.cached_bold == font.bold && self.cached_italic == font.italic) {
            return true;
        }
        auto const wide_family = ::pltxt2htm::gui::win32::to_utf16(family);
        auto replacement = ComPtr<abi::TextFormat>{};
        if (self.check(self.write_factory->vtable->create_text_format(
                           self.write_factory.get(), wide_family.c_str(), nullptr, font.bold ? 700u : 400u,
                           font.italic ? 2u : 0u, 5u, static_cast<float>(font.size), L"", replacement.put()),
                       "IDWriteFactory::CreateTextFormat") == false) {
            return false;
        }
        if (self.check(replacement->vtable->set_word_wrapping(replacement.get(), 1u),
                       "IDWriteTextFormat::SetWordWrapping(NO_WRAP)") == false) {
            return false;
        }
        self.format = ::std::move(replacement);
        self.cached_family = ::pltxt2htm::container::U8String{family};
        self.cached_size = font.size;
        self.cached_bold = font.bold;
        self.cached_italic = font.italic;
        return true;
    }

    [[nodiscard]]
    constexpr auto prepare(this TextSurface& self, ::pltxt2htm::container::U8StringView text, Font const& font,
                           PreparedLayout& prepared) noexcept -> bool {
        if (self.ensure_format(font) == false) {
            return false;
        }
        prepared.text = ::pltxt2htm::gui::win32::to_utf16(text);
        if (prepared.text.size() > (::std::numeric_limits<abi::Uint>::max)()) {
            return self.check(abi::invalid_argument, "CreateTextLayout: UTF-16 length exceeds UINT32");
        }
        constexpr float extent = 1.0e9f; // NO_WRAP; this is a layout box, not a clipping rectangle.
        if (self.check(self.write_factory->vtable->create_text_layout(self.write_factory.get(), prepared.text.c_str(),
                                                                      static_cast<abi::Uint>(prepared.text.size()),
                                                                      self.format.get(), extent, extent,
                                                                      prepared.layout.put()),
                       "IDWriteFactory::CreateTextLayout") == false) {
            return false;
        }
        auto metrics = abi::WriteTextMetrics{};
        if (self.check(prepared.layout->vtable->get_metrics(prepared.layout.get(), ::std::addressof(metrics)),
                       "IDWriteTextLayout::GetMetrics") == false) {
            return false;
        }
        if (metrics.line_count == 0 || metrics.line_count > prepared.text.size() + 1) {
            return self.check(abi::failure, "GetMetrics: invalid line count");
        }
        auto lines = ::pltxt2htm::container::Vector<abi::WriteLineMetrics>{};
        lines.resize(metrics.line_count);
        abi::Uint count{};
        if (self.check(prepared.layout->vtable->get_line_metrics(prepared.layout.get(), lines.data(),
                                                                 metrics.line_count, ::std::addressof(count)),
                       "IDWriteTextLayout::GetLineMetrics") == false) {
            return false;
        }
        auto const baseline = static_cast<double>(lines.front().baseline);
        auto const height = static_cast<double>(metrics.height);
        auto const width = static_cast<double>(metrics.width_including_trailing_whitespace);
        if (count == 0 || details::fits_float(baseline) == false || baseline < 0 ||
            details::fits_float(height) == false || height < baseline || details::fits_float(width) == false ||
            width < 0) {
            return self.check(abi::failure, "GetMetrics/GetLineMetrics: invalid dimensions");
        }
        prepared.metrics = {width, baseline, height - baseline, 0};
        return true;
    }

public:
    constexpr TextSurface() noexcept = default;

    /// Optional dependency injection: parameters own references to compatible factories.
    constexpr TextSurface(ComPtr<abi::D2dFactory> d2d, ComPtr<abi::WriteFactory> write) noexcept
        : factory{::std::move(d2d)},
          write_factory{::std::move(write)} {
    }

    TextSurface(TextSurface const&) = delete;
    TextSurface(TextSurface&&) = delete;
    auto operator=(TextSurface const&) & -> TextSurface& = delete;
    auto operator=(TextSurface&&) & -> TextSurface& = delete;

    constexpr ~TextSurface() {
        if (drawing) {
            [[maybe_unused]] auto const result = end();
        }
    }

    [[nodiscard]]
    constexpr auto last_error(this TextSurface const& self) noexcept -> Failure {
        return self.error;
    }

    constexpr void clear_error(this TextSurface& self) noexcept {
        self.error = {};
    }

    /// HWND is borrowed and must outlive this binding; dimensions are physical pixels.
    [[nodiscard]]
    constexpr auto initialize(this TextSurface& self, abi::sys::WindowHandle hwnd, abi::Uint width, abi::Uint height,
                              float dpi = 96) noexcept -> abi::Hresult {
        if (self.drawing || hwnd == nullptr || dpi <= 0 || details::fits_float(dpi) == false) {
            self.check(abi::invalid_argument, "initialize: invalid window/DPI or active frame");
            return self.error.code;
        }
        self.error = {};
        self.discard_target();
        self.window = hwnd;
        self.pixels = {width, height};
        self.dpi_x = self.dpi_y = dpi;
        if (!self.factory) {
            void* raw{};
            auto const result = abi::sys::D2D1CreateFactory(abi::sys::D2d1FactoryType::SingleThreaded,
                                                            abi::d2d_factory_id, nullptr, ::std::addressof(raw));
            self.factory = ComPtr<abi::D2dFactory>{static_cast<abi::D2dFactory*>(raw)};
            if (self.check(result, "D2D1CreateFactory") == false) {
                self.factory.reset();
                return result;
            }
        }
        if (!self.write_factory) {
            abi::sys::Unknown* raw{};
            auto const result = abi::sys::DWriteCreateFactory(abi::sys::DwriteFactoryType::Shared,
                                                              abi::write_factory_id, ::std::addressof(raw));
            self.write_factory = ComPtr<abi::WriteFactory>{reinterpret_cast<abi::WriteFactory*>(raw)};
            if (self.check(result, "DWriteCreateFactory") == false) {
                self.write_factory.reset();
                return result;
            }
        }
        return abi::ok;
    }

    /// Closes an active frame if necessary, then releases window-dependent resources.
    constexpr void detach(this TextSurface& self) noexcept {
        if (self.drawing) {
            [[maybe_unused]] auto const result = self.end();
        }
        self.discard_target();
        self.window = nullptr;
    }

    [[nodiscard]]
    constexpr auto resize(this TextSurface& self, abi::Uint width, abi::Uint height) noexcept -> abi::Hresult {
        if (self.drawing) {
            self.check(abi::unexpected, "Resize during an active frame");
            return self.error.code;
        }
        self.pixels = {width, height};
        if (width == 0 || height == 0) { // Minimized windows do not need a target.
            self.discard_target();
            return abi::ok;
        }
        if (!self.target) {
            return abi::ok;
        }
        auto const result = self.target->vtable->resize(self.target.get(), ::std::addressof(self.pixels));
        if (self.check(result, "ID2D1HwndRenderTarget::Resize") == false) {
            self.discard_target(); // SDK: ANY failed Resize may leave a zombie target.
        }
        return result;
    }

    [[nodiscard]]
    constexpr auto set_dpi(this TextSurface& self, float x, float y) noexcept -> abi::Hresult {
        if (self.drawing || x <= 0 || y <= 0 || details::fits_float(x) == false || details::fits_float(y) == false) {
            self.check(abi::invalid_argument, "SetDpi: invalid DPI or active frame");
            return self.error.code;
        }
        self.dpi_x = x;
        self.dpi_y = y;
        if (self.target) {
            self.target->vtable->target.set_dpi(self.target.get(), x, y);
        }
        return abi::ok;
    }

    [[nodiscard]]
    constexpr auto begin(this TextSurface& self) noexcept -> abi::Hresult {
        if (self.drawing) {
            self.check(abi::unexpected, "BeginDraw: a frame is already active");
            return self.error.code;
        }
        self.error = {};
        if (self.ensure_target() == false) {
            return self.error.code;
        }
        self.target->vtable->target.begin_draw(self.target.get());
        self.drawing = true;
        return abi::ok;
    }

    constexpr void clear(this TextSurface& self, Color color = {255, 255, 255}) noexcept {
        if (self.drawing == false) {
            self.check(abi::unexpected, "Clear: begin() is required");
            return;
        }
        auto const value = details::color_f(color);
        self.target->vtable->target.clear(self.target.get(), ::std::addressof(value));
    }

    /// Always balances BeginDraw, even after a measure/brush failure in the frame.
    [[nodiscard]]
    constexpr auto end(this TextSurface& self) noexcept -> abi::Hresult {
        if (self.drawing == false) {
            self.check(abi::unexpected, "EndDraw: no active frame");
            return self.error.code;
        }
        auto const result = self.target->vtable->target.end_draw(self.target.get(), nullptr, nullptr);
        self.drawing = false;
        self.check(result, "ID2D1RenderTarget::EndDraw");
        if (self.recreation_pending) {
            if (self.error.code != abi::recreate_target) {
                self.error = {abi::recreate_target, "Direct2D target lost during frame"};
            }
            self.discard_target();
        }
        return self.error.code;
    }

    [[nodiscard]]
    constexpr auto measure(this TextSurface& self, ::pltxt2htm::container::U8StringView text, Font const& font) noexcept
        -> TextMetrics {
        if (font.size == 0) {
            return {};
        }
        auto prepared = PreparedLayout{};
        return self.prepare(text, font, prepared) ? prepared.metrics : TextMetrics{};
    }

    constexpr void draw_text(this TextSurface& self, Point baseline, ::pltxt2htm::container::U8StringView text,
                             Style const& style) noexcept {
        if (text.is_empty() || style.font.size == 0 || style.foreground.alpha == 0) {
            return;
        }
        auto prepared = PreparedLayout{};
        if (self.prepare(text, style.font, prepared) == false || self.ensure_brush(style.foreground) == false) {
            return;
        }
        auto const top = baseline.y - prepared.metrics.ascent;
        if (details::fits_float(baseline.x) == false || details::fits_float(top) == false) {
            self.check(abi::invalid_argument, "DrawTextLayout: invalid baseline");
            return;
        }
        self.target->vtable->target.draw_text_layout(self.target.get(),
                                                     {static_cast<float>(baseline.x), static_cast<float>(top)},
                                                     prepared.layout.get(), self.brush.get(), 0);
    }

    constexpr void draw_rect(this TextSurface& self, Rect rect, Color color) noexcept {
        if (color.alpha == 0 || rect.size.width == 0 || rect.size.height == 0) {
            return;
        }
        auto const right = rect.origin.x + rect.size.width;
        auto const bottom = rect.origin.y + rect.size.height;
        if (rect.size.width < 0 || rect.size.height < 0 || details::fits_float(rect.origin.x) == false ||
            details::fits_float(rect.origin.y) == false || details::fits_float(right) == false ||
            details::fits_float(bottom) == false) {
            self.check(abi::invalid_argument, "FillRectangle: invalid rectangle");
            return;
        }
        if (self.ensure_brush(color)) {
            auto const value = abi::RectF{static_cast<float>(rect.origin.x), static_cast<float>(rect.origin.y),
                                          static_cast<float>(right), static_cast<float>(bottom)};
            self.target->vtable->target.fill_rectangle(self.target.get(), ::std::addressof(value), self.brush.get());
        }
    }

    constexpr void draw_line(this TextSurface& self, Point from, Point to, Color color, double thickness) noexcept {
        if (color.alpha == 0 || thickness == 0) {
            return;
        }
        if (thickness < 0 || details::fits_float(thickness) == false || details::fits_float(from.x) == false ||
            details::fits_float(from.y) == false || details::fits_float(to.x) == false ||
            details::fits_float(to.y) == false) {
            self.check(abi::invalid_argument, "DrawLine: invalid segment/thickness");
            return;
        }
        if (self.ensure_brush(color)) {
            self.target->vtable->target.draw_line(self.target.get(),
                                                  {static_cast<float>(from.x), static_cast<float>(from.y)},
                                                  {static_cast<float>(to.x), static_cast<float>(to.y)},
                                                  self.brush.get(), static_cast<float>(thickness), nullptr);
        }
    }
};

static_assert(::pltxt2htm::gui::TextSurface<TextSurface>);

} // namespace pltxt2htm::gui::win32

#endif
