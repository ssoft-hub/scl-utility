# Хеш-функция SipHash-2-4

Шаблон функции `scl::hash::siphash` вычисляет 64-разрядное хеш-значение диапазона байтов по
алгоритму SipHash-2-4 с секретным 128-разрядным ключом, а шаблон функционального объекта
`scl::hash::siphash_hasher` вычисляет то же значение для объекта шаблона класса [`key`](key.md) с
секретным ключом, заданным аргументом шаблона. Хеш-значение можно вычислить и во время выполнения
программы, и во время её компиляции.

- Заголовок: `#include <scl/utility/hash/siphash.h>`

```cpp
namespace scl::hash
{
    struct siphash_key
    {
        std::uint64_t k0{};
        std::uint64_t k1{};
    };

    inline constexpr siphash_key siphash_default_key{
        .k0 = 0x0706050403020100ull,
        .k1 = 0x0f0e0d0c0b0a0908ull};

    template <concepts::hashable_range Range>
    [[nodiscard]] constexpr std::uint64_t siphash(Range && range, siphash_key key = siphash_default_key)
        noexcept(/* see below */);

    template <siphash_key Key = siphash_default_key>
    struct siphash_hasher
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
| Ключ | 128 бит, младшая половина в члене данных `k0`, старшая в члене данных `k1` |
| Блоки | по 8 байт, первый байт блока становится младшим байтом 64-разрядного целого |
| Раунды | 2 раунда на каждый блок и 4 завершающих раунда |
| Исключения | нет, если обход диапазона их не выбрасывает |

Последний блок содержит в старшем байте длину входных данных по модулю 256, а за ним выполняются
четыре завершающих раунда, поэтому хеш-значение одного диапазона нельзя продолжить следующим
диапазоном. Диапазон должен удовлетворять концепту [`hashable_range`](concepts.md#диапазон), поэтому
функцией принимается только диапазон однобайтовых элементов, а массив с известной границей не
принимается. Хеш-значение зависит от ключа, поэтому для одного и того же текста с ключом по
умолчанию и с другим ключом получаются разные хеш-значения.

<!-- snippet: example/hash/siphash/hash_siphash_example.cpp fixed -->
```cpp
constexpr scl::hash::siphash_key fixed_key{.k0 = 0x0123456789abcdefULL, .k1 = 0xfedcba9876543210ULL};

constexpr std::uint64_t by_default = scl::hash::siphash("start"sv);
constexpr std::uint64_t by_fixed = scl::hash::siphash("start"sv, fixed_key);

static_assert(by_default != by_fixed);
```

## Ключ

Защита хеш-таблицы от подобранных входных данных зависит от того, какой ключ выбран:

- **Ключ по умолчанию.** Константа `siphash_default_key` содержит ключ тестовых векторов SipHash, то
  есть байты от `0x00` до `0x0f` по порядку. Этот ключ известен всем, поэтому с ним хеш-таблица не
  защищена от подобранных входных данных.
- **Постоянный ключ программы.** Ключ, записанный в программе константой, подходит
  для идентификаторов, которые вычисляются при компиляции, и для меток `case`.
- **Случайный ключ.** Если ключ выбран случайно во время выполнения и хранится в тайне, то без
  знания этого ключа нельзя подобрать входные данные, которые попадут в хеш-таблице в одну корзину.
  Такой ключ неизвестен при компиляции, поэтому он передаётся аргументом функции `siphash`,
  а не аргументом шаблона `siphash_hasher`.

<!-- snippet: example/hash/siphash/hash_siphash_example.cpp random -->
```cpp
static scl::hash::siphash_key random_key()
{
    std::random_device device;
    std::uniform_int_distribution<std::uint64_t> distribution;
    return {.k0 = distribution(device), .k1 = distribution(device)};
}

static std::uint64_t bucket_of(
    std::string const & text, scl::hash::siphash_key const key, std::uint64_t const buckets)
{
    return scl::hash::siphash(text, key) % buckets;
}
```

## Функциональный объект

Оператор вызова функционального объекта `siphash_hasher<Key>` возвращает результат вызова
`siphash(range, Key)` и не выбрасывает исключений, если их не выбрасывает этот вызов. Секретный ключ
задаётся аргументом шаблона, поэтому функциональные объекты с разными ключами имеют разные типы, как
и объекты шаблона класса `key`, построенные с ними. Тип удовлетворяет концепту
[`byte_hasher`](key.md#функциональный-объект), а тип `siphash_hasher<>` используется как
функциональный объект шаблона класса `key` по умолчанию.

<!-- snippet: example/hash/siphash/hash_siphash_example.cpp hasher -->
```cpp
constexpr scl::hash::siphash_key program_key{.k0 = 0x1122334455667788ULL, .k1 = 0x99aabbccddeeff00ULL};

using default_hasher = scl::hash::siphash_hasher<>;
using program_hasher = scl::hash::siphash_hasher<program_key>;

static_assert(!std::is_same_v<default_hasher, program_hasher>);
static_assert(program_hasher{}("start"sv) == scl::hash::siphash("start"sv, program_key));
```

## Примеры

- [`example/hash/siphash`](../../../../example/hash/siphash/hash_siphash_example.cpp)

---

Назад: [Хеш-функция SDBM](sdbm.md) | Далее: [Ключ на основе хеш-значения](key.md) |
[К группе](index.md) | [К главной странице](../Main.md)
