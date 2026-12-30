#pragma once

#include <pltxt2htm/sys/libpy/definitions.hh>

namespace pltxt2htm::py {

using ::pltxt2htm::sys_libpy::PyObject;

extern "C" {

using KeywordParser = PyObject* (*)(PyObject*, PyObject*, PyObject*) noexcept;

[[nodiscard]]
PyObject* common_parser(PyObject*, PyObject*, PyObject*) noexcept;
[[nodiscard]]
PyObject* fixedadv_parser(PyObject*, PyObject*, PyObject*) noexcept;

} // extern "C"

} // namespace pltxt2htm::py
