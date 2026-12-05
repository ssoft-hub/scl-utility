# djb2a hash function

The function template `scl::hash::djb2` computes the 64-bit hash value of a range of bytes by
the algorithm djb2a, and the function object `scl::hash::djb2_hasher` computes the same value for
an object of the class template [`key`](key.md). The hash value can be computed both while the
program runs and while it compiles. The algorithm djb2a differs from the original algorithm djb2
in joining each byte to the value by an exclusive or rather than by an addition.

- Header: `#include <scl/utility/hash/djb2.h>`

```cpp
namespace scl::hash
{
    template <concepts::hashable_range Range>
    [[nodiscard]] constexpr std::uint64_t djb2(Range && range, std::uint64_t h = 5381ull)
        noexcept(/* see below */);

    struct djb2_hasher
    {
        using result_type = std::uint64_t;

        template <concepts::hashable_range Range>
        [[nodiscard]] constexpr result_type operator()(Range && range) const noexcept(/* see below */);
    };
}
```

## Hash value

| Property | Value |
|---|---|
| Width | 64 bits |
| Initial value | `5381` |
| Step for each byte | `h = (h * 33) ^ byte` |
| Exceptions | none where traversing the range throws none |

The range has to satisfy the concept [`hashable_range`](concepts.md#range), so only a range of
one-byte elements is taken by the function, and a bounded array is refused. The hash value depends
only on the bytes of the range, so the same characters passed as the view `"start"sv`, as an object
of the type `std::string` or as an object of the type `std::span` have one hash value.

<!-- snippet: example/hash/djb2/hash_djb2_example.cpp hash -->
```cpp
constexpr std::uint64_t start_id = scl::hash::djb2("start"sv);

static bool is_start(std::string const & command) { return scl::hash::djb2(command) == start_id; }
```

## Continuing a value

No final step is performed, so the hash value of one range can be passed as the initial value of the
call for the next range. Two ranges hashed one after the other in this way have the hash value of
the two joined, and for an empty range the initial value is returned unchanged.

<!-- snippet: example/hash/djb2/hash_djb2_example.cpp chain -->
```cpp
static_assert(scl::hash::djb2("bar"sv, scl::hash::djb2("foo"sv)) == scl::hash::djb2("foobar"sv));
static_assert(scl::hash::djb2(""sv) == 5381ull);
```

## Hasher

The call operator of the function object `djb2_hasher` returns the result of the call `djb2(range)`
with the default initial value, and throws no exception where that call throws none. The type
`djb2_hasher` satisfies the concept [`byte_hasher`](key.md#hasher), so it can be passed as the
template argument of the class template `key`.

<!-- snippet: example/hash/djb2/hash_djb2_example.cpp hasher -->
```cpp
constexpr scl::hash::key<scl::hash::djb2_hasher> start_key{"start"sv};

static_assert(scl::hash::djb2_hasher{}("start"sv) == scl::hash::djb2("start"sv));
static_assert(start_key.value == scl::hash::djb2("start"sv));
```

## Examples

- [`example/hash/djb2`](../../../../example/hash/djb2/hash_djb2_example.cpp)

---

Previous: [View of the bytes of multibyte elements](byte_view.md) |
Next: [FNV-1a hash function](fnv1a.md) | [Back to the group](index.md) |
[Back to the main page](../Main.md)
