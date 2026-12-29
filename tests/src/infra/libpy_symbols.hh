#pragma once

#include <type_traits>
#include <pltxt2htm/sys/libpy/libpy.hh>

namespace libpy_symbols_test {

using ::pltxt2htm::sys_libpy::PyObject;

// Check the binding ABI without linking the core tests against CPython.
static_assert(::std::is_same_v<decltype(::pltxt2htm::sys_libpy::PyArg_ParseTupleAndKeywords),
                               int(PyObject*, PyObject*, char const*, char const* const*, ...) noexcept>);
static_assert(
    ::std::is_same_v<decltype(::pltxt2htm::sys_libpy::PyUnicode_FromString), PyObject*(char const*) noexcept>);

} // namespace libpy_symbols_test
