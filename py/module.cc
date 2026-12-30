#include <Python.h>
#include <memory>
#include <pltxt2htm/container/array.hh>
#include <pltxt2htm/version.hh>

#include "parsers.hh"

// Require the real three-argument noexcept signature before erasing it for CPython's table.
[[nodiscard]]
static constexpr auto keyword_method(char const* name, ::pltxt2htm::py::KeywordParser parser) noexcept
    -> ::PyMethodDef {
    return {name, reinterpret_cast<::PyCFunction>(static_cast<::PyCFunctionWithKeywords>(parser)),
            METH_VARARGS | METH_KEYWORDS, nullptr};
}

static auto methods_ = ::pltxt2htm::container::to_array<::PyMethodDef>({
    ::keyword_method("common_parser", ::pltxt2htm::py::common_parser),
    ::keyword_method("fixedadv_parser", ::pltxt2htm::py::fixedadv_parser),
    {nullptr, nullptr, 0, nullptr},
});

static ::PyModuleDef pltxt2htm_py_module = {
    .m_base = PyModuleDef_HEAD_INIT,
    .m_name = "pltxt2htm",
    .m_doc = "Parse Quantam-Physics's text to html",
    /* size of per-interpreter state of the module, or -1 if the module keeps state in global variables. */
    .m_size = -1,
    .m_methods = ::methods_.data(),
    .m_slots = nullptr,
    .m_traverse = nullptr,
    .m_clear = nullptr,
    .m_free = nullptr};

PyMODINIT_FUNC PyInit_pltxt2htm() noexcept {
    ::PyObject* m = ::PyModule_Create(::std::addressof(::pltxt2htm_py_module));
    if (m == nullptr) [[unlikely]] {
        return nullptr;
    }

    ::PyModule_AddObject(
        m, "__version__",
        ::PyTuple_Pack(3, ::PyLong_FromLong(::pltxt2htm::version::major),
                       ::PyLong_FromLong(::pltxt2htm::version::minor), ::PyLong_FromLong(::pltxt2htm::version::patch)));

    return m;
}
