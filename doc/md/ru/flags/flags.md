# Множество значений перечисления

Объект типа `scl::flags<Enum>` хранит множество значений перечисления `Enum` вместо битовой маски
целого типа. Каждое значение занимает один бит, номер которого равен самому значению,
поэтому перечислителям не нужны значения, равные степеням двойки. Операторы алгебры множеств
вычисляют объединение, пересечение, симметрическую разность и разность множеств, а хранимые значения
перебираются как диапазон. Все операции над множеством можно выполнять и во время выполнения
программы, и во время её компиляции.

- Заголовок: `#include <scl/utility/flags.h>`

```cpp
#define SCL_HAS_FLAGS_ALL /* 1 or 0 */

namespace scl
{
    template <::scl::concepts::enum_type Enum, ::std::size_t BitCount = 32>
        requires(::std::same_as<Enum, ::std::remove_cv_t<Enum>>)
    class flags
    {
    public:
        class const_iterator;

        using enum_type = Enum;
        using value_type = Enum;
        using size_type = ::std::size_t;
        using difference_type = ::std::ptrdiff_t;
        using iterator = const_iterator;
        using reverse_iterator = ::std::reverse_iterator<const_iterator>;
        using const_reverse_iterator = ::std::reverse_iterator<const_iterator>;

        [[nodiscard]] static constexpr size_type capacity() noexcept;

#if SCL_HAS_FLAGS_ALL
        [[nodiscard]] static constexpr flags all() noexcept;
#endif

        constexpr flags() noexcept = default;

        template <::std::same_as<Enum>... Values>
        constexpr flags(Values... values);

        [[nodiscard]] constexpr bool operator==(flags const & other) const noexcept;

        [[nodiscard]] constexpr bool operator[](Enum value) const;
        [[nodiscard]] constexpr bool contains(Enum value) const;

        template <::std::same_as<Enum>... Values>
        [[nodiscard]] constexpr bool all_of(Values... values) const;
        template <::std::same_as<Enum>... Values>
        [[nodiscard]] constexpr bool any_of(Values... values) const;
        template <::std::same_as<Enum>... Values>
        [[nodiscard]] constexpr bool none_of(Values... values) const;

        [[nodiscard]] constexpr bool all_of(flags const & other) const noexcept;
        [[nodiscard]] constexpr bool any_of(flags const & other) const noexcept;
        [[nodiscard]] constexpr bool none_of(flags const & other) const noexcept;

        [[nodiscard]] constexpr bool any() const noexcept;
        [[nodiscard]] constexpr bool none() const noexcept;
        [[nodiscard]] constexpr bool empty() const noexcept;
        [[nodiscard]] constexpr explicit operator bool() const noexcept;

        [[nodiscard]] constexpr flags operator|(flags const & other) const noexcept;
        [[nodiscard]] constexpr flags operator&(flags const & other) const noexcept;
        [[nodiscard]] constexpr flags operator^(flags const & other) const noexcept;
        [[nodiscard]] constexpr flags operator-(flags const & other) const noexcept;

        [[nodiscard]] constexpr flags operator|(Enum value) const;
        [[nodiscard]] constexpr flags operator&(Enum value) const;
        [[nodiscard]] constexpr flags operator^(Enum value) const;
        [[nodiscard]] constexpr flags operator-(Enum value) const;

#if SCL_HAS_FLAGS_ALL
        [[nodiscard]] constexpr flags operator~() const noexcept;
#endif

        constexpr flags & operator|=(flags const & other) noexcept;
        constexpr flags & operator&=(flags const & other) noexcept;
        constexpr flags & operator^=(flags const & other) noexcept;
        constexpr flags & operator-=(flags const & other) noexcept;

        constexpr flags & operator|=(Enum value);
        constexpr flags & operator&=(Enum value);
        constexpr flags & operator^=(Enum value);
        constexpr flags & operator-=(Enum value);

        constexpr void clear() noexcept;

        [[nodiscard]] constexpr size_type size() const noexcept;

        [[nodiscard]] constexpr const_iterator begin() const noexcept;
        [[nodiscard]] constexpr const_iterator end() const noexcept;
        [[nodiscard]] constexpr const_iterator cbegin() const noexcept;
        [[nodiscard]] constexpr const_iterator cend() const noexcept;
        [[nodiscard]] constexpr reverse_iterator rbegin() const noexcept;
        [[nodiscard]] constexpr reverse_iterator rend() const noexcept;
        [[nodiscard]] constexpr const_reverse_iterator crbegin() const noexcept;
        [[nodiscard]] constexpr const_reverse_iterator crend() const noexcept;
    };
}
```

