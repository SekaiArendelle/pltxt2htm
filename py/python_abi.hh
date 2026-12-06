#pragma once

// Match CPython's opaque object tag without depending on its version-specific layout.
struct _object;

#include "details/push_python_abi.hh"

// These are ABI aliases, not redeclarations of the functions in Python.h.
// CPython reports errors through its exception indicator, not C++ exceptions.
extern "C" {

// CPython 3.7-3.12 declares keywords as char**, but only reads the array and strings.
// This binding uses only "s", so it does not need the PY_SSIZE_T_CLEAN / SizeT entry point.
[[nodiscard]]
PLTXT2HTM_PY_IMPORT int PLTXT2HTM_PY_CDECL pltxt2htm_py_parse_tuple_and_keywords(::_object*, ::_object*, char const*,
                                                                                 char const* const*, ...) noexcept
    PLTXT2HTM_PY_ASM_NAME(PyArg_ParseTupleAndKeywords);

[[nodiscard]]
PLTXT2HTM_PY_IMPORT ::_object* PLTXT2HTM_PY_CDECL pltxt2htm_py_unicode_from_string(char const*) noexcept
    PLTXT2HTM_PY_ASM_NAME(PyUnicode_FromString);

} // extern "C"

#if defined(_MSC_VER) && !defined(__clang__)
    #if defined(_M_ARM64EC)
        #pragma comment( \
            linker, "/alternatename:__imp_pltxt2htm_py_parse_tuple_and_keywords=__imp_PyArg_ParseTupleAndKeywords")
        #pragma comment(linker, "/alternatename:__imp_pltxt2htm_py_unicode_from_string=__imp_PyUnicode_FromString")
        #pragma comment( \
            linker, \
            "/alternatename:__imp_aux_pltxt2htm_py_parse_tuple_and_keywords=__imp_aux_PyArg_ParseTupleAndKeywords")
        #pragma comment(linker, \
                        "/alternatename:__imp_aux_pltxt2htm_py_unicode_from_string=__imp_aux_PyUnicode_FromString")
    #elif defined(_M_IX86)
        #pragma comment( \
            linker, "/alternatename:__imp__pltxt2htm_py_parse_tuple_and_keywords=__imp__PyArg_ParseTupleAndKeywords")
        #pragma comment(linker, "/alternatename:__imp__pltxt2htm_py_unicode_from_string=__imp__PyUnicode_FromString")
    #elif defined(_M_X64) || defined(_M_ARM64) || defined(_M_ARM)
        #pragma comment( \
            linker, "/alternatename:__imp_pltxt2htm_py_parse_tuple_and_keywords=__imp_PyArg_ParseTupleAndKeywords")
        #pragma comment(linker, "/alternatename:__imp_pltxt2htm_py_unicode_from_string=__imp_PyUnicode_FromString")
    #else
        #error "unsupported MSVC target for the Python ABI imports"
    #endif
#endif

#include "details/pop_python_abi.hh"
