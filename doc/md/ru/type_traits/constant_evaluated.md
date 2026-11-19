# Вычисление выражения при компиляции

Метка `scl::constant_evaluated` позволяет гарантированно вычислить выражение во время компиляции
и при этом оставить вызываемую в нём функцию обычной функцией `constexpr`. Выражение
`expr | scl::constant_evaluated` является константным вычислением `expr`, поэтому его значение
известно уже при компиляции программы.

Вызов функции `constexpr` вне константного контекста может выполняться во время работы программы,
если он не свёрнут при компиляции. Константный контекст, например отдельно объявленная переменная
`constexpr`, гарантирует вычисление при компиляции. Функция `consteval` тоже гарантирует
его, но её нельзя вызвать во время работы программы. Гарантия метки относится только к выражению,
на котором она стоит, поэтому та же функция по-прежнему вызывается во время работы программы
со значениями, которые становятся известны лишь тогда.

- Заголовок: `#include <scl/utility/type_traits/constant_evaluated.h>`

```cpp
namespace scl
{
    struct constant_evaluated_t
    {
        explicit constexpr constant_evaluated_t() noexcept = default;

        template <typename Value>
        [[nodiscard]]
        consteval Value operator()(Value value) const noexcept;

        template <typename Value>
        [[nodiscard]]
        friend consteval Value operator|(Value value, constant_evaluated_t const tag) noexcept;
    };

    inline constexpr constant_evaluated_t constant_evaluated{};
}
```

## Семантика

### Вычисление

- **Константное вычисление.** Оператор `|` метки объявлен `consteval`, поэтому каждый его вызов
  является константным выражением, и левый операнд вычисляется во время компиляции.
- **`std::is_constant_evaluated()`.** Вызов `std::is_constant_evaluated()` внутри левого операнда
  возвращает `true`, кроме случая ошибки компилятора, описанной ниже.
- **Ошибка компилятора.** По правилу стандарта аргументы немедленного вызова вычисляются
  как константное вычисление. Выпуски GCC 14 без исправления
  [ошибки GCC 119150](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=119150) нарушают это правило
  и могут вычислять операнд как обычное выражение. Вызов `std::is_constant_evaluated()` внутри
  операнда при этом возвращает `false`, поэтому функция, которая выбирает ветвь по этому вызову,
  выполняет ветвь для времени выполнения. Эта ветвь вычисляется при компиляции, если это возможно,
  а иначе во время работы программы, поэтому с таким компилятором гарантия метки не действует.

### Результат

Выражение `expr | scl::constant_evaluated` имеет значение `expr`. Его тип равен
`std::decay_t<decltype((expr))>`, потому что операнд передаётся по значению:

| Тип `expr` | Тип результата |
|---|---|
| `T`, `T const`, `T &`, `T const &` | `T` |
| массив `T[N]` | указатель `T *` |
| функция `R(Args...)` | указатель `R (*)(Args...)` |

### Операнд

Левый операнд должен быть константным выражением там, где записана метка:

| Операнд | Результат |
|---|---|
| константное выражение | значение вычисляется во время компиляции |
| неконстантное выражение в обычной функции или в функции без `constexpr`, полученной из шаблона | программа не компилируется |
| неконстантное выражение в функции `constexpr`, полученной из шаблона, или в лямбда-выражении | объемлющая функция на одних компиляторах становится `consteval`, а на других не компилируется |
| то же при вызове со значением, известным только во время выполнения | программа не компилируется ни на одном компиляторе |

- **Поддерживаемое применение.** Модуль поддерживает метку только на операнде, константном там,
  где он записан, потому что поведение в третьей строке зависит от компилятора.
- **Функция, полученная из шаблона.** К таким функциям относятся шаблоны функций, методы шаблонов
  класса и подобные им.

### Приоритет

- **Более высокий приоритет.** Операторы с более высоким приоритетом, например `==`, `+` и `&`,
  связывают операнды раньше `|` и поэтому входят в его левый операнд. Часть большего выражения
  заключается в скобки, как в `ipv4(text) == (ipv4("192.168.0.1") | scl::constant_evaluated)`.
