# Hash

The functions of the group compute hash values of ranges of bytes both while the program runs and
while it compiles. Several functions are implementations of known non-cryptographic algorithms, and
the function `siphash` is an implementation of SipHash-2-4 under a secret key. An object of the
class template `scl::hash::key` keeps a hash value in a type of its own and can be used as a `case`
label of a `switch` statement, as the key of an unordered container and as a template argument. So a
branch of a program can be selected by a string through an integer computed at compile time.

Each element of a range is read by a hash function as one byte. So a range of wider elements is
passed to it through the view `scl::hash::byte_view`, in which every byte of every element is
yielded in one order on every platform. A bounded array is refused, because the size of its storage
is given by its type, not the length of the data held in it.

Every entity of the group is declared in the namespace `scl::hash`, and every concept in the
namespace `scl::hash::concepts`. The exception is the specialisation
`std::hash<scl::hash::key<Hasher>>`, declared in the namespace `std`. The group is not a
cryptographic library, and data is not protected from being read by any function of the group.

- Header: `#include <scl/utility/hash.h>`

| Header | Page | Declares |
|---|---|---|
| `<scl/utility/hash/concepts.h>` | [Concepts of the input of a hash function](concepts.md) | `concepts::byte_element`, `concepts::integer_element`, `concepts::hashable_range` |
| `<scl/utility/hash/byte_view.h>` | [View of the bytes of multibyte elements](byte_view.md) | `byte_view` |
| `<scl/utility/hash/djb2.h>` | [djb2a hash function](djb2.md) | `djb2`, `djb2_hasher` |
| `<scl/utility/hash/fnv1a.h>` | [FNV-1a hash function](fnv1a.md) | `fnv1a`, `fnv1a_hasher` |
| `<scl/utility/hash/jenkins_one_at_a_time.h>` | [Jenkins one-at-a-time hash function](jenkins_one_at_a_time.md) | `jenkins_one_at_a_time`, `jenkins_one_at_a_time_hasher` |
| `<scl/utility/hash/sdbm.h>` | [SDBM hash function](sdbm.md) | `sdbm`, `sdbm_hasher` |
| `<scl/utility/hash/siphash.h>` | [SipHash-2-4 hash function](siphash.md) | `siphash`, `siphash_key`, `siphash_default_key`, `siphash_hasher` |
| `<scl/utility/hash/key.h>` | [Key built on a hash value](key.md) | `key`, `concepts::byte_hasher`, `std::hash<key<Hasher>>` |

## Algorithms compared

| Function | Width | Key | Continues a previous value |
|---|---|---|---|
| `siphash` | 64 bits | 128 bits | no |
| `fnv1a` | 64 bits | none | yes |
| `djb2` | 64 bits | none | yes |
| `sdbm` | 64 bits | none | yes |
| `jenkins_one_at_a_time` | 32 bits | none | no |

Where a hashing algorithm is known and no key is used in it, many inputs with one hash value can be
chosen to slow a hash table down. For SipHash-2-4 such inputs cannot be chosen without knowing the
key, where the key is drawn at random while the program runs and kept secret. The secret key is
passed to the function object `siphash_hasher` as a template argument, which is known at compile
time, so a key drawn while the program runs is passed straight to the function `siphash`. The hash
value of an object of the type `scl::hash::key<>` is computed under the key `siphash_default_key`,
which is known to everyone, so no such protection is given by that object.

## Values across versions

The hash value of every function of the group for the same arguments, that is the bytes, the secret
key and the initial value, is part of the contract of the function and changes neither from one
version of the module to another nor from one platform to another. So a hash value stored on disk or
sent over a network keeps its meaning. An object of the class template `key` with a function object
of the group holds the value of that function object, so its value does not change either. In the
specialisation `std::hash<scl::hash::key<Hasher>>` the value is converted to the type `std::size_t`,
whose width depends on the platform, so this promise does not cover its result.

## Value during compilation

The hash value of a text known at compile time, such as `"start"sv`, is computed at compile time
wherever a constant is required, such as in the initialiser of a `constexpr` variable, in a `case`
label and in a template argument. Outside a constant context a hash value is computed at compile
time only where the compiler folds that computation. Whether it does depends on the compiler, on the
hash function and on whether the hash value is computed by a call of the function or by building a
key. In an optimised release build of MSVC every such hash value is computed at run time, so a value
required at compile time should be computed in a constant context.

## Documentation of the group

### Concepts

- [Concepts of the input of a hash function](concepts.md) - the element and the range a hash
  function takes

### Function templates

- [View of the bytes of multibyte elements](byte_view.md) - a range of integers viewed as bytes, the
  least significant first
- [djb2a hash function](djb2.md) - the djb2a hash of 64 bits
- [FNV-1a hash function](fnv1a.md) - the FNV-1a hash of 64 bits
- [Jenkins one-at-a-time hash function](jenkins_one_at_a_time.md) - the Jenkins one-at-a-time hash
  of 32 bits
- [SDBM hash function](sdbm.md) - the SDBM hash of 64 bits
- [SipHash-2-4 hash function](siphash.md) - the keyed SipHash-2-4 hash of 64 bits

### Class templates

- [Key built on a hash value](key.md) - a hash value as a case label, a container key and a template
  argument

### Benchmarks

- [Hash Benchmarks](benchmark.md) - the cost of a call, the choice of each algorithm and the size of
  the code

### Examples

- [`example/hash/byte_view`](../../../../example/hash/byte_view/hash_byte_view_example.cpp)
- [`example/hash/concepts`](../../../../example/hash/concepts/hash_concepts_example.cpp)
- [`example/hash/djb2`](../../../../example/hash/djb2/hash_djb2_example.cpp)
- [`example/hash/fnv1a`](../../../../example/hash/fnv1a/hash_fnv1a_example.cpp)
- [`example/hash/jenkins_one_at_a_time`](../../../../example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp)
- [`example/hash/key`](../../../../example/hash/key/hash_key_example.cpp)
- [`example/hash/key_nttp`](../../../../example/hash/key_nttp/hash_key_nttp_example.cpp)
- [`example/hash/sdbm`](../../../../example/hash/sdbm/hash_sdbm_example.cpp)
- [`example/hash/siphash`](../../../../example/hash/siphash/hash_siphash_example.cpp)
- [`example/quick_start/hash`](../../../../example/quick_start/hash/quick_start_hash_example.cpp)

---

Next: [Concepts of the input of a hash function](concepts.md) | [Back to the main page](../Main.md)
