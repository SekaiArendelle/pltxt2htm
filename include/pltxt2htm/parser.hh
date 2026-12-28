/**
 * @file parser.hh
 * @brief Main parser interface for pltxt2htm
 * @details Provides the main parsing functionality to convert pl-text
 *          (Physics-Lab text) into an Abstract Syntax Tree (AST)
 */

#pragma once

#include <cstddef>
#include "details/call_stack.hh"
#include "container/string_view.hh"
#include "container/optional.hh"
#include "ast/node_kind.hh"
#include "details/literal_string_match.hh"
#include "details/parser/frame_context.hh"
#include "details/parser/parser.hh"
#include "details/macros/push_contracts.hh"

namespace pltxt2htm {

/**
 * @brief Parse pl-text into an Abstract Syntax Tree (AST).
 * Contract mode follows PLTXT2HTM_CONTRACTS.
 * @param[in] pltext The Physics-Lab text content to parse
 * @return An AST representing the parsed structure of the input text
 * @retval pltxt2htm::Ast Abstract Syntax Tree containing the parsed structure
 * @note Nested structures are processed using an explicit call stack.
 * @see pltxt2htm::details::parse_pltxt for the internal implementation
 */
[[nodiscard]]
constexpr auto parse_pltxt(::pltxt2htm::container::U8StringView pltext) noexcept -> ::pltxt2htm::Ast {
    // This stack is used to track nested tag contexts during parsing
    ::pltxt2htm::details::CallStack<::pltxt2htm::details::ParserFrame> call_stack{};
    ::pltxt2htm::Ast result{};

    ::std::size_t start_index{};

    while (true) {
        auto&& [advance_count, has_new_frame] =
            ::pltxt2htm::details::find_next_block_after_line_break(pltext.subview(start_index), call_stack, result);
        start_index += advance_count;
        if (has_new_frame == false) {
            break;
        }
        ::pltxt2htm::NodeKind const type_of_subast{call_stack.current_frame().get_nested_tag_type()};
        auto const opt_html_p_align =
            [&] constexpr noexcept -> ::pltxt2htm::container::Optional<::pltxt2htm::TextAlign> {
            if (type_of_subast == ::pltxt2htm::NodeKind::html_p) {
                return call_stack.current_frame().as_align_info().align;
            }
            return ::pltxt2htm::container::nullopt;
        }();
        auto const opt_unity_align =
            [&] constexpr noexcept -> ::pltxt2htm::container::Optional<::pltxt2htm::TextAlign> {
            if (type_of_subast == ::pltxt2htm::NodeKind::unity_align) {
                return call_stack.current_frame().as_align_info().align;
            }
            return ::pltxt2htm::container::nullopt;
        }();
        auto const opt_unity_margin = [&] constexpr noexcept
            -> ::pltxt2htm::container::Optional<::pltxt2htm::details::ParserFrameContextWithMarginsInfo> {
            if (type_of_subast == ::pltxt2htm::NodeKind::unity_margin) {
                return ::pltxt2htm::details::ParserFrameContextWithMarginsInfo{
                    .pltext = call_stack.current_frame().get_pltext(),
                    .left = call_stack.current_frame().as_margins_info().left,
                    .right = call_stack.current_frame().as_margins_info().right};
            }
            return ::pltxt2htm::container::nullopt;
        }();
        auto const opt_list_start = [&] constexpr noexcept -> ::pltxt2htm::container::Optional<::std::size_t> {
            if (type_of_subast == ::pltxt2htm::NodeKind::list_ol) {
                return call_stack.current_frame().as_list_info().list_start;
            }
            return ::pltxt2htm::container::nullopt;
        }();
        auto const opt_html_div = [&] constexpr noexcept
            -> ::pltxt2htm::container::Optional<::pltxt2htm::details::ParserFrameContextWithMarginsInfo> {
            if (type_of_subast == ::pltxt2htm::NodeKind::html_div) {
                return ::pltxt2htm::details::ParserFrameContextWithMarginsInfo{
                    .pltext = call_stack.current_frame().get_pltext(),
                    .left = call_stack.current_frame().as_margins_info().left,
                    .right = call_stack.current_frame().as_margins_info().right};
            }
            return ::pltxt2htm::container::nullopt;
        }();
        auto&& [subast, consumed_bytes] = ::pltxt2htm::details::parse_pltxt(call_stack);
        switch (type_of_subast) {
        case ::pltxt2htm::NodeKind::md_atx_h1: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdAtxH1>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::md_atx_h2: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdAtxH2>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::md_atx_h3: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdAtxH3>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::md_atx_h4: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdAtxH4>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::md_atx_h5: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdAtxH5>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::md_atx_h6: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdAtxH6>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::md_block_quotes: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdBlockQuotes>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::list_ul: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::ListUl>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::list_ol: {
            auto const list_start = opt_list_start.value();
            result.push_back(
                ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::ListOl>(::std::move(subast), list_start));
            continue;
        }
        case ::pltxt2htm::NodeKind::table: {
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Table>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_p: {
            // details::parse_pltxt reported how many bytes of the html_p frame's pltext it
            // consumed (up to the matching </p>, or all of it if unclosed). Advance start_index
            // past it so the remaining text handler doesn't re-process the consumed content.
            start_index += consumed_bytes;
            auto const html_p_align = opt_html_p_align.value();
            result.push_back(
                ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlP>(::std::move(subast), html_p_align));
            continue;
        }
        case ::pltxt2htm::NodeKind::unity_align: {
            // Advance past the parsed content; alignment was captured before the subparser popped its frame.
            start_index += consumed_bytes;
            auto const unity_align_value = opt_unity_align.value();
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityAlign>(::std::move(subast),
                                                                                               unity_align_value));
            continue;
        }
        case ::pltxt2htm::NodeKind::unity_margin: {
            // Advance past the parsed content; margins were captured before the subparser popped its frame.
            start_index += consumed_bytes;
            auto const unity_margin_info = opt_unity_margin.value();
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityMargin>(
                ::std::move(subast), unity_margin_info.left, unity_margin_info.right));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_div: {
            // Advance past the parsed content; margins were captured before the subparser popped its frame.
            start_index += consumed_bytes;
            auto const margins_info = opt_html_div.value();
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlDiv>(
                ::std::move(subast), margins_info.left, margins_info.right));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_h1: {
            start_index += consumed_bytes;
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_h2: {
            start_index += consumed_bytes;
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH2>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_h3: {
            start_index += consumed_bytes;
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH3>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_h4: {
            start_index += consumed_bytes;
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH4>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_h5: {
            start_index += consumed_bytes;
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH5>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_h6: {
            start_index += consumed_bytes;
            result.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH6>(::std::move(subast)));
            continue;
        }
        case ::pltxt2htm::NodeKind::html_blockquote: {
            start_index += consumed_bytes;
            result.push_back(
                ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlBlockquote>(::std::move(subast)));
            continue;
        }
        default:
            [[unlikely]] {
                pltxt2htm_unreachable(u8"Unexpected node kind");
            }
        }
    }

    if (start_index < pltext.size()) {
        // other common cases
        call_stack.push_frame(::pltxt2htm::details::ParserFrame(
            ::pltxt2htm::details::FrontendContextVariant{
                ::pltxt2htm::details::ParserFrameContextWithPltextInfo{pltext.subview(start_index)},
                ::pltxt2htm::NodeKind::group},
            ::std::move(result)));
        result = ::std::move(::pltxt2htm::details::parse_pltxt(call_stack).subast);
    }

    pltxt2htm_assert(call_stack.empty(), u8"call_stack is not empty");

    return result;
}

} // namespace pltxt2htm

#include "details/macros/pop_contracts.hh"
