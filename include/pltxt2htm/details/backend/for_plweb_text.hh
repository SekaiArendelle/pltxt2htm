/**
 * @file for_plweb_text.hh
 * @brief Advanced HTML backend for pltxt2htm
 * @details Generates full-featured HTML output with comprehensive support for
 *          Physics-Lab tags, Markdown syntax, and HTML elements.
 */

#pragma once

#include "../call_stack.hh"
#include "../../container/string.hh"
#include "../../container/string_view.hh"
#include "../../ast/value_unit.hh"
#include "../../ast/vertical_align_value.hh"
#include "frame_context.hh"
#include "code/for_plweb.hh"
#include "html_escape.hh"
#include "../contracts.hh"
#include "../utils.hh"
#include "../macros/push_contracts.hh"

namespace pltxt2htm::details {

/**
 * @brief Convert a simple (leaf-only) AST to HTML text with proper escaping.
 * @param ast The AST to convert (should only contain leaf/character-like nodes).
 * @param[out] out Output buffer receiving the escaped HTML text.
 */
constexpr void convert_simple_pltxt_ast_to_plweb_text(::pltxt2htm::Ast const& ast,
                                                      ::pltxt2htm::container::U8String& out) noexcept {
    out.reserve(out.size() + ast.size() * 6);
    ::std::size_t const ast_size{ast.size()};
    for (::std::size_t index{}; index < ast_size; ++index) {
        auto const& node = ast[index];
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
            out.append(u8"&nbsp;");
            continue;
        }
        case ::pltxt2htm::NodeKind::ampersand: {
            out.append(u8"&amp;");
            continue;
        }
        case ::pltxt2htm::NodeKind::single_quote: {
            out.append(u8"&apos;");
            continue;
        }
        case ::pltxt2htm::NodeKind::double_quote: {
            out.append(u8"&quot;");
            continue;
        }
        case ::pltxt2htm::NodeKind::less_than: {
            out.append(u8"&lt;");
            continue;
        }
        case ::pltxt2htm::NodeKind::greater_than: {
            out.append(u8"&gt;");
            continue;
        }
        case ::pltxt2htm::NodeKind::tab: {
            out.append(u8"&nbsp;&nbsp;&nbsp;&nbsp;");
            continue;
        }
        case ::pltxt2htm::NodeKind::md_escape: {
            auto&& active_node = node.as_md_escape();
            ::pltxt2htm::details::append_html_escaped_character(out, active_node.get_character());
            continue;
        }
        default:
            [[unlikely]] {
                pltxt2htm_unreachable(u8"Unexpected node kind in HTML escaping");
            }
        }
    }
}

enum class PlWebTextBackendMode : unsigned {
    fixedadv_html = 0,
    roundtrip,
};

/**
 * @brief Convert AST nodes to advanced HTML with full feature support
 * @details This backend generates comprehensive HTML output supporting:
 *          - Physics-Lab-specific tags (experiment, discussion, user, and links)
 *          - Unity rich-text tags (color, size, alignment, and other formatting)
 *          - Markdown syntax (headers, lists, emphasis, links, etc.)
 *          - HTML elements (paragraphs, line breaks, etc.)
 *          - Proper HTML escaping and encoding
 * Contract mode follows PLTXT2HTM_CONTRACTS.
 * @param[in] ast_init The AST to convert to HTML
 * @param[in] host Host URL for generating internal links (used for experiment/discussion links)
 * @param[in] project Project identifier for Physics-Lab context
 * @param[in] visitor Visitor identifier for Physics-Lab context
 * @param[in] author Author identifier for Physics-Lab context
 * @param[in] coauthors Co-authors identifier for Physics-Lab context
 * @return A string containing the generated HTML
 * @note To avoid stack overflow, this function manages call_stack manually using goto-based state machine
 */
