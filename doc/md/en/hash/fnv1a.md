# FNV-1a hash function

The function template `scl::hash::fnv1a` computes the 64-bit hash value of a range of bytes by
the algorithm FNV-1a, and the function object `scl::hash::fnv1a_hasher` computes the same value for
an object of the class template [`key`](key.md). The hash value can be computed both while the
program runs and while it compiles.

- Header: `#include <scl/utility/hash/fnv1a.h>`

```cpp
namespace scl::hash
{
    template <concepts::hashable_range Range>
    [[nodiscard]] constexpr std::uint64_t fnv1a(Range && range, std::uint64_t h = 14695981039346656037ull)
        noexcept(/* see below */);

    struct fnv1a_hasher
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
| Initial value | `14695981039346656037`, the offset basis of FNV-1a |
| Step for each byte | `h ^= byte`, then `h *= 1099511628211` |
| Exceptions | none where traversing the range throws none |

The range has to satisfy the concept [`hashable_range`](concepts.md#range), so only a range of
one-byte elements is taken by the function, and a bounded array is refused. The hash value depends
only on the bytes of the range, so the same characters passed as the view `"start"sv`, as an object
of the type `std::string` or as an object of the type `std::span` have one hash value.

<!-- snippet: example/hash/fnv1a/hash_fnv1a_example.cpp hash -->
```cpp
constexpr std::uint64_t start_id = scl::hash::fnv1a("start"sv);

static bool is_start(std::string const & command) { return scl::hash::fnv1a(command) == start_id; }
```

## Continuing a value

No final step is performed, so the hash value of one range can be passed as the initial value of the
call for the next range. Two ranges hashed one after the other in this way have the hash value of
the two joined, and for an empty range the initial value is returned unchanged.

<!-- snippet: example/hash/fnv1a/hash_fnv1a_example.cpp chain -->
```cpp
static_assert(scl::hash::fnv1a("bar"sv, scl::hash::fnv1a("foo"sv)) == scl::hash::fnv1a("foobar"sv));
static_assert(scl::hash::fnv1a(""sv) == 14695981039346656037ull);
```

## Hasher

The call operator of the function object `fnv1a_hasher` returns the result of the call
`fnv1a(range)` with the default initial value, and throws no exception where that call throws none.
The type `fnv1a_hasher` satisfies the concept [`byte_hasher`](key.md#hasher), so it can be passed as
the template argument of the class template `key`.

<!-- snippet: example/hash/fnv1a/hash_fnv1a_example.cpp hasher -->
```cpp
constexpr scl::hash::key<scl::hash::fnv1a_hasher> start_key{"start"sv};

static_assert(scl::hash::fnv1a_hasher{}("start"sv) == scl::hash::fnv1a("start"sv));
static_assert(start_key.value == scl::hash::fnv1a("start"sv));
```

## Examples

- [`example/hash/fnv1a`](../../../../example/hash/fnv1a/hash_fnv1a_example.cpp)

---

Previous: [djb2a hash function](djb2.md) |
Next: [Jenkins one-at-a-time hash function](jenkins_one_at_a_time.md) |
[Back to the group](index.md) | [Back to the main page](../Main.md)
