/**
 * @file for_plunity_text.hh
 * @brief Advanced HTML backend for pltxt2htm
 * @details Generates full-featured HTML output with comprehensive support for
 *          Physics-Lab tags, Markdown syntax, and HTML elements.
 */

#pragma once

#include <cstddef>
#include "../call_stack.hh"
#include "../../container/string.hh"
#include "../../container/string_view.hh"
#include "../../ast/value_unit.hh"
#include "../../ast/vertical_align_value.hh"
#include "frame_context.hh"
#include "code/for_plunity.hh"
#include "html_escape.hh"
#include "../parser/text_parsing.hh"
#include "../utils.hh"
#include "../contracts.hh"
#include "../macros/push_contracts.hh"

namespace pltxt2htm::details {

constexpr void append_character_reference_code_point_to_plunity_richtext(
    char32_t code_point, ::pltxt2htm::container::U8String& out) noexcept {
    if (::pltxt2htm::details::is_ascii_control_code_point(code_point)) {
        code_point = char32_t{0xFFFD};
    }
    if (code_point == U'<') {
        out.append(u8"<size=20>\uff1c</size>");
        return;
    }
    if (code_point == U'>') {
        out.append(u8"<size=20>\uff1e</size>");
        return;
    }
    if (code_point == U' ') {
        out.append(u8"\u00A0");
        return;
    }
    auto const encoded = ::pltxt2htm::details::encode_utf8_code_point(code_point);
    out.append(::pltxt2htm::container::U8StringView{encoded.code_units.data(), encoded.size});
}

/**
 * @brief Append an entity reference from a rendered code AST to Unity Rich Text output.
 * @details Uses the same HTML character-reference rules as the parser, while escaping
 *          decoded angle brackets so TextMeshPro cannot interpret them as tags.
 */
constexpr void append_entity_reference_to_plunity_richtext(::pltxt2htm::container::U8StringView const value_view,
                                                           ::pltxt2htm::container::U8String& out) noexcept {
    ::pltxt2htm::container::U8String reference{};
    reference.reserve(value_view.size() + 2);
    reference.push_back(u8'&');
    reference.append(value_view);
    reference.push_back(u8';');
    auto const decoded =
        ::pltxt2htm::details::try_decode_character_reference(::pltxt2htm::container::U8StringView{reference});
    if (decoded.has_value() == false) {
        out.push_back(u8'&');
        out.append(value_view);
        out.push_back(u8';');
        return;
    }
    auto const& character_reference = decoded.value();
    ::pltxt2htm::details::append_character_reference_code_point_to_plunity_richtext(
        character_reference.first_code_point, out);
    if (character_reference.has_second_code_point()) {
        ::pltxt2htm::details::append_character_reference_code_point_to_plunity_richtext(
            character_reference.second_code_point, out);
    }
}

/**
 * @brief Convert a simple (leaf-only) AST to Unity Rich Text with unescaping.
 * @param ast The AST to convert (should only contain leaf/character-like nodes).
 * @param[out] out Output buffer receiving the Unity Rich Text string.
 */
constexpr void convert_simple_pltxt_ast_to_plunity_richtext(::pltxt2htm::Ast const& ast,
                                                            ::pltxt2htm::container::U8String& out) noexcept {
    out.reserve(out.size() + ast.size() * 6);
    for (auto&& node : ast) {
        switch (node.get_node_kind()) {
        case ::pltxt2htm::NodeKind::text: {
            auto&& active_node = node.as_text();
            out.append(active_node.begin(), active_node.end());
            continue;
        }
        case ::pltxt2htm::NodeKind::invalid_utf8: {
            out.append(u8"\uFFFD");
            continue;
        }
        case ::pltxt2htm::NodeKind::line_break: {
            out.push_back(u8'\n');
            continue;
        }
        case ::pltxt2htm::NodeKind::space: {
            out.append(u8"\u00A0");
            continue;
        }
        case ::pltxt2htm::NodeKind::ampersand: {
            out.push_back(u8'&');
            continue;
        }
        case ::pltxt2htm::NodeKind::single_quote: {
            out.push_back(u8'\'');
            continue;
        }
        case ::pltxt2htm::NodeKind::double_quote: {
            out.push_back(u8'\"');
            continue;
        }
        case ::pltxt2htm::NodeKind::less_than: {
            out.push_back(u8'<');
            continue;
        }
        case ::pltxt2htm::NodeKind::greater_than: {
            out.push_back(u8'>');
            continue;
        }
        case ::pltxt2htm::NodeKind::tab: {
            out.push_back(u8'\t');
            continue;
        }
        case ::pltxt2htm::NodeKind::md_escape: {
            auto&& active_node = node.as_md_escape();
            out.push_back(active_node.get_character());
            continue;
        }
        default:
            [[unlikely]] {
                pltxt2htm_unreachable(u8"Unexpected node kind in Unity text escaping");
            }
        }
    }
}

/**
 * @brief Convert AST nodes to Unity Rich Text format.
 * @details Generates Unity Rich Text with support for Physics-Lab tags,
 *          Markdown syntax, and HTML-like elements mapped to Unity-compatible tags.
 *          Uses a goto-based state machine to avoid stack overflow.
 * Contract mode follows PLTXT2HTM_CONTRACTS.
 * @param ast_init The AST to convert.
 * @param project Project identifier for Physics-Lab context.
 * @param visitor Visitor identifier for Physics-Lab context.
 * @param author Author identifier for Physics-Lab context.
 * @param coauthors Co-authors identifier for Physics-Lab context.
 * @return A string containing Unity Rich Text output.
 */
[[nodiscard]]
constexpr auto plunity_text_backend(::pltxt2htm::Ast const& ast_init, ::pltxt2htm::container::U8StringView project,
                                    ::pltxt2htm::container::U8StringView visitor,
                                    ::pltxt2htm::container::U8StringView author,
                                    ::pltxt2htm::container::U8StringView coauthors) noexcept
    -> ::pltxt2htm::container::U8String {
    ::pltxt2htm::container::U8String result{};
    ::pltxt2htm::details::CallStack<BackendFrame> call_stack{};
    call_stack.push_frame(BackendFrame(ast_init, ::pltxt2htm::NodeKind::group));
    ::std::size_t list_nesting_depth{};

entry:
    while (true) {
        auto&& current_frame = call_stack.current_frame();
        auto&& next = current_frame.next;
        auto const end = current_frame.end;
        while (next != end) {
            auto const& node = *next;
            ++next;

            switch (node.get_node_kind()) /* -Werror=switch */ {
            case ::pltxt2htm::NodeKind::text: {
                auto const& active_node = node.as_text();
                result.append(active_node.begin(), active_node.end());
                continue;
            }
            case ::pltxt2htm::NodeKind::invalid_utf8: {
                result.append(u8"\uFFFD");
                continue;
            }
            case ::pltxt2htm::NodeKind::group: {
                auto const& active_node = node.as_group();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::space: {
                result.append(u8"\u00A0");
                continue;
            }
            case ::pltxt2htm::NodeKind::ampersand: {
                result.push_back(u8'&');
                continue;
            }
            case ::pltxt2htm::NodeKind::single_quote: {
                result.push_back(u8'\'');
                continue;
            }
            case ::pltxt2htm::NodeKind::double_quote: {
                result.push_back(u8'\"');
                continue;
            }
            case ::pltxt2htm::NodeKind::less_than: {
                result.append(u8"<size=20>\uff1c</size>");
                continue;
            }
            case ::pltxt2htm::NodeKind::greater_than: {
                result.append(u8"<size=20>\uff1e</size>");
                continue;
            }
            case ::pltxt2htm::NodeKind::tab: {
                result.push_back(u8'\t');
                continue;
            }
            case ::pltxt2htm::NodeKind::unity_color: {
                auto const& active_node = node.as_unity_color();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_color));
                result.append(u8"<color=");
                result.append(active_node.get_color());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_a: {
                auto const& active_node = node.as_pl_a();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_a));
                constexpr auto open_tag = ::pltxt2htm::details::concat(
                    U8LiteralString{u8"<color="}, ::pltxt2htm::PlA::get_color_literal(), U8LiteralString{u8">"});
                result.append(::pltxt2htm::container::U8StringView{open_tag});
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_experiment: {
                auto const& active_node = node.as_pl_experiment();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_experiment));
                result.append(u8"<experiment=");
                result.append(active_node.get_id().as_string());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussion: {
                auto const& active_node = node.as_pl_discussion();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_discussion));
                result.append(u8"<discussion=");
                result.append(active_node.get_id().as_string());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_experiments: {
                auto const& active_node = node.as_pl_experiments();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_experiments));
                result.append(u8"<experiments=");
                result.append(active_node.get_value());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussions: {
                auto const& active_node = node.as_pl_discussions();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_discussions));
                result.append(u8"<discussions=");
                result.append(active_node.get_value());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_external: {
                auto const& active_node = node.as_pl_external();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_external));
                result.append(u8"<external=");
                result.append(active_node.get_url().as_string());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_link: {
                auto const& active_node = node.as_unity_link();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_link));
                result.append(u8"<link=\"");
                result.append(active_node.get_url().as_string());
                result.append(u8"\">");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_user: {
                auto const& active_node = node.as_pl_user();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_user));
                result.append(u8"<user=");
                result.append(active_node.get_id().as_string());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_trigger: {
                auto const& active_node = node.as_pl_trigger();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_trigger));
                result.append(u8"<trigger=");
                result.append(active_node.get_value());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_internal: {
                auto const& active_node = node.as_pl_internal();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_internal));
                result.append(u8"<internal=");
                result.append(active_node.get_value());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_size: {
                auto const& active_node = node.as_unity_size();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_size));
                result.append(u8"<size=");
                auto const& unity_size = active_node.get_font_size();
                result.append(::pltxt2htm::details::double2str(unity_size.get_value()));
                switch (unity_size.get_unit()) /* -Werror=switch */ {
                case ::pltxt2htm::Unit::percent: {
                    result.push_back(u8'%');
                    break;
                }
                case ::pltxt2htm::Unit::em: {
                    result.append(u8"em");
                    break;
                }
                case ::pltxt2htm::Unit::px: {
                    break;
                }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                default:
                    [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected unit for size");
                    }
#endif
                }
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_voffset: {
                auto const& active_node = node.as_unity_voffset();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_voffset));
                auto const voffset = active_node.get_value();
                result.append(u8"<voffset=");
                result.append(::pltxt2htm::details::ptrdiff_t2str(voffset.value));
                switch (voffset.unit) /* -Werror=switch */ {
                case ::pltxt2htm::Unit::em: {
                    result.append(u8"em");
                    break;
                }
                case ::pltxt2htm::Unit::px: {
                    result.append(u8"px");
                    break;
                }
                case ::pltxt2htm::Unit::percent:
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    [[fallthrough]];
                default:
#endif
                    [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected unit for voffset");
                    }
                }
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_align: {
                auto const& active_node = node.as_unity_align();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_align));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                auto const align = active_node.get_align();
                switch (align) /* -Werror=switch */ {
                case ::pltxt2htm::TextAlign::left: {
                    result.append(u8"<align=left>");
                    break;
                }
                case ::pltxt2htm::TextAlign::center: {
                    result.append(u8"<align=center>");
                    break;
                }
                case ::pltxt2htm::TextAlign::right: {
                    result.append(u8"<align=right>");
                    break;
                }
                case ::pltxt2htm::TextAlign::justify: {
                    result.append(u8"<align=justified>");
                    break;
                }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                default:
                    [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected unit for align");
                    }
#endif
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_margin: {
                auto const& active_node = node.as_unity_margin();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_margin));
                auto const margin_left = active_node.get_left();
                auto const margin_right = active_node.get_right();
                result.append(u8"<margin");
                if (margin_left.has_value()) {
                    result.append(u8" left=");
                    auto const& margin_value = margin_left.value();
                    result.append(::pltxt2htm::details::size_t2str(margin_value.value));
                    switch (margin_value.unit) /* -Werror=switch */ {
                    case ::pltxt2htm::Unit::percent: {
                        result.push_back(u8'%');
                        break;
                    }
                    case ::pltxt2htm::Unit::em: {
                        result.append(u8"em");
                        break;
                    }
                    case ::pltxt2htm::Unit::px: {
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for margin");
                        }
#endif
                    }
                }
                if (margin_right.has_value()) {
                    result.append(u8" right=");
                    auto const& margin_value = margin_right.value();
                    result.append(::pltxt2htm::details::size_t2str(margin_value.value));
                    switch (margin_value.unit) /* -Werror=switch */ {
                    case ::pltxt2htm::Unit::percent: {
                        result.push_back(u8'%');
                        break;
                    }
                    case ::pltxt2htm::Unit::em: {
                        result.append(u8"em");
                        break;
                    }
                    case ::pltxt2htm::Unit::px: {
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for margin");
                        }
#endif
                    }
                }
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_div: {
                auto const& active_node = node.as_html_div();
                // An HTML <div style="margin-left:...;margin-right:..."> maps back to the Unity TMP margin tag.
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_div));
                auto const margin_left = active_node.get_left();
                auto const margin_right = active_node.get_right();
                result.append(u8"<margin");
                if (margin_left.has_value()) {
                    result.append(u8" left=");
                    auto const& margin_value = margin_left.value();
                    result.append(::pltxt2htm::details::size_t2str(margin_value.value));
                    switch (margin_value.unit) /* -Werror=switch */ {
                    case ::pltxt2htm::Unit::percent: {
                        result.push_back(u8'%');
                        break;
                    }
                    case ::pltxt2htm::Unit::em: {
                        result.append(u8"em");
                        break;
                    }
                    case ::pltxt2htm::Unit::px: {
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for div");
                        }
#endif
                    }
                }
                if (margin_right.has_value()) {
                    result.append(u8" right=");
                    auto const& margin_value = margin_right.value();
                    result.append(::pltxt2htm::details::size_t2str(margin_value.value));
                    switch (margin_value.unit) /* -Werror=switch */ {
                    case ::pltxt2htm::Unit::percent: {
                        result.push_back(u8'%');
                        break;
                    }
                    case ::pltxt2htm::Unit::em: {
                        result.append(u8"em");
                        break;
                    }
                    case ::pltxt2htm::Unit::px: {
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for div");
                        }
#endif
                    }
                }
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_span: {
                auto const& active_node = node.as_html_span();
                auto const& span_color = active_node.get_color();
                auto const& span_font_size = active_node.get_font_size();
                auto const& span_vertical_align = active_node.get_vertical_align();
                bool const has_color = !span_color.is_empty();
                bool const has_font_size = span_font_size.has_value();
                // Only px lengths map to <voffset>; keywords/percent have no TMP_Text equivalent.
                bool const has_vertical_align = [&] {
                    if (span_vertical_align.has_value() == false) {
                        return false;
                    }
                    auto const& val = span_vertical_align.value();
                    return val.get_kind() == ::pltxt2htm::VerticalAlignKind::length &&
                           val.get_length().unit == ::pltxt2htm::Unit::px;
                }();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(),
                                 BackendContextWithHtmlSpanInfo{.has_color = has_color,
                                                                .has_font_size = has_font_size,
                                                                .has_vertical_align = has_vertical_align}));
                if (has_color) {
                    result.append(u8"<color=");
                    result.append(span_color);
                    result.push_back(u8'>');
                }
                if (has_font_size) {
                    auto const& font_size = span_font_size.value();
                    result.append(u8"<size=");
                    switch (font_size.get_unit()) /* -Werror=switch */ {
                    case ::pltxt2htm::Unit::percent: {
                        result.append(::pltxt2htm::details::double2str(font_size.get_value()));
                        result.push_back(u8'%');
                        break;
                    }
                    case ::pltxt2htm::Unit::em: {
                        result.append(::pltxt2htm::details::double2str(font_size.get_value()));
                        result.append(u8"em");
                        break;
                    }
                    case ::pltxt2htm::Unit::px: {
                        // plunity <size> counts two scale units per CSS px; match the /2 applied
                        // by the plunity->plweb mapping (e.g. 12.5px -> <size=25>, size=11 -> 6px).
                        // Doubling must stay within FontSize::max_value, so sizes above half the
                        // maximum saturate at the maximum.
                        constexpr double max_font_size{::pltxt2htm::FontSize::max_value};
                        if (font_size.get_value() > max_font_size / 2) {
                            result.append(::pltxt2htm::details::double2str(max_font_size));
                        }
                        else {
                            result.append(::pltxt2htm::details::double2str(font_size.get_value() * 2));
                        }
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for font size");
                        }
#endif
                    }
                    result.push_back(u8'>');
                }
                if (has_vertical_align) {
                    result.append(u8"<voffset=");
                    result.append(::pltxt2htm::details::ptrdiff_t2str(span_vertical_align.value().get_length().value));
                    result.push_back(u8'>');
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_a: {
                auto const& active_node = node.as_html_a();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_a));
                result.append(u8"<external=");
                result.append(active_node.get_url().as_string());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_double_emphasis_underscore: {
                auto const& active_node = node.as_md_double_emphasis_underscore();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_double_emphasis_underscore));
                result.append(u8"<b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_double_emphasis_asterisk: {
                auto const& active_node = node.as_md_double_emphasis_asterisk();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_double_emphasis_asterisk));
                result.append(u8"<b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_b: {
                auto const& active_node = node.as_unity_b();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_b));
                result.append(u8"<b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_strong: {
                auto const& active_node = node.as_html_strong();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_strong));
                result.append(u8"<b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_mark: {
                auto const& active_node = node.as_html_mark();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_mark));
                auto const& mark_background_color = active_node.get_background_color();
                result.append(u8"<mark=");
                if constexpr (::pltxt2htm::details::contract_mode != ::pltxt2htm::details::Contracts::ignore) {
                    ::pltxt2htm::container::U8String purified_color{};
                    ::pltxt2htm::details::append_html_escaped_attribute_value(
                        purified_color, ::pltxt2htm::container::U8StringView{mark_background_color});
                    pltxt2htm_assert(purified_color == mark_background_color,
                                     u8"Color value contains characters that cannot be directly used in Unity "
                                     u8"rich-text tags.");
                }
                result.append(mark_background_color);
                result.append(u8">");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_mark: {
                auto const& active_node = node.as_unity_mark();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_mark));
                auto const& mark_background_color = active_node.get_background_color();
                result.append(u8"<mark=");
                if constexpr (::pltxt2htm::details::contract_mode != ::pltxt2htm::details::Contracts::ignore) {
                    ::pltxt2htm::container::U8String purified_color{};
                    ::pltxt2htm::details::append_html_escaped_attribute_value(
                        purified_color, ::pltxt2htm::container::U8StringView{mark_background_color});
                    pltxt2htm_assert(purified_color == mark_background_color,
                                     u8"Color value contains characters that cannot be directly used in Unity "
                                     u8"rich-text tags.");
                }
                result.append(mark_background_color);
                result.append(u8">");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_p: {
                auto const& active_node = node.as_html_p();
                auto const align = active_node.get_align();
                bool const has_align = align != ::pltxt2htm::TextAlign::left;
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_p,
                                                   BackendContextWithAlignInfo{.has_align = has_align}));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                if (has_align) {
                    result.append(u8"<align=");
                    if (align == ::pltxt2htm::TextAlign::center) {
                        result.append(u8"center");
                    }
                    else if (align == ::pltxt2htm::TextAlign::right) {
                        result.append(u8"right");
                    }
                    else if (align == ::pltxt2htm::TextAlign::justify) {
                        result.append(u8"justified");
                    }
                    else [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected paragraph text alignment");
                    }
                    result.push_back(u8'>');
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_br:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::line_break: {
                result.push_back(u8'\n');
                continue;
            }
            case ::pltxt2htm::NodeKind::html_h1: {
                auto const& active_node = node.as_html_h1();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h1));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<size=38><b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h1: {
                auto const& active_node = node.as_md_atx_h1();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h1));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<size=38><b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h2: {
                auto const& active_node = node.as_html_h2();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h2));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<size=37><b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h2: {
                auto const& active_node = node.as_md_atx_h2();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h2));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<size=37><b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h3: {
                auto const& active_node = node.as_html_h3();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h3));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<size=36><b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h3: {
                auto const& active_node = node.as_md_atx_h3();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h3));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<size=36><b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h4: {
                auto const& active_node = node.as_html_h4();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h4));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<size=35><b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h4: {
                auto const& active_node = node.as_md_atx_h4();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h4));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<size=35><b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h5: {
                auto const& active_node = node.as_html_h5();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h5));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h5: {
                auto const& active_node = node.as_md_atx_h5();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h5));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h6: {
                auto const& active_node = node.as_html_h6();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h6));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h6: {
                auto const& active_node = node.as_md_atx_h6();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h6));
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"<b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_del: {
                auto const& active_node = node.as_md_del();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_del));
                result.append(u8"<s>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_del: {
                auto const& active_node = node.as_html_del();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_del));
                result.append(u8"<s>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_code: {
                auto const& active_node = node.as_html_code();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_code));
                result.append(u8"<font=\"PhysicsLab-SarasaMonoSC SDF\"> ");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_s: {
                auto const& active_node = node.as_html_s();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_s));
                result.append(u8"<s>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_sup: {
                auto const& active_node = node.as_html_sup();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_sup));
                result.append(u8"<sup>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_sub: {
                auto const& active_node = node.as_html_sub();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_sub));
                result.append(u8"<sub>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_u: {
                auto const& active_node = node.as_html_u();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_u));
                result.append(u8"<u>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_single_emphasis_underscore: {
                auto const& active_node = node.as_md_single_emphasis_underscore();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_single_emphasis_underscore));
                result.append(u8"<i>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_single_emphasis_asterisk: {
                auto const& active_node = node.as_md_single_emphasis_asterisk();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_single_emphasis_asterisk));
                result.append(u8"<i>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_i: {
                auto const& active_node = node.as_unity_i();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_i));
                result.append(u8"<i>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_em: {
                auto const& active_node = node.as_html_em();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_em));
                result.append(u8"<i>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_hr:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_hr: {
                if (result.is_empty() == false && result.back() != u8'\n') {
                    result.push_back(u8'\n');
                }
                result.append(u8"---\n");
                continue;
            }
            case ::pltxt2htm::NodeKind::html_note: {
                continue;
            }
            case ::pltxt2htm::NodeKind::list_ul: {
                auto const& active_node = node.as_list_ul();
                auto const& list_ul = active_node;
                pltxt2htm_assert(list_ul.get_subast().is_empty() == false, u8"List container must not be empty");
                auto const parent_tag_type = call_stack.current_frame().get_nested_tag_type();
                if (parent_tag_type == ::pltxt2htm::NodeKind::list_li ||
                    parent_tag_type == ::pltxt2htm::NodeKind::list_li_checkbox) {
                    result.push_back(u8'\n');
                }
                call_stack.push_frame(BackendFrame(list_ul.get_subast(), ::pltxt2htm::NodeKind::list_ul));
                ++list_nesting_depth;
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_ol: {
                auto const& active_node = node.as_list_ol();
                auto const& list_ol = active_node;
                pltxt2htm_assert(list_ol.get_subast().is_empty() == false, u8"List container must not be empty");
                auto const parent_tag_type = call_stack.current_frame().get_nested_tag_type();
                if (parent_tag_type == ::pltxt2htm::NodeKind::list_li ||
                    parent_tag_type == ::pltxt2htm::NodeKind::list_li_checkbox) {
                    result.push_back(u8'\n');
                }
                call_stack.push_frame(BackendFrame(list_ol.get_subast(), ::pltxt2htm::NodeKind::list_ol,
                                                   BackendContextWithOlInfo{.ol_li_count = list_ol.get_start()}));
                ++list_nesting_depth;
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_li: {
                auto const& active_node = node.as_list_li();
                auto&& list_frame = call_stack.current_frame();
                auto const list_tag_type = list_frame.get_nested_tag_type();
                pltxt2htm_assert(
                    list_tag_type == ::pltxt2htm::NodeKind::list_ol || list_tag_type == ::pltxt2htm::NodeKind::list_ul,
                    u8"Invalid tag type");
                auto const indent_level = list_nesting_depth;
                for (::std::size_t i = 1; i < indent_level; ++i) {
                    result.append(u8"  ");
                }
                if (list_tag_type == ::pltxt2htm::NodeKind::list_ol) {
                    ::std::size_t& ol_li_count = list_frame.as_ol_info().ol_li_count;
                    result.append(::pltxt2htm::details::size_t2str(ol_li_count));
                    result.append(u8". ");
                    ++ol_li_count;
                }
                else if (list_tag_type == ::pltxt2htm::NodeKind::list_ul) {
                    if (indent_level % 3 == 1) {
                        result.append(u8"\u2022 ");
                    }
                    else if (indent_level % 3 == 2) {
                        result.append(u8"\u2218 ");
                    }
                    else if (indent_level % 3 == 0) {
                        result.append(u8"\u25ab ");
                    }
                    else [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected indent level remainder");
                    }
                }
                else [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected nested tag type for list item");
                }
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::list_li));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_li_checkbox: {
                auto const& active_node = node.as_list_li_checkbox();
                auto&& list_frame = call_stack.current_frame();
                auto const list_tag_type = list_frame.get_nested_tag_type();
                auto const indent_level = list_nesting_depth;
                for (::std::size_t i = 1; i < indent_level; ++i) {
                    result.append(u8"  ");
                }
                if (list_tag_type == ::pltxt2htm::NodeKind::list_ol) {
                    ::std::size_t& ol_li_count = list_frame.as_ol_info().ol_li_count;
                    result.append(::pltxt2htm::details::size_t2str(ol_li_count));
                    result.append(u8". ");
                    ++ol_li_count;
                    if (active_node.is_checked()) {
                        result.append(u8"\u2611 ");
                    }
                    else {
                        result.append(u8"\u2610 ");
                    }
                }
                else if (list_tag_type == ::pltxt2htm::NodeKind::list_ul) {
                    if (indent_level % 3 == 1) {
                        result.append(u8"\u2022 ");
                    }
                    else if (indent_level % 3 == 2) {
                        result.append(u8"\u2218 ");
                    }
                    else if (indent_level % 3 == 0) {
                        result.append(u8"\u25ab ");
                    }
                    else [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected indent level remainder");
                    }
                    if (active_node.is_checked()) {
                        result.append(u8"\u2611 ");
                    }
                    else {
                        result.append(u8"\u2610 ");
                    }
                }
                else [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected nested tag type for checkbox list item");
                }
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::list_li_checkbox));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_code_span_1_backtick: {
                auto const& active_node = node.as_md_code_span_1_backtick();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_code_span_1_backtick));
                result.append(u8"<font=\"PhysicsLab-SarasaMonoSC SDF\"> ");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_code_span_2_backtick: {
                auto const& active_node = node.as_md_code_span_2_backtick();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_code_span_2_backtick));
                result.append(u8"<font=\"PhysicsLab-SarasaMonoSC SDF\"> ");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_code_span_3_backtick: {
                auto const& active_node = node.as_md_code_span_3_backtick();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_code_span_3_backtick));
                result.append(u8"<font=\"PhysicsLab-SarasaMonoSC SDF\"> ");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_inline: {
                auto const& active_node = node.as_md_latex_inline();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_latex_inline));
                result.push_back(u8'$');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_block: {
                auto const& active_node = node.as_md_latex_block();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_latex_block));
                result.append(u8"$$");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_block_quotes: {
                auto const& active_node = node.as_md_block_quotes();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_block_quotes));
                result.append(u8"<margin left=2em>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_blockquote: {
                auto const& active_node = node.as_html_blockquote();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_blockquote));
                result.append(u8"<margin left=2em>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table: {
                auto const& active_node = node.as_table();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table));
                result.append(u8"<size=20>\uff1c</size>table<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tr: {
                auto const& active_node = node.as_table_tr();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_tr));
                result.append(u8"<size=20>\uff1c</size>tr<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_td: {
                auto const& active_node = node.as_table_td();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_td));
                result.append(u8"<size=20>\uff1c</size>td");
                auto const align = active_node.get_align();
                if (align == ::pltxt2htm::TableAlign::center) {
                    result.append(u8" style=\"text-align:center\"");
                }
                else if (align == ::pltxt2htm::TableAlign::right) {
                    result.append(u8" style=\"text-align:right\"");
                }
                result.append(u8"<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_th: {
                auto const& active_node = node.as_table_th();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_th));
                result.append(u8"<size=20>\uff1c</size>th");
                auto const align = active_node.get_align();
                if (align == ::pltxt2htm::TableAlign::center) {
                    result.append(u8" style=\"text-align:center\"");
                }
                else if (align == ::pltxt2htm::TableAlign::right) {
                    result.append(u8" style=\"text-align:right\"");
                }
                result.append(u8"<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_thead: {
                auto const& active_node = node.as_table_thead();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_thead));
                result.append(u8"<size=20>\uff1c</size>thead<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tbody: {
                auto const& active_node = node.as_table_tbody();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_tbody));
                result.append(u8"<size=20>\uff1c</size>tbody<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tfoot: {
                auto const& active_node = node.as_table_tfoot();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_tfoot));
                result.append(u8"<size=20>\uff1c</size>tfoot<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_caption: {
                auto const& active_node = node.as_table_caption();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_caption));
                result.append(u8"<size=20>\uff1c</size>caption<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_colgroup: {
                auto const& active_node = node.as_table_colgroup();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_colgroup));
                result.append(u8"<size=20>\uff1c</size>colgroup<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_col: {
                result.append(u8"<size=20>\uff1c</size>col<size=20>\uff1e</size>");
                continue;
            }
            case ::pltxt2htm::NodeKind::html_img: {
                auto const& active_node = node.as_html_img();
                result.append(u8"<size=20>\uff1c</size>img src=\"");
                result.append(active_node.get_src());
                result.append(u8"\" alt=\"");
                result.append(active_node.get_alt().as_string());
                result.append(u8"\"<size=20>\uff1e</size>");
                continue;
            }
            case ::pltxt2htm::NodeKind::md_triple_emphasis_underscore: {
                auto const& active_node = node.as_md_triple_emphasis_underscore();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_triple_emphasis_underscore));
                result.append(u8"<b><i>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_triple_emphasis_asterisk: {
                auto const& active_node = node.as_md_triple_emphasis_asterisk();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_triple_emphasis_asterisk));
                result.append(u8"<b><i>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::url: {
                auto const& active_node = node.as_url();
                auto const& url_str = active_node.as_string();
                result.append(u8"<external=");
                result.append(url_str);
                result.push_back(u8'>');
                result.append(url_str);
                result.append(u8"</external>");
                continue;
            }
            case ::pltxt2htm::NodeKind::md_link: {
                auto const& active_node = node.as_md_link();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_link));
                result.append(u8"<external=");
                result.append(active_node.get_url().as_string());
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_image: {
                auto const& active_node = node.as_md_image();
                result.append(u8"![");
                result.append(active_node.get_alt().as_string());
                result.append(u8"](");
                result.append(active_node.get_url().as_string());
                result.push_back(u8')');
                continue;
            }
            case ::pltxt2htm::NodeKind::md_escape: {
                auto const& active_node = node.as_md_escape();
                switch (active_node.get_character()) {
                case u8'<': {
                    result.append(u8"<size=20>\uFF1C</size>");
                    break;
                }
                case u8'>': {
                    result.append(u8"<size=20>\uFF1E</size>");
                    break;
                }
                default: {
                    result.push_back(active_node.get_character());
                    break;
                }
                }
                continue;
            }
            case ::pltxt2htm::NodeKind::code_fence: {
                auto const& active_node = node.as_code_fence();
                result.append(u8"<font=\"PhysicsLab-SarasaMonoSC SDF\">\n");
                switch (active_node.get_kind()) /* -Werror=switch */ {
                case ::pltxt2htm::CodeFenceKind::highlighted: {
                    ::pltxt2htm::details::append_plunity_code_ast(active_node.get_highlighted_ast(), result);
                    break;
                }
                case ::pltxt2htm::CodeFenceKind::rendered: {
                    ::pltxt2htm::details::append_plunity_code_ast(active_node.get_rendered_ast(), result);
                    break;
                }
                }
                result.append(u8"\n</font>");
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_project: {
                result.append(project);
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_visitor: {
                result.append(visitor);
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_author: {
                result.append(author);
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_coauthors: {
                result.append(coauthors);
                continue;
            }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
            default:
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected macro node kind in Unity backend");
                }
#endif
            }
        }

        {
            bool const has_parent{call_stack.has_parent()};
            auto const top_frame = call_stack.pop_frame();
            if (!has_parent) {
                return result;
            }
            switch (top_frame.get_nested_tag_type()) {
            case ::pltxt2htm::NodeKind::group: {
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_a:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::unity_color: {
                result.append(u8"</color>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_span: {
                auto const& span_info = top_frame.as_html_span_info();
                if (span_info.has_vertical_align) {
                    result.append(u8"</voffset>");
                }
                if (span_info.has_font_size) {
                    result.append(u8"</size>");
                }
                if (span_info.has_color) {
                    result.append(u8"</color>");
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_experiment: {
                result.append(u8"</experiment>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussion: {
                result.append(u8"</discussion>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_experiments: {
                result.append(u8"</experiments>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussions: {
                result.append(u8"</discussions>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_external: {
                result.append(u8"</external>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_link: {
                result.append(u8"</link>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_user: {
                result.append(u8"</user>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_trigger: {
                result.append(u8"</trigger>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_internal: {
                result.append(u8"</internal>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_size: {
                result.append(u8"</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_voffset: {
                result.append(u8"</voffset>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_align: {
                result.append(u8"</align>\n");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_margin: {
                result.append(u8"</margin>\n");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_div: {
                result.append(u8"</margin>\n");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_double_emphasis_underscore:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_double_emphasis_asterisk:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::unity_b:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_strong: {
                result.append(u8"</b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_mark: {
                result.append(u8"</mark>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_mark: {
                result.append(u8"</mark>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_single_emphasis_underscore:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_single_emphasis_asterisk:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::unity_i:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_em: {
                result.append(u8"</i>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_triple_emphasis_underscore:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_triple_emphasis_asterisk: {
                result.append(u8"</i></b>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_p: {
                if (top_frame.as_align_info().has_align) {
                    result.append(u8"</align>");
                }
                auto const& parent_frame = call_stack.current_frame();
                if (parent_frame.next != parent_frame.end) {
                    auto const next_kind = parent_frame.next->get_node_kind();
                    if (next_kind != ::pltxt2htm::NodeKind::line_break && next_kind != ::pltxt2htm::NodeKind::html_br &&
                        result.is_empty() == false && result.back() != u8'\n') {
                        result.push_back(u8'\n');
                    }
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h1:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h1:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h2:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h2:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h3:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h3:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h4:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h4: {
                result.append(u8"</b></size>\n");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h5:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h5:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h6:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h6: {
                result.append(u8"</b>\n");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_del:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_del:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_s: {
                result.append(u8"</s>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_code: {
                result.append(u8" </font>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_sup: {
                result.append(u8"</sup>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_sub: {
                result.append(u8"</sub>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_u: {
                result.append(u8"</u>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_ul:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::list_ol: {
                --list_nesting_depth;
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_li_checkbox:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::list_li: {
                result.push_back(u8'\n');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_code_span_1_backtick:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_code_span_2_backtick:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_code_span_3_backtick: {
                result.append(u8" </font>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_inline: {
                result.push_back(u8'$');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_block: {
                result.append(u8"$$");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_block_quotes: {
                result.append(u8"</margin>\n");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table: {
                result.append(u8"<size=20>\uff1c</size>/table<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tr: {
                result.append(u8"<size=20>\uff1c</size>/tr<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_td: {
                result.append(u8"<size=20>\uff1c</size>/td<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_th: {
                result.append(u8"<size=20>\uff1c</size>/th<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_thead: {
                result.append(u8"<size=20>\uff1c</size>/thead<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tbody: {
                result.append(u8"<size=20>\uff1c</size>/tbody<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tfoot: {
                result.append(u8"<size=20>\uff1c</size>/tfoot<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_caption: {
                result.append(u8"<size=20>\uff1c</size>/caption<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_colgroup: {
                result.append(u8"<size=20>\uff1c</size>/colgroup<size=20>\uff1e</size>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_blockquote: {
                result.append(u8"</margin>\n");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::code_fence: {
                result.append(u8"\n</font>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_link:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::url:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_a: {
                result.append(u8"</external>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            default:
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected nested tag type in Unity text backend");
                }
            }
        }
    }
}

} // namespace pltxt2htm::details

#include "../macros/pop_contracts.hh"
