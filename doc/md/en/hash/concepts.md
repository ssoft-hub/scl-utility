# Concepts of the input of a hash function

The elements and ranges taken by a hash function of the group are defined by the concepts of the
input. Each element of a range is read by a hash function as one byte, so only elements that are one
byte wide are taken. The range taken by every hash function of the group is constrained by the
concept `hashable_range`, so the same input is taken by a function template of the caller's own
constrained by the same concept.

- Header: `#include <scl/utility/hash/concepts.h>`

```cpp
namespace scl::hash::concepts
{
    template <typename Type>
    concept byte_element = sizeof(Type) == 1
        && scl::concepts::trivially_copyable<Type>
        && !scl::concepts::empty<Type>;

    template <typename Type>
    concept integer_element = std::integral<Type> || scl::concepts::enum_type<Type>;

    template <typename Range>
    concept hashable_range = std::ranges::range<Range>
        && !scl::concepts::bounded_array<std::remove_cvref_t<Range>>
        && byte_element<std::ranges::range_value_t<Range>>;
}
```

## Element

- **Byte element.** A type satisfies the concept `byte_element` when it is one byte wide, trivially
  copyable and not an empty class. For example, the types `char`, `unsigned char` and `std::byte`
  satisfy the concept, and the types `char16_t`, `int` and an empty class do not. An element wider
  than one byte is refused rather than read by its low byte, because two elements that differ only
  in their high bytes would otherwise have one hash value. An empty class is refused too, because no
  value is held in its single byte.
- **Integer element.** A type satisfies the concept `integer_element` when it is an integer type or
  an enumeration. A range of such elements reaches a hash function through the view
  [`byte_view`](byte_view.md), in which every byte of every element is yielded. A floating-point
  type does not satisfy the concept, because equal values of that type may be stored as different
  bytes, for example the values `0.0` and `-0.0`.
- **Width across platforms.** The width of the types `wchar_t`, `int`, `long` and `std::size_t`
  depends on the platform, so the hash values of ranges of such elements agree only between
  platforms that give these types one width. The types `char16_t` and `char32_t` are 16 and 32 bits
  wide on every platform supported by the module, so a text of such elements has one hash value on
  each of these platforms.

<!-- snippet: example/hash/concepts/hash_concepts_example.cpp elements -->
```cpp
static_assert(scl::hash::concepts::byte_element<char>);
static_assert(scl::hash::concepts::byte_element<std::byte>);
static_assert(!scl::hash::concepts::byte_element<char16_t>);

static_assert(scl::hash::concepts::integer_element<char16_t>);
static_assert(!scl::hash::concepts::integer_element<double>);
```

## Range

A range satisfies the concept `hashable_range` when its elements satisfy the concept `byte_element`
and the range itself is not a bounded array. The size of the storage of such an array is given by
its type, not the length of the data held in it. For example, the array `char buffer[64]` holding
three characters has 64 elements by its type. The string literal `"hello"` has the type
`char const[6]`, and its sixth element holds the terminating zero, which the text does not contain.
The type of the literal and the type of the buffer are of one kind, so both are refused by the
concept.

The bytes of a buffer reach a hash function through the view `std::string_view{buffer, length}` or
`std::span{buffer, length}`, where the length `length` is known to the caller. The view
`std::string_view{buffer}` does not serve here, because it ends at the first zero byte, and a buffer
of bytes, unlike a text, need not hold one. Only the array itself is refused by the concept, so an
object of the type `std::array<char, 64>` and the view `std::views::all(buffer)` are taken, and all
64 elements are included in each of them.

<!-- snippet: example/hash/concepts/hash_concepts_example.cpp array -->
```cpp
static_assert(scl::hash::concepts::hashable_range<std::string_view>);
static_assert(scl::hash::concepts::hashable_range<std::span<char const>>);
static_assert(!scl::hash::concepts::hashable_range<char const (&)[6]>);

static std::uint64_t hash_of_received(char const (&buffer)[64], std::size_t const length)
{
    return scl::hash::fnv1a(std::string_view{buffer, length});
}
```

## A hash function of the caller's own

Where a function template of the caller's own is constrained by the concept `hashable_range`, the
same input is taken by it as by the hash functions of the group. For example, the same ranges are
taken by the function template `rolling` below as by the function template `fnv1a`.

<!-- snippet: example/hash/concepts/hash_concepts_example.cpp constrain -->
```cpp
template <scl::hash::concepts::hashable_range Range>
constexpr std::uint64_t rolling(Range && range)
{
    std::uint64_t value = 0;
    for (auto const element : range)
        value = (value * 31U) + static_cast<std::uint8_t>(element);
    return value;
}

static_assert(rolling(std::string_view{"ab"}) == (97U * 31U) + 98U);
```

## Examples

- [`example/hash/concepts`](../../../../example/hash/concepts/hash_concepts_example.cpp)

---

Next: [View of the bytes of multibyte elements](byte_view.md) | [Back to the group](index.md) |
[Back to the main page](../Main.md)
