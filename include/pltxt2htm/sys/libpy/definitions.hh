#pragma once

// Share CPython's object tag without depending on the version-specific layout.
struct _object;

namespace pltxt2htm::sys_libpy {

using PyObject = ::_object;

} // namespace pltxt2htm::sys_libpy
