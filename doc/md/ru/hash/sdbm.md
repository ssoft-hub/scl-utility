# Хеш-функция SDBM

Шаблон функции `scl::hash::sdbm` вычисляет 64-разрядное хеш-значение диапазона байтов по алгоритму
SDBM, а функциональный объект `scl::hash::sdbm_hasher` вычисляет то же значение для объекта шаблона
класса [`key`](key.md). Хеш-значение можно вычислить и во время выполнения программы, и во время её
компиляции.

- Заголовок: `#include <scl/utility/hash/sdbm.h>`

```cpp
namespace scl::hash
{
    template <concepts::hashable_range Range>
    [[nodiscard]] constexpr std::uint64_t sdbm(Range && range, std::uint64_t h = 0ull)
        noexcept(/* see below */);

    struct sdbm_hasher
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
| Начальное значение | `0` |
| Шаг для каждого байта | `h = byte + (h << 6) + (h << 16) - h` |
| Исключения | нет, если обход диапазона их не выбрасывает |

Диапазон должен удовлетворять концепту [`hashable_range`](concepts.md#диапазон), поэтому функцией
принимается только диапазон однобайтовых элементов, а массив с известной границей не принимается.
Хеш-значение зависит только от байтов диапазона, поэтому для одних и тех же символов, переданных
представлением `"start"sv`, объектом `std::string` или объектом `std::span`, получается одно
хеш-значение.

<!-- snippet: example/hash/sdbm/hash_sdbm_example.cpp hash -->
```cpp
constexpr std::uint64_t start_id = scl::hash::sdbm("start"sv);

static bool is_start(std::string const & command) { return scl::hash::sdbm(command) == start_id; }
```

## Продолжение значения

Завершающий шаг в функции не выполняется, поэтому хеш-значение одного диапазона можно передать
начальным значением при вызове для следующего диапазона. Для двух диапазонов, обработанных таким
образом друг за другом, получается хеш-значение их объединения, а для пустого диапазона начальное
значение остаётся без изменений.

<!-- snippet: example/hash/sdbm/hash_sdbm_example.cpp chain -->
```cpp
static_assert(scl::hash::sdbm("bar"sv, scl::hash::sdbm("foo"sv)) == scl::hash::sdbm("foobar"sv));
static_assert(scl::hash::sdbm(""sv) == 0ull);
```

## Функциональный объект

Оператор вызова функционального объекта `sdbm_hasher` возвращает результат вызова `sdbm(range)` с
начальным значением по умолчанию и не выбрасывает исключений, если их не выбрасывает этот вызов. Тип
`sdbm_hasher` удовлетворяет концепту [`byte_hasher`](key.md#функциональный-объект), поэтому может
передаваться аргументом шаблона класса `key`.

<!-- snippet: example/hash/sdbm/hash_sdbm_example.cpp hasher -->
```cpp
constexpr scl::hash::key<scl::hash::sdbm_hasher> start_key{"start"sv};

static_assert(scl::hash::sdbm_hasher{}("start"sv) == scl::hash::sdbm("start"sv));
static_assert(start_key.value == scl::hash::sdbm("start"sv));
```

## Примеры

- [`example/hash/sdbm`](../../../../example/hash/sdbm/hash_sdbm_example.cpp)

---

Назад: [Хеш-функция Jenkins one-at-a-time](jenkins_one_at_a_time.md) |
Далее: [Хеш-функция SipHash-2-4](siphash.md) | [К группе](index.md) |
[К главной странице](../Main.md)