## Семантика

### Параметры шаблона

- **Перечисление.** Параметр `Enum` ограничен концептом
  [`scl::concepts::enum_type`](../concepts/type_category.md), поэтому допускается перечисление
  с областью видимости или без неё. Тип `Enum` не должен иметь квалификаторов `const` и `volatile`,
  поэтому программа, в которой записан, например, тип `scl::flags<permission const>`,
  не компилируется. Для множества важны только числовые значения типа `Enum`, поэтому поведение
  множества не зависит от вида перечисления.
- **Ширина.** Параметр `BitCount` задаёт ширину множества, то есть наибольшее число значений,
  которые оно может хранить. По умолчанию ширина равна 32. Например, множество типа
  `scl::flags<permission, 4>` может хранить значения от `0` до `3`. Для перечисления
  без перечислителей ширина может быть равна 0. Такое множество не хранит ни одного значения,
  поэтому функция-член `any()` возвращает `false`, функция-член `none()` возвращает `true`,
  а функция-член `size()` возвращает 0.
- **Наибольшая ширина.** Ширина не может превышать наибольшее значение `std::size_t`, уменьшенное
  на 63. Если ширина больше этого значения, то сборка завершается с ошибкой там, где шаблон
  множества впервые инстанцируется с такой шириной, и в сообщении об ошибке указан текст
  `scl::flags: BitCount leaves no room to round up to whole words in std::size_t`.
- **Размер и выравнивание.** Биты множества хранятся в массиве 32-разрядных целых чисел,
  а если ширина больше 32 и тип `std::size_t` 64-разрядный, то в массиве 64-разрядных целых.
  Поэтому при ширине не меньше 1 размер множества равен числу целых, нужных для его ширины,
  умноженному на размер одного целого, а выравнивание множества совпадает с выравниванием
  этого целого. Например, множество типа `scl::flags<permission, 100>` занимает 16 байт
  и при 64-разрядном, и при 32-разрядном типе `std::size_t`. Размер и выравнивание множества
  для каждой ширины приведены в таблице:

  | Ширина | 64-разрядный `std::size_t` | 32-разрядный `std::size_t` |
  |---|---|---|
  | от 1 до 32 | 4 байта, выравнивание 4 | 4 байта, выравнивание 4 |
  | от 33 до 64 | 8 байт, выравнивание 8 | 8 байт, выравнивание 4 |
  | `N` больше 64 | `8 * ((N + 63) / 64)` байт, выравнивание 8 | `4 * ((N + 31) / 32)` байт, выравнивание 4 |

  Разрядность целых, в которых хранятся биты, выбрана по замерам, приведённым на странице
  [Замеры группы Flags](benchmark.md).

### Требование к перечислению

- **Диапазон перечислителей.** Значение каждого перечислителя `Enum` должно лежать в диапазоне
  от `0` до `BitCount - 1`. Например, перечислитель `invalid = -1` нарушает требование
  при любой ширине, а перечислитель `count`, значение которого равно числу остальных перечислителей,
  нарушает его при любой ширине, не превышающей значения `count`.
- **Проверка при компиляции.** Требование проверяется во время компиляции, если компилятор
  и стандартная библиотека поддерживают статическую рефлексию C++26, а компилятор поддерживает
  сообщение `static_assert`, которое вычисляется при компиляции. Если программа нарушает
  требование, то сборка завершается с ошибкой, и в сообщении об ошибке указана причина:

  | Сообщение | Причина |
  |---|---|
  | `scl::flags: an enumerator of Enum has a negative value` | перечислитель имеет отрицательное значение |
  | `scl::flags: BitCount must be at least N` | перечислителям нужна ширина `N`, а ширина `BitCount` меньше её |
  | `scl::flags: an enumerator of Enum exceeds every width` | значение перечислителя не помещается ни в одно множество |

