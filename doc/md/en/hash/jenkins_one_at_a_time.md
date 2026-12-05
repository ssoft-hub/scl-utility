# Jenkins one-at-a-time hash function

The function template `scl::hash::jenkins_one_at_a_time` computes the 32-bit hash value of a range
of bytes by the one-at-a-time algorithm of Bob Jenkins, and the function object
`scl::hash::jenkins_one_at_a_time_hasher` computes the same value for an object of the class
template [`key`](key.md). The hash value can be computed both while the program runs and while it
compiles.

- Header: `#include <scl/utility/hash/jenkins_one_at_a_time.h>`

```cpp
namespace scl::hash
{
    template <concepts::hashable_range Range>
    [[nodiscard]] constexpr std::uint32_t jenkins_one_at_a_time(Range && range) noexcept(/* see below */);

    struct jenkins_one_at_a_time_hasher
    {
        using result_type = std::uint32_t;

        template <concepts::hashable_range Range>
        [[nodiscard]] constexpr result_type operator()(Range && range) const noexcept(/* see below */);
    };
}
```

## Hash value

| Property | Value |
|---|---|
| Width | 32 bits |
| Initial value | `0` |
| Step for each byte | `h += byte`, `h += h << 10`, `h ^= h >> 6` |
| Final step | `h += h << 3`, `h ^= h >> 11`, `h += h << 15` |
| Exceptions | none where traversing the range throws none |

Every bit of the value is mixed once more at the final step, so the value of one range cannot be
continued with the next range, and no initial value is taken by the function. The hash value of
several ranges is computed over their content written one after the other into one range. The range
has to satisfy the concept [`hashable_range`](concepts.md#range), so only a range of one-byte
elements is taken by the function, and a bounded array is refused.

<!-- snippet: example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp hash -->
```cpp
constexpr std::uint32_t start_id = scl::hash::jenkins_one_at_a_time("start"sv);

static bool is_start(std::string const & command)
{
    return scl::hash::jenkins_one_at_a_time(command) == start_id;
}
```

## Hasher

The call operator of the function object `jenkins_one_at_a_time_hasher` returns the result of the
call `jenkins_one_at_a_time(range)`, and throws no exception where that call throws none. The type
satisfies the concept [`byte_hasher`](key.md#hasher), so it can be passed as the template argument
of the class template `key`, and a value of the type `std::uint32_t` is held in a key built with
this function object.

<!-- snippet: example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp hasher -->
```cpp
constexpr scl::hash::key<scl::hash::jenkins_one_at_a_time_hasher> start_key{"start"sv};

static_assert(
    scl::hash::jenkins_one_at_a_time_hasher{}("start"sv) == scl::hash::jenkins_one_at_a_time("start"sv));
static_assert(start_key.value == scl::hash::jenkins_one_at_a_time("start"sv));
```

## Examples

- [`example/hash/jenkins_one_at_a_time`](../../../../example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp)

---

Previous: [FNV-1a hash function](fnv1a.md) | Next: [SDBM hash function](sdbm.md) |
[Back to the group](index.md) | [Back to the main page](../Main.md)
