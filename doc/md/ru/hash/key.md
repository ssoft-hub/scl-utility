# Ключ на основе хеш-значения

Объект шаблона класса `scl::hash::key<Hasher>` хранит хеш-значение диапазона байтов, вычисленное
функциональным объектом `Hasher`. Такой объект, называемый далее ключом, может использоваться как
метка `case` оператора `switch`, ключ неупорядоченного контейнера и аргумент шаблона. Ключ строится
во время выполнения программы, а также во время компиляции, если диапазон является константой,
а создание функционального объекта и его вызов являются константными выражениями, как у каждого
функционального объекта группы. Поэтому метка `case` или аргумент шаблона из такого ключа
вычисляется при компиляции.

- Заголовок: `#include <scl/utility/hash/key.h>`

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

## Построение

В конструкторе хеш-значение диапазона вычисляется константным объектом `Hasher{}` и сохраняется в
члене данных `value`. Диапазон принимается конструктором, только если он принимается константным
оператором вызова функционального объекта и этот оператор возвращает значение типа `value_type`.
Диапазон должен удовлетворять концепту [`hashable_range`](concepts.md#диапазон), поэтому его
элементы занимают по одному байту, а массив с известной границей не принимается. Функциональными
объектами группы читаются только байты диапазона, каким бы ни был его тип, поэтому из представления
`"start"sv`, объекта типа `std::string` и объекта типа `std::array<char, 5>` с одними и теми же
символами строятся равные ключи. Конструктор не выбрасывает исключений, если их не выбрасывают
создание объекта `Hasher{}` и его вызов. Аргумент шаблона выводится из диапазона как функциональный
объект по умолчанию, поэтому `key{"start"sv}` является ключом типа `key<>`.

<!-- snippet: example/hash/key/hash_key_example.cpp construct -->
```cpp
constexpr scl::hash::key<> by_default{"start"sv};
constexpr scl::hash::key<scl::hash::fnv1a_hasher> by_fnv1a{"start"sv};

constexpr std::array<char, 5> held{'s', 't', 'a', 'r', 't'};
static_assert(scl::hash::key<>{held} == by_default);
static_assert(scl::hash::key{"start"sv} == by_default);
static_assert(by_fnv1a.value == scl::hash::fnv1a("start"sv));
```

Тип хеш-значения `value_type` зависит от функционального объекта:

| Функциональный объект | `value_type` | Страница |
|---|---|---|
| `siphash_hasher<>`, по умолчанию | `std::uint64_t` | [Хеш-функция SipHash-2-4](siphash.md) |
| `fnv1a_hasher` | `std::uint64_t` | [Хеш-функция FNV-1a](fnv1a.md) |
| `djb2_hasher` | `std::uint64_t` | [Хеш-функция djb2a](djb2.md) |
| `sdbm_hasher` | `std::uint64_t` | [Хеш-функция SDBM](sdbm.md) |
| `jenkins_one_at_a_time_hasher` | `std::uint32_t` | [Хеш-функция Jenkins one-at-a-time](jenkins_one_at_a_time.md) |

## Сравнение и преобразование

Оператор `<=>` задан по умолчанию (`= default`), поэтому два ключа одного типа сравниваются по
хеш-значениям операторами `==`, `!=`, `<`, `<=`, `>` и `>=`.

Хеш-значение имеет смысл только рядом со значениями того же функционального объекта. В ключе другого
функционального объекта хранится значение другого функционального объекта, а у целого числа
функционального объекта нет вовсе, поэтому сравнение с ними не имело бы смысла, и ключ не
сравнивается ни с ключом другого функционального объекта, ни со значением, которое преобразуется в
тип хеш-значения, но не в ключ, например с целым числом, числом с плавающей точкой или
перечислителем перечисления без области видимости. Операторы `==` и `<=>` для такого операнда
удалены, поэтому такое сравнение не компилируется. Объект производного класса и объект, который
преобразуется в ключ, сравниваются с ключом как ключи. Операнд, который не преобразуется в тип
хеш-значения, например объект типа `std::optional<key<>>`, сравнивается собственными операторами.
Сравнение, объявленное вызывающим кодом именно для типа ключа, тоже действует.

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

Оператор преобразования в тип `value_type` неявный и возвращает член данных `value`. Хеш-значения
двух ключей сравниваются как целые числа через их члены данных `value`, например
`left.value == right.value`.

## Оператор switch

Ключ неявно преобразуется в своё хеш-значение, поэтому может использоваться как условие оператора
`switch`. Ключ, построенный из константы, является константным выражением, если создание его
функционального объекта и его вызов являются константными выражениями, поэтому такой ключ может
использоваться и как метка `case`.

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

## Неупорядоченные контейнеры

Специализация `std::hash<scl::hash::key<Hasher>>` возвращает хеш-значение ключа, приведённое к типу
`std::size_t`, поэтому ключ может использоваться как ключ контейнеров `std::unordered_map` и
`std::unordered_set`. Значение приводится специализацией без повторного хеширования, поэтому корзины
контейнера получают биты значения функционального объекта.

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

## Аргумент шаблона

Каждый член данных ключа открыт и имеет целый тип, поэтому ключ относится к структурным типам и
может использоваться как аргумент шаблона. Например, в шаблоне класса `event` ниже события
различаются по строке, а шаблон класса `handler` специализирован для отдельных строк.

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

## Функциональный объект

Тип удовлетворяет концепту `byte_hasher`, если объект этого типа можно создать инициализацией по
умолчанию, член-тип `result_type` является целым типом, а константный оператор вызова принимает
аргумент типа `std::string_view` и возвращает значение типа `result_type`. Запись `key<Hasher>` с
типом, который не удовлетворяет концепту, не компилируется. Каждый функциональный объект группы
удовлетворяет концепту, как и функциональный объект вызывающего кода, который принимает текст,
например функциональный объект `length_hasher` ниже. Ключ с таким функциональным объектом строится
только из диапазона, который принимается его оператором вызова и для которого этот оператор
возвращает значение типа `value_type`. При компиляции такой ключ строится из константного
диапазона, если создание функционального объекта и его вызов являются константными выражениями, как
у `length_hasher`.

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

## Функциональный объект по умолчанию

Хеш-значения текста, вычисленные функциональным объектом по умолчанию `siphash_hasher<>`,
распределены равномерно. При изменении любого бита входных данных меняется примерно половина битов
значения, поэтому значения текстов, которые различаются одним символом, например пронумерованных
идентификаторов, различаются и в младших битах. У функций `fnv1a`, `djb2` и `sdbm` при изменении
одного бита входных данных меняется меньше битов значения, а у функций `djb2` и `sdbm`, кроме того,
младшие биты значений пронумерованных идентификаторов распределены неравномерно. Функция
`jenkins_one_at_a_time` возвращает только 32 бита, и, кроме того, одинаковые значения у
пронумерованных идентификаторов получаются с ней гораздо чаще, чем следует из такой ширины.

Вызов функции `siphash` для текста до 8 байт в несколько раз дороже вызова функций `fnv1a`, `djb2` и
`sdbm`. Поэтому, если короткий текст хешируется во время выполнения и скорость важнее равномерного
распределения, следует указать другой функциональный объект, например `key<fnv1a_hasher>`.

## Совпадающие хеш-значения

Два разных текста могут иметь одно хеш-значение, и тогда их ключи равны. В операторе `switch`
управление передаётся метке `case` для любого текста с тем же хеш-значением, что и у метки, даже
если метка записана для другого текста. Оператор `switch` с двумя метками `case` одного значения не
компилируется, так как значения меток не должны повторяться. Два ключа с одним хеш-значением
являются одним аргументом шаблона, из каких бы байтов они ни были построены.

## Примеры

- [`example/hash/key`](../../../../example/hash/key/hash_key_example.cpp)
- [`example/hash/key_nttp`](../../../../example/hash/key_nttp/hash_key_nttp_example.cpp)
- [`example/quick_start/hash`](../../../../example/quick_start/hash/quick_start_hash_example.cpp)

---

Назад: [Хеш-функция SipHash-2-4](siphash.md) | Далее: [Замеры группы Hash](benchmark.md) |
[К группе](index.md) | [К главной странице](../Main.md)
