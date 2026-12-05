# Хеш-функция djb2a

Шаблон функции `scl::hash::djb2` вычисляет 64-разрядное хеш-значение диапазона байтов по алгоритму
djb2a, а функциональный объект `scl::hash::djb2_hasher` вычисляет то же значение для объекта шаблона
класса [`key`](key.md). Хеш-значение можно вычислить и во время выполнения программы, и во время её
компиляции. Алгоритм djb2a отличается от исходного алгоритма djb2 тем, что каждый байт соединяется
со значением исключающим ИЛИ, а не сложением.

- Заголовок: `#include <scl/utility/hash/djb2.h>`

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

## Хеш-значение

| Свойство | Значение |
|---|---|
| Ширина | 64 бита |
| Начальное значение | `5381` |
| Шаг для каждого байта | `h = (h * 33) ^ byte` |
| Исключения | нет, если обход диапазона их не выбрасывает |

Диапазон должен удовлетворять концепту [`hashable_range`](concepts.md#диапазон), поэтому функцией
принимается только диапазон однобайтовых элементов, а массив с известной границей не принимается.
Хеш-значение зависит только от байтов диапазона, поэтому для одних и тех же символов, переданных
представлением `"start"sv`, объектом `std::string` или объектом `std::span`, получается одно
хеш-значение.

<!-- snippet: example/hash/djb2/hash_djb2_example.cpp hash -->
```cpp
constexpr std::uint64_t start_id = scl::hash::djb2("start"sv);

static bool is_start(std::string const & command) { return scl::hash::djb2(command) == start_id; }
```

## Продолжение значения

Завершающий шаг в функции не выполняется, поэтому хеш-значение одного диапазона можно передать
начальным значением при вызове для следующего диапазона. Для двух диапазонов, обработанных таким
образом друг за другом, получается хеш-значение их объединения, а для пустого диапазона начальное
значение остаётся без изменений.

<!-- snippet: example/hash/djb2/hash_djb2_example.cpp chain -->
```cpp
static_assert(scl::hash::djb2("bar"sv, scl::hash::djb2("foo"sv)) == scl::hash::djb2("foobar"sv));
static_assert(scl::hash::djb2(""sv) == 5381ull);
```

## Функциональный объект

Оператор вызова функционального объекта `djb2_hasher` возвращает результат вызова `djb2(range)` с
начальным значением по умолчанию и не выбрасывает исключений, если их не выбрасывает этот вызов. Тип
`djb2_hasher` удовлетворяет концепту [`byte_hasher`](key.md#функциональный-объект), поэтому может
передаваться аргументом шаблона класса `key`.

<!-- snippet: example/hash/djb2/hash_djb2_example.cpp hasher -->
```cpp
constexpr scl::hash::key<scl::hash::djb2_hasher> start_key{"start"sv};

static_assert(scl::hash::djb2_hasher{}("start"sv) == scl::hash::djb2("start"sv));
static_assert(start_key.value == scl::hash::djb2("start"sv));
```

## Примеры

- [`example/hash/djb2`](../../../../example/hash/djb2/hash_djb2_example.cpp)

---

Назад: [Представление байтов многобайтовых элементов](byte_view.md) |
Далее: [Хеш-функция FNV-1a](fnv1a.md) | [К группе](index.md) | [К главной странице](../Main.md)
