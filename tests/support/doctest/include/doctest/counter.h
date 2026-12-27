#pragma once

// Clang diagnoses __COUNTER__ at each expansion site, even after a diagnostic pop.
// Isolate just this extension, not the caller's macros or the rest of doctest.
#ifdef __clang__
    #pragma clang system_header
#endif
#define DOCTEST_COUNTER __COUNTER__
