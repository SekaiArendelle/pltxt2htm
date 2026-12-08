/**
 * @file abi.hh
 * @brief Windows-only Direct2D 1.0 / DirectWrite COM ABI, without Windows SDK headers.
 * @details Slot order and layouts checked against Windows SDK 10.0.26100.0.
 *          Nested vtable prefixes preserve EVERY inherited slot. Unused slots are
 *          opaque function pointers and must never be called. In particular, the
 *          structure-returning getters are deliberately unavailable: their COM ABI
 *          differs from a free function returning a structure on some targets.
 */
#pragma once

#if defined(_WIN32) || defined(_WIN64)

    #include "../../sys/win32/user32.hh"
    #include "../../sys/win32/d2d1.hh"
    #include "../../sys/win32/dwrite.hh"
    #include "../../sys/push_macro.hh"

namespace pltxt2htm::gui::win32::abi {

namespace sys = ::pltxt2htm::sys_win32;
using Hresult = sys::Hresult;
using Uint = sys::Uint;
using Slot = void(PLTXT2HTM_DETAIL_STDCALL*)();

inline constexpr Hresult ok{};
inline constexpr auto failure = static_cast<Hresult>(0x80004005ul);
inline constexpr auto invalid_argument = static_cast<Hresult>(0x80070057ul);
inline constexpr auto unexpected = static_cast<Hresult>(0x8000FFFFul);
inline constexpr auto recreate_target = static_cast<Hresult>(0x8899000Cul);

[[nodiscard]]
constexpr auto failed(Hresult value) noexcept -> bool {
    return value < 0;
}

inline constexpr sys::Guid d2d_factory_id{0x06152247, 0x6F50, 0x465A, {0x92, 0x45, 0x11, 0x8B, 0xFD, 0x3B, 0x60, 0x07}};
inline constexpr sys::Guid write_factory_id{
    0xB859EE5A, 0xD838, 0x4B5B, {0xA2, 0xE8, 0x1A, 0xDC, 0x7D, 0x93, 0xDB, 0x48}};

