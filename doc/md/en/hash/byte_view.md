# View of the bytes of multibyte elements

The function template `scl::hash::byte_view` returns a view in which the bytes of the elements of a
range of integers or enumerations are yielded. Only a range of one-byte elements is taken by a hash
function of the group, so a range of elements of the type `char16_t`, `std::uint32_t` or an
enumeration is passed to it through this view. The bytes of each element are yielded from the least
significant one, whatever byte order the platform uses, so one input has one hash value on every
platform.

- Header: `#include <scl/utility/hash/byte_view.h>`

```cpp
namespace scl::hash
{
    template <std::ranges::viewable_range Range>
    [[nodiscard]] constexpr auto byte_view(Range && range) noexcept(/* see below */)
        requires(!scl::concepts::bounded_array<std::remove_cvref_t<Range>>)
            && (concepts::integer_element<std::ranges::range_value_t<Range>>);
}
```

## Bytes

The elements of the range have to satisfy the concept [`integer_element`](concepts.md#element), and
the range itself must not be a bounded array. The reason for the second requirement is the one of
the concept `hashable_range`, given on the page [Concepts of the input of a hash
function](concepts.md#range).

Each element is turned into `sizeof(element)` bytes in the view. For example, the text `u"start"` is
turned into ten bytes and the text `"start"` into five, so the two are different inputs with
different hash values. The characters U+0100 and U+0200 differ only in their high byte, and that
byte is yielded by the view too, so the hash values of these characters differ as well.

<!-- snippet: example/hash/byte_view/hash_byte_view_example.cpp wide -->
```cpp
constexpr std::uint64_t wide_start = scl::hash::fnv1a(scl::hash::byte_view(u"start"sv));

static_assert(wide_start != scl::hash::fnv1a("start"sv));
static_assert(
    scl::hash::fnv1a(scl::hash::byte_view(u"\u0100"sv)) !=
    scl::hash::fnv1a(scl::hash::byte_view(u"\u0200"sv)));
```

The order of the bytes does not depend on the platform. For example, the number `0x04030201` of the
type `std::uint32_t` is turned into the bytes `0x01`, `0x02`, `0x03` and `0x04` in this very order
on every platform.

<!-- snippet: example/hash/byte_view/hash_byte_view_example.cpp order -->
```cpp
constexpr std::uint32_t numbers[]{0x04030201U};

static_assert(
    scl::hash::fnv1a(scl::hash::byte_view(std::span{numbers})) == scl::hash::fnv1a("\x01\x02\x03\x04"sv));
```

A one-byte element is yielded by the view unchanged, so the text `"start"` has one hash value both
through the view and without it.

<!-- snippet: example/hash/byte_view/hash_byte_view_example.cpp narrow -->
```cpp
static_assert(scl::hash::fnv1a(scl::hash::byte_view("start"sv)) == scl::hash::fnv1a("start"sv));
```

## The view

- **Element type.** The elements of the view are of the type `std::uint8_t`.
- **Reading.** An element of the source is read when the iterator of the view reaches it, rather
  than in advance.
- **Lifetime of the source.** The view of a named container refers to that container, so the
  container has to outlive the view. A named view is copied into the result, and a temporary
  container is moved into it.
- **Range category.** The view is a forward range where the source is a forward range, and an input
  range otherwise. Neither random access nor a known size is required of the source, so, for
  example, the containers `std::list` and `std::forward_list` and a filtered view are taken.
- **Size.** The size of the view is known where the size of the source is known.
- **Constness.** The view can be traversed through a constant reference where the source can.
- **Exceptions while traversing.** Traversing the view throws no exception where traversing the
  source throws none, so a hash function over such a view throws none either.
- **Exceptions on creation.** The function `byte_view` throws no exception where the call
  `std::views::all(std::forward<Range>(range))` and moving its result throw none.

An object of the class template [`key`](key.md) is built through the view as well, so a branch of a
`switch` statement can be selected by a string of wide characters.

<!-- snippet: example/hash/byte_view/hash_byte_view_example.cpp switch -->
```cpp
static int code_of(std::u16string_view const command)
{
    switch (scl::hash::key<>{scl::hash::byte_view(command)})
    {
    case scl::hash::key<>{scl::hash::byte_view(u"start"sv)}:
        return 1;
    case scl::hash::key<>{scl::hash::byte_view(u"stop"sv)}:
        return 2;
    default:
        return 0;
    }
}
```

## Examples

- [`example/hash/byte_view`](../../../../example/hash/byte_view/hash_byte_view_example.cpp)

---

Previous: [Concepts of the input of a hash function](concepts.md) |
Next: [djb2a hash function](djb2.md) | [Back to the group](index.md) |
[Back to the main page](../Main.md)
