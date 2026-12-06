#pragma once

struct _object;

namespace pltxt2htm::py {

extern "C" {

using KeywordParser = ::_object* (*)(::_object*, ::_object*, ::_object*) noexcept;

[[nodiscard]]
::_object* common_parser(::_object*, ::_object*, ::_object*) noexcept;
[[nodiscard]]
::_object* fixedadv_parser(::_object*, ::_object*, ::_object*) noexcept;

} // extern "C"

} // namespace pltxt2htm::py
