# Key built on a hash value

An object of the class template `scl::hash::key<Hasher>` holds the hash value of a range of bytes
computed by the function object `Hasher`. Such an object, called a key below, can be used as a
`case` label of a `switch` statement, as the key of an unordered container and as a template
argument. A key is built while the program runs, and while it compiles where the range is a
constant and creating the function object and calling it are constant expressions, as they are for
every function object of the group. So a `case` label or a template argument made of such a key is
computed at compile time.

- Header: `#include <scl/utility/hash/key.h>`

```cpp
namespace scl::hash
{
    namespace concepts
    {
        template <typename Hasher>
        concept byte_hasher = std::default_initializable<Hasher>
            && requires { typename Hasher::result_type; }
            && std::integral<typename Hasher::result_type>
            && requires(Hasher const & hasher, std::string_view const text) {
                   { hasher(text) } -> std::same_as<typename Hasher::result_type>;
               };
    }

    template <concepts::byte_hasher Hasher = siphash_hasher<>>
    struct key
    {
        using hasher_type = Hasher;
        using value_type = Hasher::result_type;

        value_type value{};

        template <concepts::hashable_range Range>
        explicit constexpr key(Range && range) noexcept(/* see below */)
            requires(/* see below */);

        [[nodiscard]] constexpr operator value_type() const noexcept;

        [[nodiscard]] friend constexpr auto operator<=>(key const &, key const &) noexcept = default;
    };

    template <concepts::hashable_range Range>
    key(Range &&) -> key<>;

    template <typename Hasher, typename Other>
    constexpr bool operator==(key<Hasher> const &, Other const &)
        requires(!std::convertible_to<Other const &, key<Hasher> const &>)
            && (std::convertible_to<Other const &, typename key<Hasher>::value_type>)
    = delete;

    template <typename Hasher, typename Other>
    constexpr std::strong_ordering operator<=>(key<Hasher> const &, Other const &)
        requires(!std::convertible_to<Other const &, key<Hasher> const &>)
            && (std::convertible_to<Other const &, typename key<Hasher>::value_type>)
    = delete;
}

template <typename Hasher>
struct std::hash<scl::hash::key<Hasher>>
{
    [[nodiscard]] constexpr std::size_t operator()(scl::hash::key<Hasher> const & k) const noexcept;
};
```

## Construction

