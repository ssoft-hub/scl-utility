# ScL Utility

[![GitLab Pipeline](https://img.shields.io/gitlab/pipeline-status/ssoft-scl%2Fscl-utility?branch=dev&label=GitLab%20Pipeline)](https://gitlab.com/ssoft-scl/scl-utility/-/pipelines)
[![GitHub Lint](https://img.shields.io/github/actions/workflow/status/ssoft-hub/scl-utility/lint.yml?branch=dev&label=GitHub%20Lint)](https://github.com/ssoft-hub/scl-utility/actions/workflows/lint.yml)
[![GitLab Pages](https://img.shields.io/badge/pages-gitlab-orange)](https://ssoft-scl.gitlab.io/scl-utility/)
[![GitHub Pages](https://img.shields.io/badge/pages-github-blue)](https://ssoft-hub.github.io/scl-utility/)

Common C++ utilities not available in the standard library.

ScL Utility is a header-only module of the ScL Toolkit. It provides erased views over any
value, portable attribute macros, type-classifying concepts, a type-safe set of
enumeration values,
non-cryptographic hashes, parent-child tree hierarchies, compile-time and runtime name
extraction, preprocessor utilities and extended type traits. Licensed under
[The Unlicense](LICENSE.md).

## Features

Every group has its own umbrella header; `#include <scl/utility.h>` pulls in all ten.

- **Any** — one erased object, owned or viewed in place (`#include <scl/utility/any.h>`):
  - `any` — owning holder of one object of any type; two pointers wide, no RTTI, whole
    lifecycle usable in constant evaluation, small objects stored in place
  - `any_view` — storable read-only view over a typed lvalue or a `std::any`; two pointers
    wide, no allocation, no RTTI required
  - `any_mutable_view` — the same view granting write access; refuses a `const` object and
    a temporary, and its own constness forbids rebinding rather than writing
  - `any_arg` — parameter-position companion that also binds temporaries and grants write
    access when the argument was an unqualified object
  - `any_switch` — a branch chain running the one branch whose type the erased value holds
  - `any_cast` — recovers the value by pointer (`nullptr` on mismatch), by copy, or by
    const reference
- **Attribute** - portable compiler attribute macros (`#include <scl/utility/attribute.h>`):
  - `SCL_NO_UNIQUE_ADDRESS` - portable `[[no_unique_address]]` (MSVC/GCC/Clang)
  - `SCL_ASSUME(expr)` - optimizer hint: expression is always true
  - `SCL_UNREACHABLE()` - mark unreachable code path
  - `SCL_FORCE_INLINE` / `SCL_NOINLINE` - inlining control
  - `SCL_NORETURN` - mark functions that never return
  - `SCL_DEPRECATED` / `SCL_DEPRECATED_MSG(msg)` - deprecation warnings
  - `SCL_FALLTHROUGH` - suppress implicit-fallthrough warning in `switch`
  - `SCL_NODISCARD` / `SCL_NODISCARD_MSG(msg)` - warn on discarded return value
  - `SCL_MAYBE_UNUSED` - suppress unused-entity warnings
  - `SCL_LIKELY` / `SCL_UNLIKELY` - C++20 statement branch hints
  - `SCL_LIKELY_EXPR(expr)` / `SCL_UNLIKELY_EXPR(expr)` - expression branch hints via `__builtin_expect`
  - `SCL_HOT` / `SCL_COLD` - function frequency hints
  - `SCL_LIFETIMEBOUND` - dangling-reference detection (Clang `-Wdangling`, MSVC code analysis)
  - `SCL_UNSEQUENCED` / `SCL_REPRODUCIBLE` - purity annotations (`gnu::const` and `gnu::pure` on GCC/Clang)
  - `SCL_INDETERMINATE` - C++26 opt-in to indeterminate storage
- **Concepts** - concept form of the standard type traits that have no `std` concept
  (`#include <scl/utility/concepts.h>`)
- **Meta** — compile-time name extraction without RTTI (`#include <scl/utility/meta.h>`):
  - `type_name<T>` / `type_short_name<T>` — human-readable type names
  - `enum_name<V>` / `enum_short_name<V>` — enum member names
  - `symbol_name<S>` / `symbol_short_name<S>` — function and data member names
  - `type_key` / `type_key_of<T>` — RTTI-free identity key that tells TU-local types apart
- **Runtime** - the runtime counterparts of the meta utilities
  (`#include <scl/utility/runtime.h>`):
  - `type_name(obj)` / `type_short_name(obj)` - the dynamic type's name of a polymorphic object, via RTTI
  - `enum_string(v)` - any enum value as `"Type::N"`, named or not, without RTTI
- **Preprocessor** - macros of the build and of compile time
  (`#include <scl/utility/preprocessor.h>`):
  - `SCL_HAS_RTTI` / `SCL_HAS_EXCEPTIONS` - whether the translation unit is compiled with RTTI
    and with exceptions
  - `SCL_HAS_THREADS` - whether the standard library supports threads
  - `SCL_FORWARD` - a comma-separated list passed through one parameter of another macro
  - `SCL_COUNTER_VALUE` / `SCL_COUNTER_NEXT` - a counter per tag type, read and advanced at
    compile time
- **Type traits** — extended helpers:
  - Detection idiom (`is_detected`, `detected_t`, `detected_or`)
  - `forward_like` — forward with value category of another type
  - `member_like` — member pointer trait decomposition
  - `overload_cast<Args...>` — overloaded function pointer disambiguation
  - `signature_t<F>` and the namespace `signature` - the parts of a callable type
- **Hierarchy** — parent-child tree structures (`#include <scl/utility/hierarchy.h>`):
  - `node<Payload, Allocator>` — tree node owning children in `std::list`
  - `tree<Payload, Observer, Allocator>` — root-level node list with observer notifications
  - `observer_tuple<Tree, Observers...>` — fan-out adapter for N observers via `std::apply`
  - Free algorithm functions: `has_parent`, `parent_of`, `is_parent_of`, `is_ancestor_of`,
    `are_sibling`, `are_identical` — adapt to any type via ADL (`adl_parent`,
    `adl_has_parent`, `adl_identity`)
- **Hash** — hash functions computed at compile time and at run time (`#include <scl/utility/hash.h>`):
  - `fnv1a`, `djb2`, `sdbm` — 64-bit hashes over a byte range; chainable
  - `byte_view` — spells a range of wider elements as the bytes a hash function takes
  - `jenkins_one_at_a_time` — 32-bit Jenkins one-at-a-time hash
  - `siphash` — SipHash-2-4 64-bit hash under a 128-bit key; chosen collisions need the key
  - `key<Hasher>` — strongly-typed hash value; usable as `switch`/`case` label,
    STL unordered container key, and non-type template parameter (C++20 NTTP)
- **Flags** - a set of values of an enumeration in place of a bit mask of an integer type
  (`#include <scl/utility/flags.h>`)

## Requirements

- C++20 compiler (MSVC 19.30+, GCC 13+, Clang 16+); MSVC with two-phase name lookup, that is with
  `/permissive-` (the default from C++20) and without `/Zc:twoPhase-`
- CMake 3.23+, and only to build the tests, the examples, or an installed package —
  using the headers needs no build step

## Installation

The module is header-only: putting its `src` on the include path is enough.

```cmake
target_include_directories(your_target PRIVATE path/to/scl-utility/src)
```

To get the `scl::utility` target instead, take it from an installed toolkit:

```cmake
find_package(scl REQUIRED COMPONENTS utility)
target_link_libraries(your_target PRIVATE scl::utility)
```

The same target comes from the CMake entry point of the module, `project/cmake/`, added to
the build tree:

```cmake
add_subdirectory(path/to/scl-utility/project/cmake scl-utility)
target_link_libraries(your_target PRIVATE scl::utility)
```

Then include the umbrella header or a single component:

```cpp
#include <scl/utility.h>            // every group
#include <scl/utility/meta.h>       // one group
#include <scl/utility/meta/type.h>  // one header
```

## Quick start

Six programs, one per topic that reads in a few lines. Each is compiled as an example, so
what follows is the code that builds, not a paraphrase of it.

Names of types and enumerators at compile time, without RTTI
([`example/quick_start/meta`](example/quick_start/meta/quick_start_meta_example.cpp)):

<!-- snippet: example/quick_start/meta/quick_start_meta_example.cpp -->
```cpp
#include <scl/utility/meta/enum.h>
#include <scl/utility/meta/type.h>

#include <iostream>

enum class color
{
    red,
    green,
};

int main()
{
    static_assert(scl::type_name<int>() == "int");
    static_assert(scl::enum_short_name<color::green>() == "green");

    std::cout << scl::type_name<color>() << '\n';        // color; MSVC: enum color
    std::cout << scl::enum_name<color::green>() << '\n'; // color::green
}
```

A string as a `switch` label and as a template parameter
([`example/quick_start/hash`](example/quick_start/hash/quick_start_hash_example.cpp)):

<!-- snippet: example/quick_start/hash/quick_start_hash_example.cpp -->
```cpp
#include <scl/utility/hash/key.h>

#include <iostream>
#include <string_view>

using namespace std::string_view_literals;

using scl::hash::key;

int code_of(std::string_view command)
{
    switch (key<>{command})
    {
    case key<>{"start"sv}:
        return 1;
    case key<>{"stop"sv}:
        return 2;
    default:
        return 0;
    }
}

template <key<> Command>
constexpr bool is_start = (Command == key<>{"start"sv});

static_assert(is_start<key<>{"start"sv}>);

int main()
{
    std::cout << code_of("start") << code_of("stop") << code_of("pause") << '\n'; // 120
}
```

A type-safe set of enumeration values
([`example/quick_start/flags`](example/quick_start/flags/quick_start_flags_example.cpp)):

<!-- snippet: example/quick_start/flags/quick_start_flags_example.cpp -->
```cpp
#include <scl/utility/flags.h>

#include <iostream>

enum class permission
{
    read,
    write,
    execute,
};

using permissions = scl::flags<permission>;

constexpr permissions read_write{permission::read, permission::write};

static_assert(read_write.all_of(permission::read, permission::write));
static_assert(read_write.none_of(permission::execute));

int main()
{
    permissions granted = read_write;
    granted |= permission::execute;

    std::cout
        << granted[permission::read]    // 1
        << granted[permission::execute] // 1
        << granted.size() << '\n';      // 3
}
```

One function accepting any argument type, and one chain choosing the branch
([`example/quick_start/any`](example/quick_start/any/quick_start_any_example.cpp)):

<!-- snippet: example/quick_start/any/quick_start_any_example.cpp -->
```cpp
#include <scl/utility/any.h>

#include <iostream>
#include <string>

using ::std::string;

string from_int(int number) { return "int " + ::std::to_string(number); }
string from_string(string const & text) { return "string " + text; }
string from_other(::scl::any_arg value) { return "other " + string{value.type_name()}; }

// The chain holds no subject: build it once, apply it to whatever turns up.
auto const describe =
    ::scl::any_switch<string>() //
        .in_case<int>(from_int)
        .in_case<string const &>(from_string)
        .or_else(from_other);

void print(::scl::any_arg value) { ::std::cout << *describe.apply(value) << '\n'; }

int main()
{
    print(string{"text"}); // string text
    print(42);             // int 42
    print(2.5);            // other double
}
```

A parent-child tree whose relationships stay queryable and whose changes reach an
observer
([`example/quick_start/hierarchy`](example/quick_start/hierarchy/quick_start_hierarchy_example.cpp)):

<!-- snippet: example/quick_start/hierarchy/quick_start_hierarchy_example.cpp -->
```cpp
#include <scl/utility/hierarchy.h>

#include <iostream>
#include <string>

using person = ::scl::hierarchy::node<::std::string>;

// Every insertion, erasure and payload change reaches the observer the tree carries.
template <typename Tree>
struct headcount
{
    int size = 0;

    void on_insert(Tree::iterator) { ++size; }
    void on_erase(Tree::const_iterator) { --size; }
    void on_clear() { size = 0; }
    void on_change(Tree::const_payload_reference, Tree::const_payload_reference) {}
};

using company = ::scl::hierarchy::tree<::std::string, headcount>;

int main()
{
    person lead{"lead"};
    person & senior = *lead.emplace_back("senior");
    senior.emplace_back("junior");

    person const & junior = senior.front();
    ::std::cout
        << ::std::boolalpha                                     //
        << ::scl::hierarchy::is_parent_of(senior, junior)       // true
        << ::scl::hierarchy::is_ancestor_of(lead, junior)       // true
        << ::scl::hierarchy::is_parent_of(lead, junior) << '\n' // false
        ;

    company staff;
    company::reference root = *staff.push_back("lead");
    root.push_back("senior");
    ::std::cout << staff.get_observer().size << '\n'; // 2
}
```

Picking an overload and carrying a value category over
([`example/quick_start/type_traits`](example/quick_start/type_traits/quick_start_type_traits_example.cpp)):

<!-- snippet: example/quick_start/type_traits/quick_start_type_traits_example.cpp -->
```cpp
#include <scl/utility/type_traits/forward_like.h>
#include <scl/utility/type_traits/overload_cast.h>

#include <iostream>
#include <type_traits>

struct widget
{
    void update(int) { std::cout << "update(int)\n"; }
    void update(double) { std::cout << "update(double)\n"; }
};

// The value category and cv-qualification of the owner, applied to a member type.
static_assert(std::is_same_v<scl::forward_like_t<widget const &, int>, int const &>);
static_assert(std::is_same_v<scl::forward_like_t<widget &&, int>, int &&>);

int main()
{
    auto const update_int = scl::overload_cast<int>(&widget::update);

    widget instance;
    (instance.*update_int)(1); // update(int)
}
```

## Examples

An example lives at `example/<group>/<name>/` and builds into one runnable program named
`utility_<group>_<name>_example`, which is also what its source is called:
`example/hierarchy/node` builds `utility_hierarchy_node_example` from
`hierarchy_node_example.cpp`. The same sources appear on the Examples page of the generated
reference.

- [`example/any/common`](example/any/common/any_common_example.cpp) — `any_view` over a typed lvalue and over a
  `std::any`, `any_arg` in parameter position, and an `any_switch` chain.
- [`example/any/owning`](example/any/owning/any_owning_example.cpp) — `scl::any` storing in place or through an
  allocator, its lifecycle at compile time, copying on request, and the views reading its content.
- [`example/any/mutable_view`](example/any/mutable_view/any_mutable_view_example.cpp) — a stored write into a
  caller's object, a branch chain that writes, and writing during constant evaluation.
- [`example/flags/common`](example/flags/common/flags_common_example.cpp) - a set of
  permissions with the set of all of them declared `constexpr`, queries, set algebra and iteration
  in both directions.
- [`example/hash/byte_view`](example/hash/byte_view/hash_byte_view_example.cpp) - hashing a range
  of elements wider than a byte through `hash::byte_view`, the least significant byte first.
- [`example/hash/concepts`](example/hash/concepts/hash_concepts_example.cpp) - the element and the
  range a hash function takes, and a hash function of the caller's own constrained alike.
- [`example/hash/djb2`](example/hash/djb2/hash_djb2_example.cpp),
  [`example/hash/fnv1a`](example/hash/fnv1a/hash_fnv1a_example.cpp),
  [`example/hash/jenkins_one_at_a_time`](example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp),
  [`example/hash/sdbm`](example/hash/sdbm/hash_sdbm_example.cpp) - hashing text with each algorithm,
  and continuing a value with a second range.
- [`example/hash/key`](example/hash/key/hash_key_example.cpp) - `hash::key` built from text,
  dispatched on in a `switch` statement, kept in an unordered map and computed by a hasher of the
  caller's own.
- [`example/hash/key_nttp`](example/hash/key_nttp/hash_key_nttp_example.cpp) - `hash::key` as a
  template argument: a type tagged by a string, a specialisation selected by a string, dispatch on
  a string known at compile time.
- [`example/hash/siphash`](example/hash/siphash/hash_siphash_example.cpp) - SipHash-2-4 under the
  default key, a fixed key and a key drawn at run time.
- [`example/hierarchy/node`](example/hierarchy/node/hierarchy_node_example.cpp) — an organization
  chart built from `hierarchy::node`, reorganized with `take()` and `transfer()`.
- [`example/hierarchy/tree`](example/hierarchy/tree/hierarchy_tree_example.cpp) — a task board on
  `hierarchy::tree` with two observers composed through `observer_tuple`.
- [`example/meta/type_key`](example/meta/type_key/meta_type_key_example.cpp) — a hashable handle over `type_key`,
  used as an unordered-container key.
- [`example/meta/type_name`](example/meta/type_name/meta_type_name_example.cpp) — `type_name`
  and `type_short_name`, and the part of a rendered name that depends on the compiler. It is
  the source of the snippets on the `meta/type_name` pages.
- [`example/runtime/enum_string`](example/runtime/enum_string/runtime_enum_string_example.cpp) - `enum_string` against its
  compile-time counterpart, including values outside the enumerator set.
- [`example/runtime/type_name`](example/runtime/type_name/runtime_type_name_example.cpp) - compile-time and runtime
  type names side by side under polymorphism.

The programs under `example/quick_start/` are the shortest form of each topic, and are the
source of the snippets in the Quick start above:

- [`example/quick_start/any`](example/quick_start/any/quick_start_any_example.cpp)
- [`example/quick_start/flags`](example/quick_start/flags/quick_start_flags_example.cpp)
- [`example/quick_start/hash`](example/quick_start/hash/quick_start_hash_example.cpp)
- [`example/quick_start/hierarchy`](example/quick_start/hierarchy/quick_start_hierarchy_example.cpp)
- [`example/quick_start/meta`](example/quick_start/meta/quick_start_meta_example.cpp)
- [`example/quick_start/type_traits`](example/quick_start/type_traits/quick_start_type_traits_example.cpp)

## Doxygen

- [GitLab Pages](https://ssoft-scl.gitlab.io/scl-utility/dev/)
- [GitHub Pages](https://ssoft-hub.github.io/scl-utility/dev/)

## Documentation

- [English](doc/md/en/Main.md)
- [Русский](doc/md/ru/Main.md)

## See also

- [CHANGELOG](CHANGELOG.md)
- [CONTRIBUTING](CONTRIBUTING.md)