    #pragma pack(push, 8)

struct PointF {
    float x;
    float y;
};

struct SizeU {
    Uint width;
    Uint height;
};

struct RectF {
    float left;
    float top;
    float right;
    float bottom;
};

struct ColorF {
    float red;
    float green;
    float blue;
    float alpha;
};

struct Matrix3x2 {
    float values[6];
};

struct PixelFormat {
    Uint format;
    Uint alpha_mode;
};

struct TargetProperties {
    Uint type;
    PixelFormat pixel_format;
    float dpi_x;
    float dpi_y;
    Uint usage;
    Uint minimum_feature_level;
};

struct HwndProperties {
    sys::WindowHandle window;
    SizeU pixel_size;
    Uint present_options;
};

struct BrushProperties {
    float opacity;
    Matrix3x2 transform;
};

struct WriteTextMetrics {
    float left;
    float top;
    float width;
    float width_including_trailing_whitespace;
    float height;
    float layout_width;
    float layout_height;
    Uint maximum_bidi_reordering_depth;
    Uint line_count;
};

struct WriteLineMetrics {
    Uint length;
    Uint trailing_whitespace_length;
    Uint newline_length;
    float height;
    float baseline;
    sys::Bool is_trimmed;
};

struct D2dFactory;
struct HwndTarget;
struct SolidBrush;
struct WriteFactory;
struct TextFormat;
struct TextLayout;

struct UnknownVtable {
    Hresult(PLTXT2HTM_DETAIL_STDCALL* query_interface)(void*, sys::Guid const&, void**);
    sys::Ulong(PLTXT2HTM_DETAIL_STDCALL* add_ref)(void*);
    sys::Ulong(PLTXT2HTM_DETAIL_STDCALL* release)(void*);
};

struct D2dFactoryVtable {
    UnknownVtable unknown; // 0..2: IUnknown
    Slot reload_system_metrics;
    Slot get_desktop_dpi;
    Slot create_rectangle_geometry;
    Slot create_rounded_rectangle_geometry;
    Slot create_ellipse_geometry;
    Slot create_geometry_group;
    Slot create_transformed_geometry;
    Slot create_path_geometry;
    Slot create_stroke_style;
    Slot create_drawing_state_block;
    Slot create_wic_bitmap_render_target;
    Hresult(PLTXT2HTM_DETAIL_STDCALL* create_hwnd_render_target)(void*, TargetProperties const*, HwndProperties const*,
                                                                 HwndTarget**); // 14
    Slot create_dxgi_surface_render_target;
    Slot create_dc_render_target;
};

struct RenderTargetVtable {
    UnknownVtable unknown; // 0..2: IUnknown
    Slot get_factory; // 3: ID2D1Resource
    Slot create_bitmap;
    Slot create_bitmap_from_wic_bitmap;
    Slot create_shared_bitmap;
    Slot create_bitmap_brush;
    Hresult(PLTXT2HTM_DETAIL_STDCALL* create_solid_color_brush)(void*, ColorF const*, BrushProperties const*,
                                                                SolidBrush**); // 8
    Slot create_gradient_stop_collection;
    Slot create_linear_gradient_brush;
    Slot create_radial_gradient_brush;
    Slot create_compatible_render_target;
    Slot create_layer;
    Slot create_mesh;
    void(PLTXT2HTM_DETAIL_STDCALL* draw_line)(void*, PointF, PointF, SolidBrush*, float, void*); // 15
    Slot draw_rectangle;
    void(PLTXT2HTM_DETAIL_STDCALL* fill_rectangle)(void*, RectF const*, SolidBrush*); // 17
    Slot draw_rounded_rectangle;
    Slot fill_rounded_rectangle;
    Slot draw_ellipse;
    Slot fill_ellipse;
    Slot draw_geometry;
    Slot fill_geometry;
    Slot fill_mesh;
    Slot fill_opacity_mask;
    Slot draw_bitmap;
    Slot draw_text; // Never used: only DrawTextLayout is exposed below.
    void(PLTXT2HTM_DETAIL_STDCALL* draw_text_layout)(void*, PointF, TextLayout*, SolidBrush*, Uint); // 28
    Slot draw_glyph_run;
    Slot set_transform;
    Slot get_transform;
    Slot set_antialias_mode;
    Slot get_antialias_mode;
    Slot set_text_antialias_mode;
    Slot get_text_antialias_mode;
    Slot set_text_rendering_params;
    Slot get_text_rendering_params;
    Slot set_tags;
    Slot get_tags;
    Slot push_layer;
    Slot pop_layer;
    Slot flush;
    Slot save_drawing_state;
    Slot restore_drawing_state;
    Slot push_axis_aligned_clip;
    Slot pop_axis_aligned_clip;
    void(PLTXT2HTM_DETAIL_STDCALL* clear)(void*, ColorF const*); // 47
    void(PLTXT2HTM_DETAIL_STDCALL* begin_draw)(void*); // 48
    Hresult(PLTXT2HTM_DETAIL_STDCALL* end_draw)(void*, unsigned long long*, unsigned long long*); // 49
    Slot get_pixel_format; // Structure return: intentionally opaque.
    void(PLTXT2HTM_DETAIL_STDCALL* set_dpi)(void*, float, float); // 51
    Slot get_dpi;
    Slot get_size; // Structure return: intentionally opaque.
    Slot get_pixel_size; // Structure return: intentionally opaque.
    Slot get_maximum_bitmap_size;
    Slot is_supported;
};

struct HwndTargetVtable {
    RenderTargetVtable target; // 0..56: ID2D1RenderTarget (including ID2D1Resource)
    Slot check_window_state;
    Hresult(PLTXT2HTM_DETAIL_STDCALL* resize)(void*, SizeU const*); // 58
    Slot get_hwnd;
};

struct SolidBrushVtable {
    UnknownVtable unknown;
    Slot get_factory; // ID2D1Resource
    Slot set_opacity; // ID2D1Brush
    Slot set_transform;
    Slot get_opacity;
    Slot get_transform;
    void(PLTXT2HTM_DETAIL_STDCALL* set_color)(void*, ColorF const*); // 8
    Slot get_color; // Structure return: intentionally opaque.
};

struct WriteFactoryVtable {
    UnknownVtable unknown;
    Slot get_system_font_collection;
    Slot create_custom_font_collection;
    Slot register_font_collection_loader;
    Slot unregister_font_collection_loader;
    Slot create_font_file_reference;
    Slot create_custom_font_file_reference;
    Slot create_font_face;
    Slot create_rendering_params;
    Slot create_monitor_rendering_params;
    Slot create_custom_rendering_params;
    Slot register_font_file_loader;
    Slot unregister_font_file_loader;
    Hresult(PLTXT2HTM_DETAIL_STDCALL* create_text_format)(void*, wchar_t const*, void*, Uint, Uint, Uint, float,
                                                          wchar_t const*, TextFormat**); // 15
    Slot create_typography;
    Slot get_gdi_interop; // Reserved only, never called.
    Hresult(PLTXT2HTM_DETAIL_STDCALL* create_text_layout)(void*, wchar_t const*, Uint, TextFormat*, float, float,
                                                          TextLayout**); // 18
    Slot create_gdi_compatible_text_layout;
    Slot create_ellipsis_trimming_sign;
    Slot create_text_analyzer;
    Slot create_number_substitution;
    Slot create_glyph_run_analysis;
};

struct TextFormatVtable {
    UnknownVtable unknown;
    Slot set_text_alignment;
    Slot set_paragraph_alignment;
    Hresult(PLTXT2HTM_DETAIL_STDCALL* set_word_wrapping)(void*, Uint); // 5
    Slot set_reading_direction;
    Slot set_flow_direction;
    Slot set_incremental_tab_stop;
    Slot set_trimming;
    Slot set_line_spacing;
    Slot get_text_alignment;
    Slot get_paragraph_alignment;
    Slot get_word_wrapping;
    Slot get_reading_direction;
    Slot get_flow_direction;
    Slot get_incremental_tab_stop;
    Slot get_trimming;
    Slot get_line_spacing;
    Slot get_font_collection;
    Slot get_font_family_name_length;
    Slot get_font_family_name;
    Slot get_font_weight;
    Slot get_font_style;
    Slot get_font_stretch;
    Slot get_font_size;
    Slot get_locale_name_length;
    Slot get_locale_name;
};

struct TextLayoutVtable {
    TextFormatVtable format; // 0..27: IDWriteTextFormat (including IUnknown)
    Slot set_max_width;
    Slot set_max_height;
    Slot set_font_collection;
    Slot set_font_family_name;
    Slot set_font_weight;
    Slot set_font_style;
    Slot set_font_stretch;
    Slot set_font_size;
    Slot set_underline;
    Slot set_strikethrough;
    Slot set_drawing_effect;
    Slot set_inline_object;
    Slot set_typography;
    Slot set_locale_name;
    Slot get_max_width;
    Slot get_max_height;
    Slot get_font_collection;
    Slot get_font_family_name_length;
    Slot get_font_family_name;
    Slot get_font_weight;
    Slot get_font_style;
    Slot get_font_stretch;
    Slot get_font_size;
    Slot get_underline;
    Slot get_strikethrough;
    Slot get_drawing_effect;
    Slot get_inline_object;
    Slot get_typography;
    Slot get_locale_name_length;
    Slot get_locale_name;
    Slot draw;
    Hresult(PLTXT2HTM_DETAIL_STDCALL* get_line_metrics)(void*, WriteLineMetrics*, Uint, Uint*); // 59
    Hresult(PLTXT2HTM_DETAIL_STDCALL* get_metrics)(void*, WriteTextMetrics*); // 60
    Slot get_overhang_metrics;
    Slot get_cluster_metrics;
    Slot determine_minimum_width;
    Slot hit_test_point;
    Slot hit_test_text_position;
    Slot hit_test_text_range;
};

struct D2dFactory {
    D2dFactoryVtable const* vtable;
};

struct HwndTarget {
    HwndTargetVtable const* vtable;
};

struct SolidBrush {
    SolidBrushVtable const* vtable;
};

struct WriteFactory {
    WriteFactoryVtable const* vtable;
};

struct TextFormat {
    TextFormatVtable const* vtable;
};

struct TextLayout {
    TextLayoutVtable const* vtable;
};