template<PlWebTextBackendMode mode>
[[nodiscard]]
constexpr auto plweb_text_backend(::pltxt2htm::Ast const& ast_init, ::pltxt2htm::container::U8StringView host,
                                  ::pltxt2htm::container::U8StringView project,
                                  ::pltxt2htm::container::U8StringView visitor,
                                  ::pltxt2htm::container::U8StringView author,
                                  ::pltxt2htm::container::U8StringView coauthors) noexcept
    -> ::pltxt2htm::container::U8String {
    ::pltxt2htm::container::U8String result{};
    ::pltxt2htm::details::CallStack<BackendFrame> call_stack{};
    call_stack.push_frame(BackendFrame(ast_init, ::pltxt2htm::NodeKind::group));

entry:
    while (true) {
        auto&& current_frame = call_stack.current_frame();
        auto const nested_tag_type = current_frame.get_nested_tag_type();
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
                result.append(u8"&nbsp;");
                continue;
            }
            case ::pltxt2htm::NodeKind::ampersand: {
                result.append(u8"&amp;");
                continue;
            }
            case ::pltxt2htm::NodeKind::single_quote: {
                result.append(u8"&apos;");
                continue;
            }
            case ::pltxt2htm::NodeKind::double_quote: {
                result.append(u8"&quot;");
                continue;
            }
            case ::pltxt2htm::NodeKind::less_than: {
                result.append(u8"&lt;");
                continue;
            }
            case ::pltxt2htm::NodeKind::greater_than: {
                result.append(u8"&gt;");
                continue;
            }
            case ::pltxt2htm::NodeKind::tab: {
                result.append(u8"&nbsp;&nbsp;&nbsp;&nbsp;");
                continue;
            }
            case ::pltxt2htm::NodeKind::unity_color: {
                auto const& active_node = node.as_unity_color();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_color));
                result.append(u8"<span style=\"color:");
                auto const& color_value = active_node.get_color();
                // Under normal circumstances, `color_value` should never contain characters that could enable XSS in
                // HTML attributes. To avoid masking upstream bugs (and to keep ignore-mode performance), we only
                // assert this when checks are enabled. Do not try to hide such errors by routing output through
                // `append_html_escaped_attribute_value`.
                if constexpr (::pltxt2htm::details::contract_mode != ::pltxt2htm::details::Contracts::ignore) {
                    ::pltxt2htm::container::U8String purified_color_value{};
                    ::pltxt2htm::details::append_html_escaped_attribute_value(
                        purified_color_value, ::pltxt2htm::container::U8StringView{color_value});
                    bool const is_valid_color_value{purified_color_value == color_value};
                    pltxt2htm_assert(
                        is_valid_color_value,
                        u8"Color value contains characters that cannot be directly used in HTML attributes. Please "
                        u8"check the color value or use a different backend that supports escaping.");
                }
                result.append(color_value);
                result.append(u8";\">");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_a: {
                auto const& active_node = node.as_pl_a();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_a));
                constexpr auto open_tag =
                    ::pltxt2htm::details::concat(U8LiteralString{u8"<span style=\"color:"},
                                                 ::pltxt2htm::PlA::get_color_literal(), U8LiteralString{u8";\">"});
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
                result.append(u8"<a href=\"");
                ::pltxt2htm::details::append_html_escaped_attribute_value(result, host);
                result.append(u8"/p/Experiment/");
                // A PlObjectId holds exactly 24 hexadecimal digits, so it never needs attribute escaping.
                result.append(active_node.get_id().as_string());
                result.append(u8"\" internal>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussion: {
                auto const& active_node = node.as_pl_discussion();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_discussion));
                result.append(u8"<a href=\"");
                ::pltxt2htm::details::append_html_escaped_attribute_value(result, host);
                result.append(u8"/p/Discussion/");
                // A PlObjectId holds exactly 24 hexadecimal digits, so it never needs attribute escaping.
                result.append(active_node.get_id().as_string());
                result.append(u8"\" internal>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_experiments: {
                auto const& active_node = node.as_pl_experiments();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_experiments));
                result.append(u8"&lt;experiments=");
                auto const& experiments_value = active_node.get_value();
                ::pltxt2htm::details::append_html_escaped_text_value(
                    result, ::pltxt2htm::container::U8StringView{experiments_value});
                result.append(u8"&gt;");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussions: {
                auto const& active_node = node.as_pl_discussions();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_discussions));
                result.append(u8"&lt;discussions=");
                auto const& discussions_value = active_node.get_value();
                ::pltxt2htm::details::append_html_escaped_text_value(
                    result, ::pltxt2htm::container::U8StringView{discussions_value});
                result.append(u8"&gt;");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_trigger: {
                auto const& active_node = node.as_pl_trigger();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_trigger));
                result.append(u8"&lt;trigger=");
                auto const& trigger_value = active_node.get_value();
                ::pltxt2htm::details::append_html_escaped_text_value(
                    result, ::pltxt2htm::container::U8StringView{trigger_value});
                result.append(u8"&gt;");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_internal: {
                auto const& active_node = node.as_pl_internal();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_internal));
                result.append(u8"&lt;internal=");
                auto const& internal_value = active_node.get_value();
                ::pltxt2htm::details::append_html_escaped_text_value(
                    result, ::pltxt2htm::container::U8StringView{internal_value});
                result.append(u8"&gt;");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_user: {
                auto const& active_node = node.as_pl_user();
                if constexpr (mode == PlWebTextBackendMode::roundtrip) {
                    call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                    continue entry;
#else
                    goto entry;
#endif
                }
                else {
                    call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_user));
                    result.append(u8"<span class='RUser' data-user='");
                    // A PlObjectId holds exactly 24 hexadecimal digits, so it never needs attribute escaping.
                    result.append(active_node.get_id().as_string());
                    result.append(u8"'>");