In the constructor the hash value of the range is computed with the constant object `Hasher{}` and
kept in the data member `value`. A range is taken by the constructor only where it is taken by the
constant call operator of the function object and a value of the type `value_type` is returned for
it. The range has to satisfy the concept [`hashable_range`](concepts.md#range), so its elements are
one byte wide each and a bounded array is refused. Only the bytes of the range are read by the
function objects of the group, whatever the type of the range, so equal keys are built from the view
`"start"sv`, an object of the type `std::string` and an object of the type `std::array<char, 5>`
holding the same characters. The constructor throws no exception where creating the object
`Hasher{}` and calling it throw none. The template argument is deduced from a range as the default
function object, so `key{"start"sv}` is a key of the type `key<>`.

<!-- snippet: example/hash/key/hash_key_example.cpp construct -->
```cpp
constexpr scl::hash::key<> by_default{"start"sv};
constexpr scl::hash::key<scl::hash::fnv1a_hasher> by_fnv1a{"start"sv};

constexpr std::array<char, 5> held{'s', 't', 'a', 'r', 't'};
static_assert(scl::hash::key<>{held} == by_default);
static_assert(scl::hash::key{"start"sv} == by_default);
static_assert(by_fnv1a.value == scl::hash::fnv1a("start"sv));
```

The type of the hash value `value_type` depends on the function object:

| Function object | `value_type` | Page |
|---|---|---|
| `siphash_hasher<>`, the default | `std::uint64_t` | [SipHash-2-4 hash function](siphash.md) |
| `fnv1a_hasher` | `std::uint64_t` | [FNV-1a hash function](fnv1a.md) |
| `djb2_hasher` | `std::uint64_t` | [djb2a hash function](djb2.md) |
| `sdbm_hasher` | `std::uint64_t` | [SDBM hash function](sdbm.md) |
| `jenkins_one_at_a_time_hasher` | `std::uint32_t` | [Jenkins one-at-a-time hash function](jenkins_one_at_a_time.md) |

## Comparison and conversion

The operator `<=>` is defaulted, so two keys of one type compare by their hash values with the
operators `==`, `!=`, `<`, `<=`, `>` and `>=`.

A hash value has a meaning only beside the values of the same function object. A key of another
function object holds a value of another function object, and an integer has no function object at
all, so a comparison with either would mean nothing, and a key compares neither with a key of
another function object nor with a value that converts to the type of the hash value and not to the
key, such as an integer, a floating-point number or an enumerator of an unscoped enumeration. The
operators `==` and `<=>` for such an operand are deleted, so such a comparison does not compile. An
object of a derived class and an object that converts to the key compare with the key as keys. An
operand that does not convert to the type of the hash value, such as an object of the type
`std::optional<key<>>`, compares by its own operators. A comparison the caller declared for the key
type itself applies as well.

<!-- snippet: example/hash/key/hash_key_example.cpp refused -->
```cpp
template <typename Left, typename Right>
concept equality_with = requires(Left const & left, Right const & right) { left == right; };

template <typename Left, typename Right>
concept ordering_with = requires(Left const & left, Right const & right) { left < right; };

using fnv1a_key = scl::hash::key<scl::hash::fnv1a_hasher>;

static_assert(!equality_with<scl::hash::key<>, fnv1a_key>);
static_assert(!ordering_with<scl::hash::key<>, fnv1a_key>);
static_assert(!equality_with<scl::hash::key<>, std::uint64_t>);
static_assert(!ordering_with<scl::hash::key<>, std::uint64_t>);
static_assert(equality_with<fnv1a_key, fnv1a_key>);
static_assert(ordering_with<fnv1a_key, fnv1a_key>);
```

The conversion operator to the type `value_type` is implicit and returns the data member `value`.
The hash values of two keys compare as integers through their data members `value`, for example
`left.value == right.value`.

## The switch statement

A key converts to its hash value implicitly, so it can be used as the condition of a `switch`
statement. A key built from a constant is a constant expression where creating its function object
and calling it are constant expressions, so such a key can be used as a `case` label as well.

<!-- snippet: example/hash/key/hash_key_example.cpp switch -->
```cpp
static int code_of(std::string_view const command)
{
    switch (scl::hash::key<>{command})
    {
    case scl::hash::key<>{"start"sv}:
        return 1;
    case scl::hash::key<>{"stop"sv}:
        return 2;
    default:
        return 0;
    }
}
```

## Unordered containers

The specialisation `std::hash<scl::hash::key<Hasher>>` returns the hash value of a key converted to
the type `std::size_t`, so a key can be used as the key of the containers `std::unordered_map` and
`std::unordered_set`. The value is converted by the specialisation without being hashed once more,
so the buckets of a container receive the bits of the value of the function object.

<!-- snippet: example/hash/key/hash_key_example.cpp container -->
```cpp
static std::unordered_map<scl::hash::key<>, int> registry()
{
    return {
        {scl::hash::key<>{"alpha"sv}, 1},
        { scl::hash::key<>{"beta"sv}, 2}
    };
}
```

## Template argument

Every data member of a key is public and of an integer type, so a key is a structural type and can
be used as a template argument. For example, events are told apart by a string in the class template
`event` below, and the class template `handler` is specialised for single strings.

<!-- snippet: example/hash/key_nttp/hash_key_nttp_example.cpp tag -->
```cpp
template <scl::hash::key<> Tag>
struct event
{
    static constexpr scl::hash::key<> id = Tag;
};

using start_event = event<scl::hash::key<>{"start"sv}>;
using stop_event = event<scl::hash::key<>{"stop"sv}>;

static_assert(!std::is_same_v<start_event, stop_event>);
static_assert(std::is_same_v<start_event, event<scl::hash::key<>{"start"sv}>>);
```

<!-- snippet: example/hash/key_nttp/hash_key_nttp_example.cpp specialise -->
```cpp
template <scl::hash::key<> Command>
struct handler
{
    static void execute() { std::cout << "unknown\n"; }
};

template <>
struct handler<scl::hash::key<>{"start"sv}>
{
    static void execute() { std::cout << "starting\n"; }
};

template <>
struct handler<scl::hash::key<>{"stop"sv}>
{
    static void execute() { std::cout << "stopping\n"; }
};
```

## Hasher

A type satisfies the concept `byte_hasher` when an object of that type can be default-initialised,
the member type `result_type` is an integer type, and the constant call operator takes an argument
of the type `std::string_view` and returns a value of the type `result_type`. The spelling
`key<Hasher>` with a type that does not satisfy the concept does not compile. Every function object
of the group satisfies the concept, and so does a function object of the caller's own that takes
text, such as the function object `length_hasher` below. A key with such a function object is built
only from a range that its call operator takes and returns a value of the type `value_type` for. It
is built at compile time from a constant range where creating the function object and calling it are
constant expressions, as they are for `length_hasher`.

<!-- snippet: example/hash/key/hash_key_example.cpp own_hasher -->
```cpp
struct length_hasher
{
    using result_type = std::uint64_t;

    constexpr result_type operator()(std::string_view const text) const noexcept
    {
        return text.size();
    }
};

static_assert(scl::hash::concepts::byte_hasher<length_hasher>);
static_assert(scl::hash::key<length_hasher>{"start"sv}.value == 5);
```

## Default hasher

The hash values of text computed by the default function object `siphash_hasher<>` are spread
evenly. When any bit of the input is changed, about half of the bits of the value change, so the
values of texts that differ in one character, such as numbered identifiers, differ in their low bits
too. Under the functions `fnv1a`, `djb2` and `sdbm` fewer bits of the value change when one bit of
the input is changed, and the low bits of the values of numbered identifiers are also spread
unevenly under the functions `djb2` and `sdbm`. The function `jenkins_one_at_a_time` returns only 32
bits, and besides, numbered identifiers have equal values with it far more often than that width
explains.

A call of the function `siphash` for a text of up to 8 bytes costs several times as much as a call
of the functions `fnv1a`, `djb2` and `sdbm`. So where short text is hashed while the program runs
and speed matters more than an even spread, another function object should be named, such as
`key<fnv1a_hasher>`.

## Equal hash values

Two different texts can have one hash value, and then their keys are equal. Control in a `switch`
statement is passed to a `case` label for every text with the hash value of that label, even where
the label was written for another text. A `switch` statement with two `case` labels of one value
does not compile, because the values of the labels must not repeat. Two keys with one hash value are
one template argument, whatever bytes they were built from.

## Examples

- [`example/hash/key`](../../../../example/hash/key/hash_key_example.cpp)
- [`example/hash/key_nttp`](../../../../example/hash/key_nttp/hash_key_nttp_example.cpp)
- [`example/quick_start/hash`](../../../../example/quick_start/hash/quick_start_hash_example.cpp)

---

Previous: [SipHash-2-4 hash function](siphash.md) | Next: [Hash Benchmarks](benchmark.md) |
[Back to the group](index.md) | [Back to the main page](../Main.md)
