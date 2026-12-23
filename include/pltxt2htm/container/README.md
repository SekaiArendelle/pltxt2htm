# Ordered associative containers

`Map` and `Set` store unique keys in comparator order. Include
`<pltxt2htm/container/map.hh>` or `<pltxt2htm/container/set.hh>`, or use the main
`<pltxt2htm/pltxt2htm.hh>` header. Both types are also exported by the
`pltxt2htm` C++ module.

```cpp
#include <pltxt2htm/container/map.hh>
#include <pltxt2htm/container/set.hh>

pltxt2htm::container::Map<int, int> counts{};
counts.try_emplace(7, 1); // Explicitly insert a key and construct its value.
counts[7] += 1;          // Access an existing value.
counts.insert_or_assign(9, 3);

if (auto found = counts.find(11); found != counts.end()) {
    found->second += 1;
}

pltxt2htm::container::Set<int> keys{9, 7, 9}; // Iterates as 7, 9.
keys.insert(11);
```

`Map::operator[]` requires an existing key and returns a mapped-value reference.
It supports both mutable and const maps, never inserts, and does not require a
default-constructible mapped type. A missing key violates a precondition checked
according to the build-wide `PLTXT2HTM_CONTRACTS` setting: enforce (`0`, the
default) reports a diagnostic and terminates; quick-enforce (`1`) traps; ignore
(`2`) assumes the precondition, so violating it is undefined behavior. There is
no `at()` member. Use `find()` or `contains()` when a key may be absent.

`try_emplace()` leaves an existing mapped value and its construction arguments
untouched on a duplicate key. `insert_or_assign()` explicitly replaces the
mapped value of an existing key. Keys reached through either container's
iterators cannot be modified; map iterators allow changes to `second`.

Both containers provide bidirectional and reverse iteration, insertion and
emplacement, key/iterator/range erasure, `find()`, `contains()`, `count()`,
`lower_bound()`, `upper_bound()`, `equal_range()`, copying, moving, and swapping.
Keys are equivalent when neither compares less than the other. Transparent
comparators support lookup and key erasure with other compatible key types.
The default comparator is `std::less<>`.

Storage uses an AVL tree with fast_io's stateless allocation facilities.
Lookup, insertion, and single-element erasure take O(log n) time. Copying and
clearing take O(n). Insertion and erasure of other elements preserve element
iterators, pointers, and references. Element iterators follow their nodes
through swap and move; past-the-end iterators remain tied to their original
container. Move construction empties the source. Move assignment exchanges the
two containers' contents, following the existing `Vector` and `Deque`
convention.

Operations are `constexpr` and `noexcept`; the element, comparator, and range
operations they use must complete without throwing. The allocator template
argument is a stateless fast_io allocator, defaulting to
`fast_io::native_global_allocator`. Use `is_empty()` inside the library;
`empty()` is available to downstream code only.
