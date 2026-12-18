/**
 * @file for_plweb_title.hh
 * @brief HTML title backend for plweb - generates simple HTML suitable for page titles.
 * @details Provides `plweb_title_backend` for converting
 *          a pl-text AST into a simplified HTML fragment that only supports
 *          color, bold, and italic formatting.
 */
#pragma once

#include "../call_stack.hh"
#include "../../container/string.hh"
#include "../../container/string_view.hh"
#include "frame_context.hh"
#include "html_escape.hh"
#include "../../format/format.hh"
#include "../literal_string_match.hh"
#include "../../ast/vertical_align_value.hh"
#include "../contracts.hh"
#include "../macros/push_contracts.hh"

namespace pltxt2htm::details {

/**
 * @brief Translate pl-text's AST to common HTML (only supports color, b and i tags)
 * @details This backend generates simplified HTML output suitable for basic formatting.
 *          It only processes color tags, bold tags, and italic tags, ignoring
 *          more complex formatting like Markdown syntax or advanced HTML elements.
 *          This is typically used for rendering headers or simple text content.
 * Contract mode follows PLTXT2HTM_CONTRACTS.
 * @param[in] ast_init The AST to convert to HTML
 * @return A string containing the generated HTML
 */
[[nodiscard]]
constexpr auto plweb_title_backend(::pltxt2htm::Ast const& ast_init) noexcept -> ::pltxt2htm::container::U8String {
    ::pltxt2htm::container::U8String result{};
    ::pltxt2htm::details::CallStack<BackendFrame> call_stack{};
    call_stack.push_frame(BackendFrame(ast_init, ::pltxt2htm::NodeKind::group));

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
            case ::pltxt2htm::NodeKind::line_break:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_br: {
                continue;
            }
            case ::pltxt2htm::NodeKind::unity_color: {
                auto const& active_node = node.as_unity_color();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::unity_color));
                result.append(u8"<span style=\"color:");
                result.append(active_node.get_color().to_hex_string());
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
            case ::pltxt2htm::NodeKind::html_span: {
                auto const& active_node = node.as_html_span();
                auto const& span_color_optional = active_node.get_color();
                auto const span_color = span_color_optional.has_value() ? span_color_optional.value().to_hex_string()
                                                                        : ::pltxt2htm::container::U8String{};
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
                    ::pltxt2htm::format::append_decimal(result, font_size.get_value());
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
                        ::pltxt2htm::format::append_decimal(result, vertical_align.get_length().value);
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
            case ::pltxt2htm::NodeKind::md_escape: {
                auto const& active_node = node.as_md_escape();
                ::pltxt2htm::details::append_html_escaped_character(result, active_node.get_character());
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_project: {
                result.append(u8"{Project}");
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_visitor: {
                result.append(u8"{Visitor}");
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_author: {
                result.append(u8"{Author}");
                continue;
            }
            case ::pltxt2htm::NodeKind::pl_macro_coauthors: {
                result.append(u8"{CoAuthors}");
                continue;
            }
            case ::pltxt2htm::NodeKind::html_note:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_col:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_img: {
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
            case ::pltxt2htm::NodeKind::pl_experiment: {
                auto const& active_node = node.as_pl_experiment();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussion: {
                auto const& active_node = node.as_pl_discussion();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_experiments: {
                auto const& active_node = node.as_pl_experiments();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_discussions: {
                auto const& active_node = node.as_pl_discussions();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_user: {
                auto const& active_node = node.as_pl_user();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_trigger: {
                auto const& active_node = node.as_pl_trigger();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_internal: {
                auto const& active_node = node.as_pl_internal();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_size: {
                auto const& active_node = node.as_unity_size();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_voffset: {
                auto const& active_node = node.as_unity_voffset();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_align: {
                auto const& active_node = node.as_unity_align();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_margin: {
                auto const& active_node = node.as_unity_margin();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_del: {
                auto const& active_node = node.as_md_del();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_del: {
                auto const& active_node = node.as_html_del();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_code: {
                auto const& active_node = node.as_html_code();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_mark: {
                auto const& active_node = node.as_html_mark();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::unity_mark: {
                auto const& active_node = node.as_unity_mark();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_u: {
                auto const& active_node = node.as_html_u();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_s: {
                auto const& active_node = node.as_html_s();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_sup: {
                auto const& active_node = node.as_html_sup();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::html_sub: {
                auto const& active_node = node.as_html_sub();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_inline: {
                auto const& active_node = node.as_md_latex_inline();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_latex_block: {
                auto const& active_node = node.as_md_latex_block();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_code_span_1_backtick: {
                auto const& active_node = node.as_md_code_span_1_backtick();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_code_span_2_backtick: {
                auto const& active_node = node.as_md_code_span_2_backtick();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_code_span_3_backtick: {
                auto const& active_node = node.as_md_code_span_3_backtick();
                call_stack.push_frame(BackendFrame(active_node.get_subast(), ::pltxt2htm::NodeKind::group));
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_external: {
                auto const& active_node = node.as_pl_external();
                result.append(u8"<a href=\"");
                auto const& external_url = active_node.get_url().as_string();
                ::pltxt2htm::details::append_html_escaped_attribute_value(
                    result, ::pltxt2htm::container::U8StringView{external_url});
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
            case ::pltxt2htm::NodeKind::url: {
                auto const& active_node = node.as_url();
                auto const& url_str = active_node.as_string();
                ::pltxt2htm::container::U8String escaped_url{};
                ::pltxt2htm::details::append_html_escaped_attribute_value(
                    escaped_url, ::pltxt2htm::container::U8StringView{url_str});
                result.append(u8"<a href=\"");
                result.append(escaped_url);
                result.append(u8"\">");
                result.append(escaped_url);
                result.append(u8"</a>");
                continue;
            }
            case ::pltxt2htm::NodeKind::md_image: {
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::md_hr:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_hr:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_div:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_p:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h1:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h2:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h3:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h4:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h5:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_h6:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::list_ul:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::list_ol:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::list_li_checkbox:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::list_li:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h1:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h2:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h3:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h4:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h5:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_atx_h6:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_tr:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_td:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_th:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_thead:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_tbody:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_tfoot:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_caption:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::table_colgroup:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_blockquote:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_block_quotes:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::code_fence:
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
                [[fallthrough]];
            default:
#endif
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected node kind in title backend");
                }
            }
        }

        {
            bool const has_parent{call_stack.has_parent()};
            auto const top_frame = call_stack.pop_frame();
            if (!has_parent) {
                return result;
            }
            switch (top_frame.get_nested_tag_type()) {
            case ::pltxt2htm::NodeKind::md_double_emphasis_underscore:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::md_double_emphasis_asterisk:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::html_strong:
                [[fallthrough]];
            case ::pltxt2htm::NodeKind::unity_b: {
                result.append(u8"</strong>");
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
            case ::pltxt2htm::NodeKind::group: {
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_trigger: {
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            case ::pltxt2htm::NodeKind::pl_internal: {
#if __cpp_break_label >= 202611L
                continue entry;
#else
                goto entry;
#endif
            }
            default:
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected nested tag type in title backend");
                }
            }
        }
    }
}

} // namespace pltxt2htm::details

#include "../macros/pop_contracts.hh"
