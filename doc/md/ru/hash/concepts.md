# Концепты входных данных хеш-функции

Концептами входных данных определяется, какие элементы и диапазоны принимаются хеш-функцией группы.
Каждый элемент диапазона читается хеш-функцией как один байт, поэтому принимаются только элементы,
которые занимают один байт. Диапазон, который принимается каждой хеш-функцией группы, ограничен
концептом `hashable_range`, поэтому шаблоном функции вызывающего кода, ограниченным тем же
концептом, принимаются те же входные данные.

- Заголовок: `#include <scl/utility/hash/concepts.h>`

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

## Элемент

- **Байтовый элемент.** Тип удовлетворяет концепту `byte_element`, если он занимает один байт,
  тривиально копируется и не является пустым классом. Например, концепту удовлетворяют типы `char`,
  `unsigned char` и `std::byte`, а типы `char16_t`, `int` и пустой класс не удовлетворяют. Элемент
  шире одного байта отвергается, а не читается по младшему байту, так как иначе для двух элементов,
  которые различаются только старшими байтами, получалось бы одно хеш-значение. Пустой класс тоже
  отвергается, так как в его единственном байте не хранится значение.
- **Целочисленный элемент.** Тип удовлетворяет концепту `integer_element`, если он является целым
  типом или перечислением. Диапазон таких элементов передаётся хеш-функции через представление
  [`byte_view`](byte_view.md), в котором выдаётся каждый байт каждого элемента. Тип с плавающей
  точкой не удовлетворяет концепту, так как равные значения этого типа могут храниться разными
  байтами, например значения `0.0` и `-0.0`.
- **Ширина на разных платформах.** Ширина типов `wchar_t`, `int`, `long` и `std::size_t` зависит от
  платформы, поэтому хеш-значения диапазонов таких элементов совпадают только на платформах с
  одинаковой шириной этих типов. Типы `char16_t` и `char32_t` занимают 16 и 32 бита на всех
  платформах, которые поддерживаются модулем, поэтому для текста из таких элементов получается одно
  хеш-значение на каждой из этих платформ.

<!-- snippet: example/hash/concepts/hash_concepts_example.cpp elements -->
```cpp
static_assert(scl::hash::concepts::byte_element<char>);
static_assert(scl::hash::concepts::byte_element<std::byte>);
static_assert(!scl::hash::concepts::byte_element<char16_t>);

static_assert(scl::hash::concepts::integer_element<char16_t>);
static_assert(!scl::hash::concepts::integer_element<double>);
```

## Диапазон

Диапазон удовлетворяет концепту `hashable_range`, если его элементы удовлетворяют концепту
`byte_element` и сам диапазон не является массивом с известной границей. Типом такого массива
задаётся размер хранилища, а не длина данных, которые в нём лежат. Например, массив
`char buffer[64]`, в который записаны три символа, по своему типу содержит 64 элемента. Строковый
литерал `"hello"` имеет тип `char const[6]`, и его шестой элемент содержит завершающий нулевой
символ, которого в тексте нет. Тип литерала и тип буфера относятся к одному виду, поэтому оба типа
отвергаются концептом.

Байты буфера передаются хеш-функции представлением `std::string_view{buffer, length}` или
`std::span{buffer, length}`, где длина `length` известна вызывающему коду. Представление
`std::string_view{buffer}` для этого не подходит, так как оно заканчивается на первом нулевом байте,
а в буфере байтов, в отличие от текста, такого байта может не быть. Концептом отвергается только сам
массив, поэтому объект типа `std::array<char, 64>` и представление `std::views::all(buffer)`
принимаются, и в каждый из них входят все 64 элемента.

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

## Собственная хеш-функция

Если шаблон функции вызывающего кода ограничен концептом `hashable_range`, то этим шаблоном
принимаются те же входные данные, что и хеш-функциями группы. Например, шаблоном функции `rolling`
ниже принимаются те же диапазоны, что и шаблоном функции `fnv1a`.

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

## Примеры

- [`example/hash/concepts`](../../../../example/hash/concepts/hash_concepts_example.cpp)

---

Далее: [Представление байтов многобайтовых элементов](byte_view.md) | [К группе](index.md) |
[К главной странице](../Main.md)
