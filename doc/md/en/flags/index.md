# Flags

An object of the type `scl::flags<Enum>` holds a set of values of the enumeration `Enum` in place of
a bit mask of an integer type. A set accepts no integers and no values of other enumerations, since
its member functions and operators take only values of the type `Enum` and sets of the same type.
Each value takes one bit whose number equals the value itself, so the enumerators need no values
written as powers of two. Every operation on a set can run both at run time and at compile time.

A value is out of range when it is negative or not less than the width of the set. Such a value is
an error of the program, so every member function and every operator that takes a value of the type
`Enum` rejects it. In constant evaluation, a call with such a value is not a constant expression, so
a program that makes such a call where a constant expression is required, for example in the
initializer of a `constexpr` variable, does not compile. At run time the call throws
`std::out_of_range`, and when [`SCL_HAS_EXCEPTIONS`](../preprocessor/exceptions.md) is `0`, it ends
the program through `std::abort()`.

The class template is declared in the namespace `scl`.

- Header: `#include <scl/utility/flags.h>`

| Header | Page | Declares |
|---|---|---|
| `<scl/utility/flags.h>` | [Set of enumeration values](flags.md) | `flags`, `flags::const_iterator`, `SCL_HAS_FLAGS_ALL` |

## Documentation of the group

### Class templates

- [Set of enumeration values](flags.md) - holding, combining by set operations, querying and
  iterating a set of values of an enumeration

### Benchmarks

- [Flags Benchmarks](benchmark.md) - the cost of a call, the choice of the width of the integers
  that hold the bits, and the size of the code

### Examples

- [`example/flags/common`](../../../../example/flags/common/flags_common_example.cpp)
- [`example/quick_start/flags`](../../../../example/quick_start/flags/quick_start_flags_example.cpp)

---

Next: [Set of enumeration values](flags.md) | [Back to the main page](../Main.md)
