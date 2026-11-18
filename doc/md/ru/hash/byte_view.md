# Представление байтов многобайтовых элементов

Шаблон функции `scl::hash::byte_view` возвращает представление, в котором выдаются байты элементов
диапазона целых чисел или перечислений. Хеш-функцией группы принимается только диапазон однобайтовых
элементов, поэтому диапазон элементов типа `char16_t`, `std::uint32_t` или перечисления передаётся
ей через это представление. Байты каждого элемента выдаются начиная с младшего независимо от порядка
байтов платформы, поэтому для одних и тех же входных данных получается одно хеш-значение на любой
платформе.

- Заголовок: `#include <scl/utility/hash/byte_view.h>`

```cpp
namespace scl::hash
{
    template <std::ranges::viewable_range Range>
    [[nodiscard]] constexpr auto byte_view(Range && range) noexcept(/* see below */)
        requires(!scl::concepts::bounded_array<std::remove_cvref_t<Range>>)
            && (concepts::integer_element<std::ranges::range_value_t<Range>>);
}
```

## Байты

Элементы диапазона должны удовлетворять концепту [`integer_element`](concepts.md#элемент), а сам
диапазон не должен быть массивом с известной границей. Причина второго требования та же, что и у
концепта `hashable_range`, и изложена на странице [Концепты входных данных
хеш-функции](concepts.md#диапазон).

Из каждого элемента в представлении получается `sizeof(element)` байтов. Например, из текста
`u"start"` получается десять байтов, а из текста `"start"` пять, поэтому это разные входные данные с
разными хеш-значениями. Символы U+0100 и U+0200 различаются только старшим байтом, а в представлении
выдаётся и этот байт, поэтому хеш-значения этих символов тоже различаются.

<!-- snippet: example/hash/byte_view/hash_byte_view_example.cpp wide -->
```cpp
constexpr std::uint64_t wide_start = scl::hash::fnv1a(scl::hash::byte_view(u"start"sv));

static_assert(wide_start != scl::hash::fnv1a("start"sv));
static_assert(
    scl::hash::fnv1a(scl::hash::byte_view(u"\u0100"sv)) !=
    scl::hash::fnv1a(scl::hash::byte_view(u"\u0200"sv)));
```

Порядок байтов не зависит от платформы. Например, из числа `0x04030201` типа `std::uint32_t` на
любой платформе получаются байты `0x01`, `0x02`, `0x03` и `0x04` именно в этом порядке.

<!-- snippet: example/hash/byte_view/hash_byte_view_example.cpp order -->
```cpp
constexpr std::uint32_t numbers[]{0x04030201U};

static_assert(
    scl::hash::fnv1a(scl::hash::byte_view(std::span{numbers})) == scl::hash::fnv1a("\x01\x02\x03\x04"sv));
```

Однобайтовый элемент выдаётся представлением без изменений, поэтому для текста `"start"` получается
одно хеш-значение и через представление, и без него.

<!-- snippet: example/hash/byte_view/hash_byte_view_example.cpp narrow -->
```cpp
static_assert(scl::hash::fnv1a(scl::hash::byte_view("start"sv)) == scl::hash::fnv1a("start"sv));
```

## Представление

- **Тип элемента.** Элементы представления имеют тип `std::uint8_t`.
- **Чтение.** Элемент источника читается, когда до него доходит итератор представления, а не
  заранее.
- **Время жизни источника.** Представление именованного контейнера ссылается на этот контейнер,
  поэтому контейнер должен существовать дольше представления. Именованное представление копируется
  в результат, а временный контейнер перемещается в него.
- **Категория диапазона.** Представление является прямым диапазоном, если источник является прямым
  диапазоном, и входным диапазоном в остальных случаях. От источника не требуется ни произвольного
  доступа, ни известного размера, поэтому принимаются, например, контейнеры `std::list`
  и `std::forward_list` и фильтрующее представление.
- **Размер.** Размер представления известен, если известен размер источника.
- **Константность.** Представление можно обходить по константной ссылке, если так можно обходить
  источник.
- **Исключения при создании.** Функция `byte_view` не выбрасывает исключений, если их не выбрасывают
  вызов `std::views::all(std::forward<Range>(range))` и перемещение его результата.

Через представление строится и объект шаблона класса [`key`](key.md), поэтому ветвь оператора
`switch` может выбираться по строке из широких символов.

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

## Примеры

- [`example/hash/byte_view`](../../../../example/hash/byte_view/hash_byte_view_example.cpp)

---

Назад: [Концепты входных данных хеш-функции](concepts.md) | Далее: [Хеш-функция djb2a](djb2.md) |
[К группе](index.md) | [К главной странице](../Main.md)