#if __cpp_break_label >= 202611L
                    continue entry;
#else
                    goto entry;
#endif
                }
            }
            case ::pltxt2htm::NodeKind::unity_size: {
                auto const& active_node = node.as_unity_size();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_size));
                result.append(u8"<span style=\"font-size:");
                auto const& unity_size = active_node.get_font_size();
                switch (unity_size.get_unit()) /* -Werror=switch */ {
                case ::pltxt2htm::Unit::percent: {
                    result.append(::pltxt2htm::details::double2str(unity_size.get_value()));
                    result.append(u8"%;\">");
                    break;
                }
                case ::pltxt2htm::Unit::em: {
                    result.append(::pltxt2htm::details::double2str(unity_size.get_value()));
                    result.append(u8"em;\">");
                    break;
                }
                case ::pltxt2htm::Unit::px: {
                    // Round ceil(unity_size / 2) up to preserve the historical integer mapping
                    // (e.g. size=11 -> 6px) while accepting fractional sizes such as 12.5 -> 7px.
                    result.append(::pltxt2htm::details::size_t2str(
                        ::pltxt2htm::details::double_to_size_t_ceil(unity_size.get_value() / 2)));
                    result.append(u8"px;\">");
                    break;
                }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                default:
                    [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected unit for size");
                    }
#endif
                }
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
                result.append(u8"<span style=\"vertical-align:");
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
                result.append(u8";\">");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_align: {
                auto const& active_node = node.as_unity_align();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_align));
                auto const align = active_node.get_align();
                switch (align) /* -Werror=switch */ {
                case ::pltxt2htm::TextAlign::left: {
                    result.append(u8"<p style=\"text-align:left\">");
                    break;
                }
                case ::pltxt2htm::TextAlign::center: {
                    result.append(u8"<p style=\"text-align:center\">");
                    break;
                }
                case ::pltxt2htm::TextAlign::right: {
                    result.append(u8"<p style=\"text-align:right\">");
                    break;
                }
                case ::pltxt2htm::TextAlign::justify: {
                    result.append(u8"<p style=\"text-align:justify\">");
                    break;
                }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                default:
                    [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected text alignment");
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
                result.append(u8"<div style=\"");
                if (margin_left.has_value()) {
                    result.append(u8"margin-left:");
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
                        result.append(u8"px");
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for margin");
                        }
#endif
                    }
                    result.push_back(u8';');
                }
                if (margin_right.has_value()) {
                    result.append(u8"margin-right:");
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
                        result.append(u8"px");
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for margin");
                        }
#endif
                    }
                    result.push_back(u8';');
                }
                result.append(u8"\">");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_div: {
                auto const& active_node = node.as_html_div();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_div));
                auto const margin_left = active_node.get_left();
                auto const margin_right = active_node.get_right();
                result.append(u8"<div style=\"");
                if (margin_left.has_value()) {
                    result.append(u8"margin-left:");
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
                        result.append(u8"px");
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for div");
                        }
#endif
                    }
                    result.push_back(u8';');
                }
                if (margin_right.has_value()) {
                    result.append(u8"margin-right:");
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
                        result.append(u8"px");
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for div");
                        }
