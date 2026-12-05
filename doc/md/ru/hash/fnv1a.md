# Хеш-функция FNV-1a

Шаблон функции `scl::hash::fnv1a` вычисляет 64-разрядное хеш-значение диапазона байтов по алгоритму
FNV-1a, а функциональный объект `scl::hash::fnv1a_hasher` вычисляет то же значение для объекта
шаблона класса [`key`](key.md). Хеш-значение можно вычислить и во время выполнения программы, и во
время её компиляции.

- Заголовок: `#include <scl/utility/hash/fnv1a.h>`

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

## Хеш-значение

| Свойство | Значение |
|---|---|
| Ширина | 64 бита |
| Начальное значение | `14695981039346656037`, начальное смещение FNV-1a |
| Шаг для каждого байта | `h ^= byte`, затем `h *= 1099511628211` |
| Исключения | нет, если обход диапазона их не выбрасывает |

Диапазон должен удовлетворять концепту [`hashable_range`](concepts.md#диапазон), поэтому функцией
принимается только диапазон однобайтовых элементов, а массив с известной границей не принимается.
Хеш-значение зависит только от байтов диапазона, поэтому для одних и тех же символов, переданных
представлением `"start"sv`, объектом `std::string` или объектом `std::span`, получается одно
хеш-значение.

<!-- snippet: example/hash/fnv1a/hash_fnv1a_example.cpp hash -->
```cpp
constexpr std::uint64_t start_id = scl::hash::fnv1a("start"sv);

static bool is_start(std::string const & command) { return scl::hash::fnv1a(command) == start_id; }
```

## Продолжение значения

Завершающий шаг в функции не выполняется, поэтому хеш-значение одного диапазона можно передать
начальным значением при вызове для следующего диапазона. Для двух диапазонов, обработанных таким
образом друг за другом, получается хеш-значение их объединения, а для пустого диапазона начальное
значение остаётся без изменений.

<!-- snippet: example/hash/fnv1a/hash_fnv1a_example.cpp chain -->
```cpp
static_assert(scl::hash::fnv1a("bar"sv, scl::hash::fnv1a("foo"sv)) == scl::hash::fnv1a("foobar"sv));
static_assert(scl::hash::fnv1a(""sv) == 14695981039346656037ull);
```

## Функциональный объект

Оператор вызова функционального объекта `fnv1a_hasher` возвращает результат вызова `fnv1a(range)` с
начальным значением по умолчанию и не выбрасывает исключений, если их не выбрасывает этот вызов. Тип
`fnv1a_hasher` удовлетворяет концепту [`byte_hasher`](key.md#функциональный-объект), поэтому может
передаваться аргументом шаблона класса `key`.

<!-- snippet: example/hash/fnv1a/hash_fnv1a_example.cpp hasher -->
```cpp
constexpr scl::hash::key<scl::hash::fnv1a_hasher> start_key{"start"sv};

static_assert(scl::hash::fnv1a_hasher{}("start"sv) == scl::hash::fnv1a("start"sv));
static_assert(start_key.value == scl::hash::fnv1a("start"sv));
```

## Примеры

- [`example/hash/fnv1a`](../../../../example/hash/fnv1a/hash_fnv1a_example.cpp)

---

Назад: [Хеш-функция djb2a](djb2.md) |
Далее: [Хеш-функция Jenkins one-at-a-time](jenkins_one_at_a_time.md) | [К группе](index.md) |
[К главной странице](../Main.md)