- **Место проверки.** Проверка выполняется там, где шаблон множества впервые инстанцируется с этим
  перечислением и этой шириной, например там, где впервые создаётся объект множества, и учитывает
  только перечислители, объявленные до этого места. Объявление псевдонима
  `using permissions = scl::flags<permission>;` не является таким местом, так как шаблон при этом
  не инстанцируется. Если в месте инстанцирования перечисление объявлено без списка перечислителей,
  например `enum class E : int;`, то перечислители его последующего определения не проверяются.
- **Без проверки.** Если не поддерживается хотя бы одна из двух возможностей, то требование
  не проверяется, поэтому перечислитель вне диапазона обнаруживается только при вызове, который его
  получает. Такой перечислитель можно обнаружить и во время компиляции, как описано ниже в пункте
  "Множество всех значений".
- **Одинаковое размещение.** Проверка не добавляет ни данных, ни действий во время выполнения,
  поэтому с проверкой и без неё у множества одинаковое размещение в памяти.

### `SCL_HAS_FLAGS_ALL`

- **Значение.** Статическая функция-член `all()` и оператор `~` объявлены, только если макрос
  раскрывается в `1`. Макрос раскрывается в `1`, если компилятор и стандартная библиотека
  поддерживают статическую рефлексию C++26 (определён макрос `__cpp_lib_reflection`), так как список
  перечислителей доступен только через рефлексию. В остальных случаях макрос раскрывается в `0`.
- **Проверка макроса.** Макрос определён всегда, поэтому программе следует проверять
  его через `#if`, а не через `#ifdef`.

### Типы-члены

Типы-члены множества обозначают следующие типы:

| Тип-член | Тип |
|---|---|
| `enum_type` | `Enum`, перечисление множества |
| `value_type` | `Enum`, тип значений, которые выдаёт перебор |
| `size_type` | `std::size_t`, тип результата функций-членов `size()` и `capacity()` |
| `difference_type` | `std::ptrdiff_t`, тип расстояния между итераторами |
| `iterator`, `const_iterator` | один и тот же тип итератора |
| `reverse_iterator`, `const_reverse_iterator` | `std::reverse_iterator<const_iterator>` |

- **Имя `enum_type`.** Тип-член `enum_type` совпадает по имени с концептом
  `scl::concepts::enum_type`, но не является этим концептом.
