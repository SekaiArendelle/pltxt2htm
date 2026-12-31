/**
 * @file pl_reference_tag.hh
 * @brief Parse PL entity references with directly repeated targets.
 */

#pragma once

#include <cstddef>
#include <utility>
#include "../../ast/ast.hh"
#include "../../ast/node_kind.hh"
#include "../../container/string_view.hh"
#include "../call_stack.hh"
#include "frame_context.hh"
#include "try_parse.hh"

namespace pltxt2htm::details {

// The caller has matched the reference kind. A different target is still forbidden.
[[nodiscard]]
constexpr auto try_fold_repeated_reference(ParserFrame& frame, TryParseObjectIdTagResult const& tag) noexcept -> bool {
    auto& reference = frame.as_object_id_info();
    if (reference.id != tag.id) {
        return false;
    }
    ++reference.redundant_depth;
    frame.current_index += tag.tag_len + 2;
    return true;
}

[[nodiscard]]
constexpr auto try_close_repeated_reference(ParserFrameContextWithObjectIdInfo& reference, ::std::size_t& current_index,
                                            ::std::size_t tag_len) noexcept -> bool {
    if (reference.redundant_depth == 0) {
        return false;
    }
    --reference.redundant_depth;
    current_index += tag_len + 2;
    return true;
}

[[nodiscard]]
constexpr auto try_open_pl_discussion_tag(::pltxt2htm::container::U8StringView pltext,
                                          ::pltxt2htm::details::CallStack<ParserFrame>& call_stack) noexcept -> bool {
    auto result = ::pltxt2htm::details::try_parse_object_id_tag<u8"iscussion">(pltext);
    if (!result.has_value()) {
        return false;
    }
    auto& frame = call_stack.current_frame();
    if (frame.get_nested_tag_type() == ::pltxt2htm::NodeKind::pl_discussion) {
        return ::pltxt2htm::details::try_fold_repeated_reference(frame, result.value());
    }
    if (::pltxt2htm::details::has_blocking_link_frame(call_stack)) {
        return false;
    }
    auto&& [tag_len, id] = result.value();
    frame.current_index += tag_len + 2;
    call_stack.push_frame(ParserFrame(
        FrontendContextVariant{
            ParserFrameContextWithObjectIdInfo{.pltext = pltext.subview(tag_len), .id = ::std::move(id)},
            ::pltxt2htm::NodeKind::pl_discussion},
        ::pltxt2htm::Ast{}));
    return true;
}

[[nodiscard]]
constexpr auto try_open_pl_experiment_tag(::pltxt2htm::container::U8StringView pltext,
                                          ::pltxt2htm::details::CallStack<ParserFrame>& call_stack) noexcept -> bool {
    auto result = ::pltxt2htm::details::try_parse_object_id_tag<u8"xperiment">(pltext);
    if (!result.has_value()) {
        return false;
    }
    auto& frame = call_stack.current_frame();
    if (frame.get_nested_tag_type() == ::pltxt2htm::NodeKind::pl_experiment) {
        return ::pltxt2htm::details::try_fold_repeated_reference(frame, result.value());
    }
    if (::pltxt2htm::details::has_blocking_link_frame(call_stack)) {
        return false;
    }
    auto&& [tag_len, id] = result.value();
    frame.current_index += tag_len + 2;
    call_stack.push_frame(ParserFrame(
        FrontendContextVariant{
            ParserFrameContextWithObjectIdInfo{.pltext = pltext.subview(tag_len), .id = ::std::move(id)},
            ::pltxt2htm::NodeKind::pl_experiment},
        ::pltxt2htm::Ast{}));
    return true;
}

} // namespace pltxt2htm::details
