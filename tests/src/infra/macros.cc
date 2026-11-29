// Keep this translation unit free of other headers so the lightweight macro
// facilities can also be checked with the compiler's standard include paths disabled.
#include <pltxt2htm/details/macros/push_features.hh>

static_assert(PLTXT2HTM_HAS_BUILTIN(pltxt2htm_test_missing_builtin) == 0);
#if defined(__has_builtin) && (defined(__GNUC__) || defined(__clang__))
static_assert(PLTXT2HTM_HAS_BUILTIN(__builtin_trap));
#else
static_assert(PLTXT2HTM_HAS_BUILTIN(__builtin_trap) == 0);
#endif

#include <pltxt2htm/details/macros/pop_features.hh>

#if defined(PLTXT2HTM_HAS_BUILTIN)
    #error "pop_features.hh must restore an originally undefined macro"
#endif

// A caller's definition must survive replacement and nested macro scopes.
#define PLTXT2HTM_HAS_BUILTIN(builtin) 17
#include <pltxt2htm/details/macros/push_features.hh>
#include <pltxt2htm/details/macros/push_features.hh>

static_assert(PLTXT2HTM_HAS_BUILTIN(pltxt2htm_test_missing_builtin) == 0);

#include <pltxt2htm/details/macros/pop_features.hh>

static_assert(PLTXT2HTM_HAS_BUILTIN(pltxt2htm_test_missing_builtin) == 0);

#include <pltxt2htm/details/macros/pop_features.hh>

static_assert(PLTXT2HTM_HAS_BUILTIN(pltxt2htm_test_missing_builtin) == 17);
#undef PLTXT2HTM_HAS_BUILTIN

#include <pltxt2htm/details/macros/push_min_max.hh>

#if defined(min) || defined(max)
    #error "push_min_max.hh must undefine both macros"
#endif

// Model function-like macros supplied by a dependency inside an outer scope.
#define min(left, right) ((left) - (right))
#define max(left, right) ((left) + (right))
#include <pltxt2htm/details/macros/push_min_max.hh>

#if defined(min) || defined(max)
    #error "nested push_min_max.hh must undefine both macros"
#endif

#include <pltxt2htm/details/macros/pop_min_max.hh>

static_assert(min(2, 3) == -1);
static_assert(max(2, 3) == 5);

#include <pltxt2htm/details/macros/pop_min_max.hh>

#if defined(min) || defined(max)
    #error "pop_min_max.hh must restore originally undefined macros"
#endif

int main() noexcept {
    return 0;
}
