# SipHash-2-4 hash function

The function template `scl::hash::siphash` computes the 64-bit hash value of a range of bytes by
the algorithm SipHash-2-4 under a secret 128-bit key, and the function object template
`scl::hash::siphash_hasher` computes the same value for an object of the class template
[`key`](key.md) under a secret key given as its template argument. The hash value can be computed
both while the program runs and while it compiles.

- Header: `#include <scl/utility/hash/siphash.h>`

```cpp
namespace scl::hash
{
    struct siphash_key
    {
        std::uint64_t k0{};
        std::uint64_t k1{};
    };

    inline constexpr siphash_key siphash_default_key{
        .k0 = 0x0706050403020100ull,
        .k1 = 0x0f0e0d0c0b0a0908ull};

    template <concepts::hashable_range Range>
    [[nodiscard]] constexpr std::uint64_t siphash(Range && range, siphash_key key = siphash_default_key)
        noexcept(/* see below */);

    template <siphash_key Key = siphash_default_key>
    struct siphash_hasher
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
| Key | 128 bits, the low half in the data member `k0` and the high half in the data member `k1` |
| Blocks | 8 bytes each, the first byte of a block becoming the low byte of a 64-bit integer |
| Rounds | 2 rounds for each block and 4 final rounds |
| Exceptions | none where traversing the range throws none |

The last block carries the length of the input modulo 256 in its high byte, and four final rounds
follow it, so the hash value of one range cannot be continued with the next range. The range has to
satisfy the concept [`hashable_range`](concepts.md#range), so only a range of one-byte elements is
taken by the function, and a bounded array is refused. The hash value depends on the key, so one
text has different hash values under the default key and under another key.

<!-- snippet: example/hash/siphash/hash_siphash_example.cpp fixed -->
```cpp
constexpr scl::hash::siphash_key fixed_key{.k0 = 0x0123456789abcdefULL, .k1 = 0xfedcba9876543210ULL};

constexpr std::uint64_t by_default = scl::hash::siphash("start"sv);
constexpr std::uint64_t by_fixed = scl::hash::siphash("start"sv, fixed_key);

static_assert(by_default != by_fixed);
```

## Key

How well a hash table is protected from chosen input depends on the key chosen:

- **Default key.** The constant `siphash_default_key` holds the key of the test vectors of SipHash,
  that is the bytes `0x00` to `0x0f` in order. This key is known to everyone, so a hash table is not
  protected from chosen input under it.
- **Fixed key of the program.** A key written in the program as a constant is suited to identifiers
  computed at compile time and to the `case` labels.
- **Random key.** Where the key is drawn at random while the program runs and kept secret, input
  that falls into one bucket of a hash table cannot be chosen without knowing the key. Such a key
  is not known at compile time, so it is passed as an argument of the function `siphash` rather
  than as a template argument of `siphash_hasher`.

<!-- snippet: example/hash/siphash/hash_siphash_example.cpp random -->
```cpp
static scl::hash::siphash_key random_key()
{
    std::random_device device;
    std::uniform_int_distribution<std::uint64_t> distribution;
    return {.k0 = distribution(device), .k1 = distribution(device)};
}

static std::uint64_t bucket_of(
    std::string const & text, scl::hash::siphash_key const key, std::uint64_t const buckets)
{
    return scl::hash::siphash(text, key) % buckets;
}
```

## Hasher

The call operator of the function object `siphash_hasher<Key>` returns the result of the call
`siphash(range, Key)`, and throws no exception where that call throws none. The secret key is
a template argument, so function objects with different keys have different types, and so do the
objects of the class template `key` built with them. The type satisfies the concept
[`byte_hasher`](key.md#hasher), and the type `siphash_hasher<>` is the default function object of
the class template `key`.

<!-- snippet: example/hash/siphash/hash_siphash_example.cpp hasher -->
```cpp
constexpr scl::hash::siphash_key program_key{.k0 = 0x1122334455667788ULL, .k1 = 0x99aabbccddeeff00ULL};

using default_hasher = scl::hash::siphash_hasher<>;
using program_hasher = scl::hash::siphash_hasher<program_key>;

static_assert(!std::is_same_v<default_hasher, program_hasher>);
static_assert(program_hasher{}("start"sv) == scl::hash::siphash("start"sv, program_key));
```

## Examples

- [`example/hash/siphash`](../../../../example/hash/siphash/hash_siphash_example.cpp)

---

Previous: [SDBM hash function](sdbm.md) | Next: [Key built on a hash value](key.md) |
[Back to the group](index.md) | [Back to the main page](../Main.md)