- **Один тип итератора.** Типы `iterator` и `const_iterator` совпадают. Причина описана в разделе
  [Перебор](#перебор).

### Бит значения

- **Номер бита.** Значение перечислителя задаёт номер его бита. Например, перечислители `read`,
  `write`, `execute` и `remove` перечисления `permission` из примеров ниже имеют значения от `0`
  до `3` и занимают первые четыре бита.
- **Значение в диапазоне.** Значение находится в диапазоне, если оно неотрицательно и меньше
  `BitCount`.
- **Значение без перечислителя.** Множество принимает и значение, у которого нет перечислителя,
  например результат приведения `static_cast<permission>(5)`, если это значение находится
  в диапазоне.

### Значение вне диапазона

- **Отказ.** Значение вне диапазона является ошибкой программы, поэтому каждая функция-член
  и каждый оператор, которые принимают значение типа `Enum`, отвергают такое значение. Например,
  для значения, которого множество не хранит, вызов `set.contains(value)` возвращает `false`,
  а для значения вне диапазона не возвращает никакого результата.
- **Результат вызова.** Результат зависит от того, где выполняется вызов:

  | Где выполняется вызов | Результат |
  |---|---|
  | в константном вычислении | вызов не является константным выражением, поэтому программа, в которой такой вызов стоит там, где нужно константное выражение, например в инициализаторе переменной `constexpr`, не компилируется |
  | во время выполнения | вызов выбрасывает исключение `std::out_of_range` |
  | во время выполнения, если [`SCL_HAS_EXCEPTIONS`](../preprocessor/exceptions.md) раскрывается в `0` | вызов завершает программу через `std::abort()` |

- **Список значений.** Функции-члены `all_of`, `any_of` и `none_of` отвергают значение вне диапазона
  в любой позиции списка аргументов, даже если результат уже определён предыдущими значениями.
- **Источник значения.** Значением вне диапазона может оказаться, например, результат приведения
  `static_cast` или перечислитель, который нарушает требование к перечислению и не был проверен
  во время компиляции.
- **Множество всех значений.** Даже без проверки новый перечислитель вне диапазона можно обнаружить
  во время компиляции, если объявить рядом с перечислением множество всех его значений
  как `constexpr` и добавлять в него каждый новый перечислитель. Тогда сборка завершится с ошибкой,
  как только в это множество будет добавлен перечислитель вне диапазона. Константа `all_permissions`
  в примерах ниже объявлена таким образом.

### Создание

- **Пустое множество.** Конструктор по умолчанию создаёт пустое множество. Запись
  `scl::flags<Enum>{}` тоже создаёт пустое множество конструктором по умолчанию.
- **Множество значений.** Конструктор `flags(Values... values)` создаёт множество
  из переданных значений, например `scl::flags<permission>{permission::read, permission::write}`.
- **Тип аргументов.** Каждый аргумент конструктора должен иметь тип `Enum`. Поэтому вызов
  не компилируется, если аргумент является целым числом или значением другого перечисления.
- **Явный тип множества.** Тип `Enum` не выводится из аргументов, поэтому тип множества указывается
  явно. Например, запись `scl::flags{permission::read}` не компилируется.
- **Выражение `A | B`.** Если `A` и `B` являются перечислителями `Enum`, то выражение `A | B`
  не создаёт множество из двух значений. Для перечисления без области видимости выражение даёт
  целое число, а ни один конструктор не принимает целое число, поэтому запись
  `scl::flags<Enum>{A | B}` не компилируется. Для перечисления с областью видимости само выражение
  `A | B` не компилируется. Поэтому множество из двух значений записывается
  как `scl::flags<Enum>{A, B}`.
- **Оператор `|`, объявленный программой.** Если программа объявляет оператор `|`,
  который возвращает перечисление, как для битовой маски, то выражение `A | B` даёт одно значение
  перечисления. Тогда множество хранит это одно значение, а не значения `A` и `B`.
- **Одно значение.** Конструктор не объявлен как `explicit`, поэтому одно значение неявно
  преобразуется в множество. Например, функция, которая принимает множество, принимает
  и одно значение, а сравнение `set == value` истинно, если множество хранит только это значение.

### Запросы

Запросы к множеству `set` возвращают следующие результаты:

| Запрос | Результат |
|---|---|
| `set[value]`, `set.contains(value)` | `true`, если множество хранит значение `value` |
| `set.all_of(a, b, ...)` | `true`, если множество хранит каждое из значений |
| `set.any_of(a, b, ...)` | `true`, если множество хранит хотя бы одно из значений |
| `set.none_of(a, b, ...)` | `true`, если множество не хранит ни одного из значений |
| `set.all_of(other)` | `true`, если множество `other` является подмножеством множества `set` |
| `set.any_of(other)` | `true`, если множества пересекаются |
| `set.none_of(other)` | `true`, если множества не пересекаются |
| `set.any()`, `static_cast<bool>(set)` | `true`, если множество хранит хотя бы одно значение |
| `set.none()`, `set.empty()` | `true`, если множество пусто |
| `set.size()` | число хранимых значений |
| `set.capacity()` | ширина `BitCount` |

- **Вызов без аргументов.** Вызовы `all_of()` и `none_of()` без аргументов возвращают `true`,
  а вызов `any_of()` без аргументов возвращает `false`.
- **Запрос о другом множестве.** Запросы, которые принимают другое множество, не выбрасывают
  исключений, так как множество не хранит значений вне диапазона.
- **Преобразование в `bool`.** Преобразование объявлено как `explicit`. Поэтому множество
  преобразуется в `bool` в условии, например `if (set)`, но не преобразуется неявно, например
  при инициализации `bool held = set;`.
- **Все значения перечисления.** Статическая функция-член `all()` возвращает множество
  значений всех перечислителей `Enum`. Перечислители с одинаковым значением занимают один бит,
  а значение без перечислителя не входит в результат. Поэтому вызов `set.all_of(set.all())`
  возвращает `true` тогда и только тогда, когда множество `set` хранит значения всех перечислителей.
- **Определение перечисления.** Программе следует определить перечисление со списком перечислителей
  до первого вызова `all()`. Если единица трансляции содержит только объявление перечисления
  без списка перечислителей, например `enum class E : int;`, то вызов `all()` не компилируется.
- **Без функции `all()`.** Если макрос `SCL_HAS_FLAGS_ALL` раскрывается в `0`, то программе следует
  объявить множество всех значений `every` и вызвать `set.all_of(every)`.

### Алгебра множеств

Операторы над множествами `a` и `b` возвращают следующие множества:

| Оператор | Результат |
|---|---|
| `a \| b` | объединение |
| `a & b` | пересечение |
| `a ^ b` | симметрическая разность |
| `a - b` | разность |
| `~a` | дополнение, если макрос `SCL_HAS_FLAGS_ALL` раскрывается в `1` |

- **Значение в правом операнде.** Правым операндом может быть одно значение типа `Enum`,
  и оно считается множеством из одного значения. Значение вне диапазона в правом операнде
  отвергается, как описано выше в разделе "Значение вне диапазона".
- **Левый операнд.** Операторы объявлены как функции-члены, поэтому левым операндом должно быть
  множество. Например, запись `permission::write | set` не компилируется.
- **Дополнение.** Выражение `~set` возвращает значения перечислителей, которых множество `set`
  не хранит, то есть разность `set.all() - set`. Поэтому дополнение не содержит
  значений без перечислителей, даже если перечислителей меньше, чем `BitCount`,
  или между их значениями есть промежутки. Например, для множества `set`, которое хранит значение
  без перечислителя, `~~set` не равно `set`.
- **Без оператора `~`.** Если макрос `SCL_HAS_FLAGS_ALL` раскрывается в `0`, то программе следует
  вычислять дополнение множества `set` как разность `every - set`, где `every` является
  объявленным программой множеством всех значений.

### Изменение множества

- **Составные операторы.** Операторы `|=`, `&=`, `^=` и `-=` изменяют левый операнд и возвращают
  ссылку на него. Правым операндом может быть множество или одно значение типа `Enum`.
- **Очистка.** Функция-член `clear()` удаляет все значения и не выбрасывает исключений.

### Перебор

- **Диапазон.** Множество является двунаправленным диапазоном и удовлетворяет концептам
  `std::ranges::bidirectional_range` и `std::ranges::sized_range`. Поэтому множество можно
  передавать представлениям заголовочного файла `<ranges>` и алгоритмам пространства имён
  `std::ranges`.
- **Порядок.** При переборе хранимые значения выдаются как значения типа `Enum` в порядке
  возрастания. Функции-члены `cbegin()` и `cend()` возвращают те же итераторы, что и `begin()`
  и `end()`.
- **Обратный порядок.** Функция-член `rbegin()` возвращает обратный итератор
  на наибольшее хранимое значение, а функция-член `rend()` возвращает обратный итератор
  за наименьшим. Обратные итераторы выдают хранимые значения в порядке убывания. Функции-члены
  `crbegin()` и `crend()` возвращают те же обратные итераторы, что и `rbegin()` и `rend()`.
- **Разыменование.** Разыменование итератора возвращает значение, а не ссылку на часть множества.
  Поэтому через итератор нельзя изменить множество, а типы `iterator` и `const_iterator` совпадают.
- **Типы-члены итератора.** Типы-члены итератора `value_type` и `reference` обозначают `Enum`,
  тип-член `pointer` обозначает `void`, а тип-член `difference_type` обозначает `std::ptrdiff_t`.
- **Категория.** Итератор удовлетворяет концепту `std::bidirectional_iterator`, а его типы-члены
  `iterator_concept` и `iterator_category` обозначают `std::bidirectional_iterator_tag`.
  Поэтому функция, которая читает категорию итератора, например `std::prev`, правильно перемещает
  итератор назад.
- **Ссылка на `*it`.** По типу-члену `iterator_category` итератор относится к категории
  Cpp17BidirectionalIterator, требования которой стандарт задаёт отдельно от концептов.
  По этим требованиям разыменование должно возвращать ссылку, а разыменование этого итератора
  возвращает значение. Поэтому итератор не следует передавать алгоритму, который сохраняет ссылку
  или указатель на `*it`.
- **Действительность.** После любого изменения множества все итераторы этого множества становятся
  недействительными, так как итератор может указывать на значение, которого во множестве уже нет. С
  концом времени жизни множества итераторы тоже становятся недействительными, так как итератор
  хранит указатель на своё множество.
- **Итератор по умолчанию.** Итератор, созданный конструктором по умолчанию, не относится
  ни к одному множеству. Такой итератор можно только сравнивать с другим таким же итератором,
  копировать, присваивать и уничтожать.

### Сравнение

- **Равенство.** Два множества равны, если хранят одни и те же значения. Оператор `!=` является
  отрицанием оператора `==`.
- **Нет порядка.** Оператор `<=>` не объявлен, так как включение множеств является
  частичным порядком и уже проверяется функцией-членом `all_of(other)`, а порядок по битам не имеет
  смысла для перечисления.

## Примеры

Объявление перечисления и типа множества его значений:

<!-- snippet: example/flags/common/flags_common_example.cpp declare -->
```cpp
enum class permission
{
    read,
    write,
    execute,
    remove,
};

using permissions = scl::flags<permission>;
```

Объявление множества всех значений, чтобы сборка завершалась с ошибкой, как только в него будет
добавлен перечислитель вне диапазона:

<!-- snippet: example/flags/common/flags_common_example.cpp universe -->
```cpp
constexpr permissions all_permissions{
    permission::read, permission::write, permission::execute, permission::remove};
```

Выбор ширины множества:

<!-- snippet: example/flags/common/flags_common_example.cpp width -->
```cpp
using small_permissions = scl::flags<permission, 4>;

static_assert(small_permissions::capacity() == 4);
static_assert(permissions::capacity() == 32);
```

Запросы о значениях и о другом множестве:

<!-- snippet: example/flags/common/flags_common_example.cpp membership -->
```cpp
constexpr permissions granted{permission::read, permission::write};

static_assert(granted[permission::read]);
static_assert(granted.all_of(permission::read, permission::write));
static_assert(granted.any_of(permission::write, permission::execute));
static_assert(granted.none_of(permission::remove));

static_assert(granted.all_of(permissions{permission::read}));
static_assert(granted.any_of(permissions{permission::write}));
static_assert(granted.none_of(permissions{permission::remove}));

static_assert(granted.any());
static_assert(!granted.none());
static_assert(!granted.all_of(all_permissions));
static_assert(granted.size() == 2);
```

Передача одного значения туда, где ожидается множество:

<!-- snippet: example/flags/common/flags_common_example.cpp convert -->
```cpp
constexpr bool allows(permissions held, permissions required) { return held.all_of(required); }

static_assert(allows(granted, permission::read));
static_assert(permissions{permission::read} == permission::read);
static_assert(granted != permission::read);
```

Операции над множествами:

<!-- snippet: example/flags/common/flags_common_example.cpp algebra -->
```cpp
constexpr permissions required{permission::read, permission::execute};

constexpr permissions granted_or_required{permission::read, permission::write, permission::execute};

static_assert((granted | required) == granted_or_required);
static_assert((granted & required) == permissions{permission::read});
static_assert((granted ^ required) == permissions{permission::write, permission::execute});
static_assert((granted - required) == permissions{permission::write});
static_assert((granted | permission::remove).size() == 3);

static_assert((all_permissions - granted) == permissions{permission::execute, permission::remove});

constexpr permissions effective = [] {
    permissions result{permission::read};
    result |= permission::write;
    result -= permission::read;
    return result;
}();
static_assert(effective == permissions{permission::write});
```

Множество всех значений и дополнение, если макрос `SCL_HAS_FLAGS_ALL` раскрывается в `1`:

<!-- snippet: example/flags/common/flags_common_example.cpp all -->
```cpp
#if SCL_HAS_FLAGS_ALL
static_assert(permissions::all() == all_permissions);
static_assert(~granted == permissions{permission::execute, permission::remove});
#endif
```

Перебор хранимых значений в обоих направлениях:

<!-- snippet: example/flags/common/flags_common_example.cpp iteration -->
```cpp
static void print(permissions const & set)
{
    for (permission const value : set)
        std::cout << ' ' << static_cast<int>(value);
    std::cout << " |";

    for (auto it = set.rbegin(); it != set.rend(); ++it)
        std::cout << ' ' << static_cast<int>(*it);

    std::cout << " (" << set.size() << " of " << permissions::capacity() << ")\n";
}
```

## Смотрите также

- [`example/flags/common/flags_common_example.cpp`](../../../../example/flags/common/flags_common_example.cpp)

---

Далее: [Замеры группы Flags](benchmark.md) | [К группе](index.md) | [К главной странице](../Main.md)