- **Более низкий приоритет.** Операторы `?:`, `&&`, `||` и присваивание оставляют под меткой только
  свой последний операнд. В `flag ? a : b | scl::constant_evaluated` во время компиляции вычисляется
  только `b`.
- **Часть, известная только во время выполнения.** Выражение, в котором метка стоит на такой части,
  не компилируется.

### Вызов

Вызов `scl::constant_evaluated(expr)` имеет тот же смысл, что и `expr | scl::constant_evaluated`,
с тем же вычислением, результатом и требованием к операнду. Скобки вызова ограничивают операнд,
поэтому приоритет операторов на вызов не влияет. Вызов обращается к члену `operator()` метки,
поэтому поиск имени не доходит до оператора `|`, объявленного в пространстве имён операнда.

### Другие операторы `|`

- **Неоднозначность.** Тип, в пространстве имён которого объявлен оператор `|`, принимающий этот тип
  слева и любой правый операнд, делает выражение `x | scl::constant_evaluated` неоднозначным, и оно
  не компилируется.
- **Решение.** Вызов `scl::constant_evaluated(x)` для такого типа остаётся однозначным,
  поэтому вместо оператора `|` записывается он.

### Где метка ничего не меняет

Инициализатор, который является константным выражением, вычисляется во время компиляции и без метки
в следующих местах:

| Инициализатор | Вычисляется во время компиляции без метки |
|---|---|
| переменной `constexpr` | да |
| переменной `const` целого типа или типа перечисления | да |
| переменной со статической или потоковой длительностью хранения | да |
| локальной ссылки | зависит от компилятора |
| локальной переменной другого вида, например `double const` или переменной без `const` | нет |

Поэтому метка нужна для инициализатора из двух последних строк, а также для выражения,
которое служит операндом, аргументом или возвращаемым значением.

### Метка

- **Объект и тип.** Объект `scl::constant_evaluated` является меткой типа
  `scl::constant_evaluated_t`.
- **Явный конструктор.** Конструктор по умолчанию этого типа объявлен `explicit`, поэтому метка
  записывается по имени, а не как `{}`.

## Примеры

Обычная функция `constexpr`:

<!-- snippet: example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp function -->
```cpp
constexpr std::uint32_t ipv4(std::string_view const text) noexcept
{
    std::uint32_t address = 0;
    std::uint32_t octet = 0;
    for (char const c : text)
    {
        if (c == '.')
        {
            address = (address << 8U) | octet;
            octet = 0;
        }
        else
        {
            octet = (octet * 10U) + static_cast<std::uint32_t>(c - '0');
        }
    }
    return (address << 8U) | octet;
}
```

Её значение вычисляется во время компиляции внутри функции, которая вызывается во время работы
программы, рядом с вызовом той же функции со значением, известным только тогда:

<!-- snippet: example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp value -->
```cpp
static bool is_gateway(std::string_view const text)
{
    return ipv4(text) == (ipv4("192.168.0.1") | scl::constant_evaluated);
}
```

Вызов `std::is_constant_evaluated()` слева от метки возвращает `true`, а тот же вызов без метки
возвращает `false`:

<!-- snippet: example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp check -->
```cpp
constexpr bool computed_during_compilation() noexcept { return std::is_constant_evaluated(); }

static bool checked_at_run_time()
{
    return computed_during_compilation() | scl::constant_evaluated;
}
```

Вызов для типа, в пространстве имён которого объявлен оператор `|`, принимающий этот тип слева
и любой правый операнд:

<!-- snippet: example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp call -->
```cpp
namespace
{
    struct pipe_source
    {
        std::uint32_t value;
    };

    // An operator | for any right operand, as a library of pipes declares it.
    template <typename Right>
    constexpr auto operator|(pipe_source const left, [[maybe_unused]] Right const & right) noexcept
    {
        return left.value;
    }
} // namespace

constexpr pipe_source local_host() noexcept { return {ipv4("127.0.0.1")}; }

// local_host() | scl::constant_evaluated would be ambiguous, and the call form is not.
static std::uint32_t local_address() { return scl::constant_evaluated(local_host()).value; }
```

## Смотрите также

- [`example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp`](../../../../example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp)

---

Назад: [Определение сигнатуры вызываемого типа](signature.md) | [К группе](index.md) |
[К главной странице](../Main.md)
