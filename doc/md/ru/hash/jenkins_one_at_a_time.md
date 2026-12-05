# Хеш-функция Jenkins one-at-a-time

Шаблон функции `scl::hash::jenkins_one_at_a_time` вычисляет 32-разрядное хеш-значение диапазона
байтов по алгоритму one-at-a-time Боба Дженкинса, а функциональный объект
`scl::hash::jenkins_one_at_a_time_hasher` вычисляет то же значение для объекта шаблона класса
[`key`](key.md). Хеш-значение можно вычислить и во время выполнения программы, и во время её
компиляции.

- Заголовок: `#include <scl/utility/hash/jenkins_one_at_a_time.h>`

```cpp
namespace scl::hash
{
    template <concepts::hashable_range Range>
    [[nodiscard]] constexpr std::uint32_t jenkins_one_at_a_time(Range && range) noexcept(/* see below */);

    struct jenkins_one_at_a_time_hasher
    {
        using result_type = std::uint32_t;

        template <concepts::hashable_range Range>
        [[nodiscard]] constexpr result_type operator()(Range && range) const noexcept(/* see below */);
    };
}
```

## Хеш-значение

| Свойство | Значение |
|---|---|
| Ширина | 32 бита |
| Начальное значение | `0` |
| Шаг для каждого байта | `h += byte`, `h += h << 10`, `h ^= h >> 6` |
| Завершающий шаг | `h += h << 3`, `h ^= h >> 11`, `h += h << 15` |
| Исключения | нет, если обход диапазона их не выбрасывает |

На завершающем шаге все биты значения перемешиваются ещё раз, поэтому значение одного диапазона
нельзя продолжить следующим диапазоном, и начальное значение функцией не принимается. Хеш-значение
нескольких диапазонов вычисляется по их содержимому, записанному подряд в один диапазон. Диапазон
должен удовлетворять концепту [`hashable_range`](concepts.md#диапазон), поэтому функцией принимается
только диапазон однобайтовых элементов, а массив с известной границей не принимается.

<!-- snippet: example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp hash -->
```cpp
constexpr std::uint32_t start_id = scl::hash::jenkins_one_at_a_time("start"sv);

static bool is_start(std::string const & command)
{
    return scl::hash::jenkins_one_at_a_time(command) == start_id;
}
```

## Функциональный объект

Оператор вызова функционального объекта `jenkins_one_at_a_time_hasher` возвращает результат вызова
`jenkins_one_at_a_time(range)` и не выбрасывает исключений, если их не выбрасывает этот вызов. Тип
удовлетворяет концепту [`byte_hasher`](key.md#функциональный-объект), поэтому может передаваться
аргументом шаблона класса `key`, а в ключе с этим функциональным объектом хранится значение типа
`std::uint32_t`.

<!-- snippet: example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp hasher -->
```cpp
constexpr scl::hash::key<scl::hash::jenkins_one_at_a_time_hasher> start_key{"start"sv};

static_assert(
    scl::hash::jenkins_one_at_a_time_hasher{}("start"sv) == scl::hash::jenkins_one_at_a_time("start"sv));
static_assert(start_key.value == scl::hash::jenkins_one_at_a_time("start"sv));
```

## Примеры

- [`example/hash/jenkins_one_at_a_time`](../../../../example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp)

---

Назад: [Хеш-функция FNV-1a](fnv1a.md) | Далее: [Хеш-функция SDBM](sdbm.md) | [К группе](index.md) |
[К главной странице](../Main.md)