#endif
                    }
                    result.push_back(u8';');
                }
                result.append(u8"\">");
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
                bool const has_vertical_align = span_vertical_align.has_value();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(),
                                 BackendContextWithHtmlSpanInfo{.has_color = has_color,
                                                                .has_font_size = has_font_size,
                                                                .has_vertical_align = has_vertical_align}));
                result.append(u8"<span style=\"");
                if (has_color) {
                    result.append(u8"color:");
                    if constexpr (::pltxt2htm::details::contract_mode != ::pltxt2htm::details::Contracts::ignore) {
                        ::pltxt2htm::container::U8String purified_color{};
                        ::pltxt2htm::details::append_html_escaped_attribute_value(
                            purified_color, ::pltxt2htm::container::U8StringView{span_color});
                        pltxt2htm_assert(
                            purified_color == span_color,
                            u8"Color value contains characters that cannot be directly used in HTML attributes.");
                    }
                    result.append(span_color);
                    result.push_back(u8';');
                }
                if (has_font_size) {
                    auto const& font_size = span_font_size.value();
                    result.append(u8"font-size:");
                    result.append(::pltxt2htm::details::double2str(font_size.get_value()));
                    switch (font_size.get_unit()) /* -Werror=switch */ {
                    case ::pltxt2htm::Unit::percent: {
                        result.push_back(u8'%');
                        break;
                    }
                    case ::pltxt2htm::Unit::em: {
                        result.append(u8"em");
                        break;
                    }
                    case ::pltxt2htm::Unit::px: {
                        result.append(u8"px");
                        break;
                    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                    default:
                        [[unlikely]] {
                            pltxt2htm_unreachable(u8"Unexpected unit for font size");
                        }
#endif
                    }
                    result.push_back(u8';');
                }
                if (has_vertical_align) {
                    auto const& vertical_align = span_vertical_align.value();
                    result.append(u8"vertical-align:");
                    if (vertical_align.get_kind() == ::pltxt2htm::VerticalAlignKind::keyword) {
                        result.append(
                            ::pltxt2htm::details::vertical_align_keyword_string(vertical_align.get_keyword()));
                    }
                    else {
                        result.append(::pltxt2htm::details::ptrdiff_t2str(vertical_align.get_length().value));
                        switch (vertical_align.get_length().unit) /* -Werror=switch */ {
                        case ::pltxt2htm::Unit::percent: {
                            result.push_back(u8'%');
                            break;
                        }
                        case ::pltxt2htm::Unit::em: {
                            result.append(u8"em");
                            break;
                        }
                        case ::pltxt2htm::Unit::px: {
                            result.append(u8"px");
                            break;
                        }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                        default:
                            [[unlikely]] {
                                pltxt2htm_unreachable(u8"Unexpected unit for vertical-align");
                            }
#endif
                        }
                    }
                    result.push_back(u8';');
                }
                result.append(u8"\">");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_a: {
                auto const& active_node = node.as_html_a();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_a));
                result.append(u8"<a href=\"");
                auto const& html_a_url = active_node.get_url().as_string();
                ::pltxt2htm::details::append_html_escaped_attribute_value(
                    result, ::pltxt2htm::container::U8StringView{html_a_url});
                if (active_node.get_internal()) {
                    result.append(u8"\" internal>");
                }
                else {
                    result.append(u8"\">");
                }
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
                result.append(u8"<strong>");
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
                result.append(u8"<strong>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_b: {
                auto const& active_node = node.as_unity_b();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_b));
                result.append(u8"<strong>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_strong: {
                auto const& active_node = node.as_html_strong();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_strong));
                result.append(u8"<strong>");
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
                result.append(u8"<mark style=\"background-color:");
                if constexpr (::pltxt2htm::details::contract_mode != ::pltxt2htm::details::Contracts::ignore) {
                    ::pltxt2htm::container::U8String purified_color{};
                    ::pltxt2htm::details::append_html_escaped_attribute_value(
                        purified_color, ::pltxt2htm::container::U8StringView{mark_background_color});
                    pltxt2htm_assert(purified_color == mark_background_color,
                                     u8"Color value contains characters that cannot be directly used in HTML "
                                     u8"attributes.");
                }
                result.append(mark_background_color);
                result.append(u8";\">");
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
                result.append(u8"<mark style=\"background-color:");
                if constexpr (::pltxt2htm::details::contract_mode != ::pltxt2htm::details::Contracts::ignore) {
                    ::pltxt2htm::container::U8String purified_color{};
                    ::pltxt2htm::details::append_html_escaped_attribute_value(
                        purified_color, ::pltxt2htm::container::U8StringView{mark_background_color});
                    pltxt2htm_assert(purified_color == mark_background_color,
                                     u8"Color value contains characters that cannot be directly used in HTML "
                                     u8"attributes.");
                }
                result.append(mark_background_color);
                result.append(u8";\">");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_p: {
                auto const& active_node = node.as_html_p();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_p));
                auto const align = active_node.get_align();
                switch (align) /* -Werror=switch */ {
                case ::pltxt2htm::TextAlign::left: {
                    result.append(u8"<p style=\"text-align:left\">");
                    break;
                }
                case ::pltxt2htm::TextAlign::center: {
                    result.append(u8"<p style=\"text-align:center\">");
                    break;
                }
                case ::pltxt2htm::TextAlign::right: {
                    result.append(u8"<p style=\"text-align:right\">");
                    break;
                }
                case ::pltxt2htm::TextAlign::justify: {
                    result.append(u8"<p style=\"text-align:justify\">");
                    break;
                }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                default:
                    [[unlikely]] {
                        pltxt2htm_unreachable(u8"Unexpected text alignment");
                    }
#endif
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::line_break: {
                if (nested_tag_type == ::pltxt2htm::NodeKind::code_fence) {
                    result.push_back(u8'\n');
                }
                else {
                    result.append(u8"<br>");
                }
                continue;
            }
            case ::pltxt2htm::NodeKind::html_br: {
                result.append(u8"<br>");
                continue;
            }
            case ::pltxt2htm::NodeKind::html_h1: {
                auto const& active_node = node.as_html_h1();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h1));
                result.append(u8"<h1>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h1: {
                auto const& active_node = node.as_md_atx_h1();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h1));
                result.append(u8"<h1>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h2: {
                auto const& active_node = node.as_html_h2();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h2));
                result.append(u8"<h2>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h2: {
                auto const& active_node = node.as_md_atx_h2();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h2));
                result.append(u8"<h2>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h3: {
                auto const& active_node = node.as_html_h3();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h3));
                result.append(u8"<h3>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h3: {
                auto const& active_node = node.as_md_atx_h3();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h3));
                result.append(u8"<h3>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h4: {
                auto const& active_node = node.as_html_h4();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h4));
                result.append(u8"<h4>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h4: {
                auto const& active_node = node.as_md_atx_h4();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h4));
                result.append(u8"<h4>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h5: {
                auto const& active_node = node.as_html_h5();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h5));
                result.append(u8"<h5>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h5: {
                auto const& active_node = node.as_md_atx_h5();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h5));
                result.append(u8"<h5>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_h6: {
                auto const& active_node = node.as_html_h6();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_h6));
                result.append(u8"<h6>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h6: {
                auto const& active_node = node.as_md_atx_h6();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_atx_h6));
                result.append(u8"<h6>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_del: {
                auto const& active_node = node.as_md_del();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_del));
                result.append(u8"<del>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_del: {
                auto const& active_node = node.as_html_del();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_del));
                result.append(u8"<del>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_code: {
                auto const& active_node = node.as_html_code();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_code));
                result.append(u8"<code>");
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
            case ::pltxt2htm::NodeKind::md_single_emphasis_underscore: {
                auto const& active_node = node.as_md_single_emphasis_underscore();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_single_emphasis_underscore));
                result.append(u8"<em>");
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
                result.append(u8"<em>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_i: {
                auto const& active_node = node.as_unity_i();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_i));
                result.append(u8"<em>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_em: {
                auto const& active_node = node.as_html_em();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_em));
                result.append(u8"<em>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_hr:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_hr: {
                result.append(u8"<hr>");
                continue;
            }
            case ::pltxt2htm::NodeKind::html_note: {
                continue;
            }
            case ::pltxt2htm::NodeKind::list_ul: {
                auto const& active_node = node.as_list_ul();
                auto const& list_ul = active_node;
                pltxt2htm_assert(list_ul.get_subast().is_empty() == false, u8"List container must not be empty");
                call_stack.push_frame(BackendFrame(list_ul.get_subast(), ::pltxt2htm::NodeKind::list_ul));
                result.append(u8"<ul>");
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
                call_stack.push_frame(BackendFrame(list_ol.get_subast(), ::pltxt2htm::NodeKind::list_ol));
                result.append(u8"<ol");
                if (list_ol.get_start() != 1) {
                    result.append(u8" start=\"");
                    result.append(::pltxt2htm::details::size_t2str(list_ol.get_start()));
                    result.push_back(u8'\"');
                }
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_li_checkbox: {
                auto const& active_node = node.as_list_li_checkbox();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::list_li_checkbox));
                result.append(u8"<li>");
                if (active_node.is_checked()) {
                    result.append(u8"<input type=\"checkbox\" disabled checked>");
                }
                else {
                    result.append(u8"<input type=\"checkbox\" disabled>");
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_li: {
                auto const& active_node = node.as_list_li();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::list_li));
                result.append(u8"<li>");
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
                result.append(u8"<code>");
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
                result.append(u8"<code>");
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
                result.append(u8"<code>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_inline: {
                auto const& active_node = node.as_md_latex_inline();
                if constexpr (mode == PlWebTextBackendMode::roundtrip) {
                    continue;
                }
                else {
                    call_stack.push_frame(
                        BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_latex_inline));
                    result.push_back(u8'$');
#if __cpp_break_label >= 202611L
                    continue entry;
#else
                    goto entry;
#endif
                }
            }
            case ::pltxt2htm::NodeKind::md_latex_block: {
                auto const& active_node = node.as_md_latex_block();
                if constexpr (mode == PlWebTextBackendMode::roundtrip) {
                    continue;
                }
                else {
                    call_stack.push_frame(
                        BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_latex_block));
                    result.append(u8"$$");
#if __cpp_break_label >= 202611L
                    continue entry;
#else
                    goto entry;
#endif
                }
            }
            case ::pltxt2htm::NodeKind::md_block_quotes: {
                auto const& active_node = node.as_md_block_quotes();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_block_quotes));
                result.append(u8"<blockquote>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_blockquote: {
                auto const& active_node = node.as_html_blockquote();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::html_blockquote));
                result.append(u8"<blockquote>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table: {
                auto const& active_node = node.as_table();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table));
                result.append(u8"<table>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tr: {
                auto const& active_node = node.as_table_tr();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_tr));
                result.append(u8"<tr>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_td: {
                auto const& active_node = node.as_table_td();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_td));
                result.append(u8"<td");
                auto const align = active_node.get_align();
                if (align == ::pltxt2htm::TableAlign::center) {
                    result.append(u8" style=\"text-align:center\"");
                }
                else if (align == ::pltxt2htm::TableAlign::right) {
                    result.append(u8" style=\"text-align:right\"");
                }
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_th: {
                auto const& active_node = node.as_table_th();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_th));
                result.append(u8"<th");
                auto const align = active_node.get_align();
                if (align == ::pltxt2htm::TableAlign::center) {
                    result.append(u8" style=\"text-align:center\"");
                }
                else if (align == ::pltxt2htm::TableAlign::right) {
                    result.append(u8" style=\"text-align:right\"");
                }
                result.push_back(u8'>');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_thead: {
                auto const& active_node = node.as_table_thead();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_thead));
                result.append(u8"<thead>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tbody: {
                auto const& active_node = node.as_table_tbody();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_tbody));
                result.append(u8"<tbody>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tfoot: {
                auto const& active_node = node.as_table_tfoot();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_tfoot));
                result.append(u8"<tfoot>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_caption: {
                auto const& active_node = node.as_table_caption();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_caption));
                result.append(u8"<caption>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_colgroup: {
                auto const& active_node = node.as_table_colgroup();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::table_colgroup));
                result.append(u8"<colgroup>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_col: {
                result.append(u8"<col>");
                continue;
            }
            case ::pltxt2htm::NodeKind::html_img: {
                auto const& active_node = node.as_html_img();
                result.append(u8"<img src=\"");
                auto const& src = active_node.get_src();
                ::pltxt2htm::details::append_html_escaped_attribute_value(result,
                                                                          ::pltxt2htm::container::U8StringView{src});
                result.append(u8"\" alt=\"");
                auto const& alt = active_node.get_alt();
                ::pltxt2htm::details::append_plain_text_as_html_attribute(result, alt);
                result.append(u8"\">");
                continue;
            }
            case ::pltxt2htm::NodeKind::md_triple_emphasis_underscore: {
                auto const& active_node = node.as_md_triple_emphasis_underscore();
                call_stack.push_frame(
                    BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_triple_emphasis_underscore));
                result.append(u8"<em><strong>");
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
                result.append(u8"<em><strong>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::url: {
                auto const& active_node = node.as_url();
                auto const& url_str = active_node.as_string();
                ::pltxt2htm::container::U8String escaped;
                ::pltxt2htm::details::append_html_escaped_attribute_value(
                    escaped, ::pltxt2htm::container::U8StringView{url_str});
                result.append(u8"<a href=\"");
                result.append(escaped);
                result.append(u8"\">");
                result.append(escaped);
                result.append(u8"</a>");
                continue;
            }
            case ::pltxt2htm::NodeKind::md_link: {
                auto const& active_node = node.as_md_link();
                result.append(u8"<a href=\"");
                auto const& md_link_url = active_node.get_url().as_string();
                ::pltxt2htm::details::append_html_escaped_attribute_value(
                    result, ::pltxt2htm::container::U8StringView{md_link_url});
                result.append(u8"\">");
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::md_link));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_external: {
                auto const& active_node = node.as_pl_external();
                result.append(u8"<a href=\"");
                auto const& ext_url = active_node.get_url().as_string();
                ::pltxt2htm::details::append_html_escaped_attribute_value(
                    result, ::pltxt2htm::container::U8StringView{ext_url});
                result.append(u8"\">");
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::pl_external));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_link: {
                auto const& active_node = node.as_unity_link();
                result.append(u8"<a href=\"");
                auto const& link_url = active_node.get_url().as_string();
                ::pltxt2htm::details::append_html_escaped_attribute_value(
                    result, ::pltxt2htm::container::U8StringView{link_url});
                result.append(u8"\">");
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_link));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_image: {
                auto const& active_node = node.as_md_image();
                result.append(u8"<img src=\"");
                auto const& img_url = active_node.get_url().as_string();
                ::pltxt2htm::details::append_html_escaped_attribute_value(
                    result, ::pltxt2htm::container::U8StringView{img_url});
                result.append(u8"\" alt=\"");
                ::pltxt2htm::details::append_plain_text_as_html_attribute(result, active_node.get_alt());
                result.append(u8"\">");
                continue;
            }
            case ::pltxt2htm::NodeKind::md_escape: {
                auto const& active_node = node.as_md_escape();
                ::pltxt2htm::details::append_html_escaped_character(result, active_node.get_character());
                continue;
            }
            case ::pltxt2htm::NodeKind::code_fence: {
                auto const& active_node = node.as_code_fence();
                result.append(u8"<pre><code>");
                switch (active_node.get_kind()) /* -Werror=switch */ {
                case ::pltxt2htm::CodeFenceKind::highlighted: {
                    ::pltxt2htm::details::append_plweb_code_ast(active_node.get_highlighted_ast(), result);
                    break;
                }
                case ::pltxt2htm::CodeFenceKind::rendered: {
                    ::pltxt2htm::details::append_plweb_code_ast(active_node.get_rendered_ast(), result);
                    break;
                }
                }
                result.append(u8"</code></pre>");
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_project: {
                ::pltxt2htm::details::append_html_escaped_attribute_value(result, project);
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_visitor: {
                ::pltxt2htm::details::append_html_escaped_attribute_value(result, visitor);
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_author: {
                ::pltxt2htm::details::append_html_escaped_attribute_value(result, author);
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_coauthors: {
                ::pltxt2htm::details::append_html_escaped_attribute_value(result, coauthors);
                continue;
            }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
            default:
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected macro node kind in text backend");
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
            case ::pltxt2htm::NodeKind::html_span:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::pl_a:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::unity_color: {
                result.append(u8"</span>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_experiment: {
                result.append(u8"</a>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussion: {
                result.append(u8"</a>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_experiments: {
                result.append(u8"&lt;/experiments&gt;");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussions: {
                result.append(u8"&lt;/discussions&gt;");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_user: {
                result.append(u8"</span>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_trigger: {
                result.append(u8"&lt;/trigger&gt;");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_internal: {
                result.append(u8"&lt;/internal&gt;");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_size: {
                result.append(u8"</span>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_voffset: {
                result.append(u8"</span>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_align: {
                result.append(u8"</p>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_margin: {
                result.append(u8"</div>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_div: {
                result.append(u8"</div>");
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
                result.append(u8"</strong>");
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
                result.append(u8"</em>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_triple_emphasis_underscore:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_triple_emphasis_asterisk: {
                result.append(u8"</strong></em>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_p: {
                result.append(u8"</p>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h1:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h1: {
                result.append(u8"</h1>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h2:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h2: {
                result.append(u8"</h2>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h3:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h3: {
                result.append(u8"</h3>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h4:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h4: {
                result.append(u8"</h4>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h5:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h5: {
                result.append(u8"</h5>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_atx_h6:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h6: {
                result.append(u8"</h6>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_del:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_del: {
                result.append(u8"</del>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_code: {
                result.append(u8"</code>");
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
            case ::pltxt2htm::NodeKind::html_s: {
                result.append(u8"</s>");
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
            case ::pltxt2htm::NodeKind::list_ul: {
                result.append(u8"</ul>");
                auto const parent_tag_type = call_stack.current_frame().get_nested_tag_type();
                if (parent_tag_type == ::pltxt2htm::NodeKind::list_ul ||
                    parent_tag_type == ::pltxt2htm::NodeKind::list_ol) {
                    // A sibling-nested list defers the parent item's </li>. Consecutive
                    // sibling lists ([li, ul, ul]) share one deferred </li>, so keep it open
                    // while another list follows as the next sibling and emit it only after
                    // the last list of the run.
                    auto const& parent_frame = call_stack.current_frame();
                    if (parent_frame.next == parent_frame.end ||
                        (parent_frame.next->get_node_kind() != ::pltxt2htm::NodeKind::list_ul &&
                         parent_frame.next->get_node_kind() != ::pltxt2htm::NodeKind::list_ol)) {
                        result.append(u8"</li>");
                    }
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_ol: {
                result.append(u8"</ol>");
                auto const parent_tag_type = call_stack.current_frame().get_nested_tag_type();
                if (parent_tag_type == ::pltxt2htm::NodeKind::list_ul ||
                    parent_tag_type == ::pltxt2htm::NodeKind::list_ol) {
                    // See the list_ul case above: keep the deferred </li> open across
                    // consecutive sibling lists and close it after the last one.
                    auto const& parent_frame = call_stack.current_frame();
                    if (parent_frame.next == parent_frame.end ||
                        (parent_frame.next->get_node_kind() != ::pltxt2htm::NodeKind::list_ul &&
                         parent_frame.next->get_node_kind() != ::pltxt2htm::NodeKind::list_ol)) {
                        result.append(u8"</li>");
                    }
                }
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::list_li_checkbox:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::list_li: {
                // If the next sibling in the parent list is itself a list (the Markdown
                // nested-list shape), defer </li> so the nested list renders inside this
                // item; the nested list's closing appends the deferred </li>.
                auto const& parent_frame = call_stack.current_frame();
                if (parent_frame.next != parent_frame.end) {
                    auto const next_kind = parent_frame.next->get_node_kind();
                    if (next_kind == ::pltxt2htm::NodeKind::list_ul || next_kind == ::pltxt2htm::NodeKind::list_ol) {
#if __cpp_break_label >= 202611L
                        continue entry;
#else
                        goto entry;
#endif
                    }
                }
                result.append(u8"</li>");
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
                result.append(u8"</code>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_inline: {
                pltxt2htm_assert(mode != PlWebTextBackendMode::roundtrip,
                                 u8"Unexpected md_latex_inline node in roundtrip mode");
                result.push_back(u8'$');
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_block: {
                pltxt2htm_assert(mode != PlWebTextBackendMode::roundtrip,
                                 u8"Unexpected md_latex_block node in roundtrip mode");
                result.append(u8"$$");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_block_quotes:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_blockquote: {
                result.append(u8"</blockquote>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table: {
                result.append(u8"</table>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tr: {
                result.append(u8"</tr>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_td: {
                result.append(u8"</td>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_th: {
                result.append(u8"</th>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_thead: {
                result.append(u8"</thead>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tbody: {
                result.append(u8"</tbody>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_tfoot: {
                result.append(u8"</tfoot>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_caption: {
                result.append(u8"</caption>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::table_colgroup: {
                result.append(u8"</colgroup>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::code_fence: {
                result.append(u8"</code></pre>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_external:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::unity_link:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_link:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::url:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_a: {
                result.append(u8"</a>");
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            default:
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected nested tag type in text backend");
                }
            }
        }
    }
}

} // namespace pltxt2htm::details

#include "../macros/pop_contracts.hh"