    #pragma pack(pop)

// These assertions also run in the freestanding x64/i686/ARM64 probes.
static_assert(sizeof(float) == 4 && sizeof(Hresult) == 4 && sizeof(wchar_t) == 2);
static_assert(sizeof(PointF) == 8 && sizeof(SizeU) == 8 && sizeof(RectF) == 16 && sizeof(ColorF) == 16);
static_assert(sizeof(TargetProperties) == 28 && sizeof(BrushProperties) == 28);
static_assert(sizeof(HwndProperties) == (sizeof(void*) == 8 ? 24 : 16));
static_assert(sizeof(WriteTextMetrics) == 36 && sizeof(WriteLineMetrics) == 24);
static_assert(sizeof(UnknownVtable) == 3 * sizeof(Slot));
static_assert(sizeof(D2dFactoryVtable) == 17 * sizeof(Slot));
static_assert(sizeof(RenderTargetVtable) == 57 * sizeof(Slot));
static_assert(sizeof(HwndTargetVtable) == 60 * sizeof(Slot));
static_assert(sizeof(SolidBrushVtable) == 10 * sizeof(Slot));
static_assert(sizeof(WriteFactoryVtable) == 24 * sizeof(Slot));
static_assert(sizeof(TextFormatVtable) == 28 * sizeof(Slot));
static_assert(sizeof(TextLayoutVtable) == 67 * sizeof(Slot));
static_assert(offsetof(D2dFactoryVtable, create_hwnd_render_target) == 14 * sizeof(Slot));
static_assert(offsetof(RenderTargetVtable, create_solid_color_brush) == 8 * sizeof(Slot));
static_assert(offsetof(RenderTargetVtable, draw_line) == 15 * sizeof(Slot));
static_assert(offsetof(RenderTargetVtable, fill_rectangle) == 17 * sizeof(Slot));
static_assert(offsetof(RenderTargetVtable, draw_text_layout) == 28 * sizeof(Slot));
static_assert(offsetof(RenderTargetVtable, clear) == 47 * sizeof(Slot));
static_assert(offsetof(RenderTargetVtable, begin_draw) == 48 * sizeof(Slot));
static_assert(offsetof(RenderTargetVtable, end_draw) == 49 * sizeof(Slot));
static_assert(offsetof(RenderTargetVtable, set_dpi) == 51 * sizeof(Slot));
static_assert(offsetof(HwndTargetVtable, resize) == 58 * sizeof(Slot));
static_assert(offsetof(SolidBrushVtable, set_color) == 8 * sizeof(Slot));
static_assert(offsetof(WriteFactoryVtable, create_text_format) == 15 * sizeof(Slot));
static_assert(offsetof(WriteFactoryVtable, create_text_layout) == 18 * sizeof(Slot));
static_assert(offsetof(TextFormatVtable, set_word_wrapping) == 5 * sizeof(Slot));
static_assert(offsetof(TextLayoutVtable, get_line_metrics) == 59 * sizeof(Slot));
static_assert(offsetof(TextLayoutVtable, get_metrics) == 60 * sizeof(Slot));
static_assert(offsetof(WriteTextMetrics, line_count) == 32);
static_assert(offsetof(WriteLineMetrics, baseline) == 16);

} // namespace pltxt2htm::gui::win32::abi

    #include "../../sys/pop_macro.hh"

#endif
