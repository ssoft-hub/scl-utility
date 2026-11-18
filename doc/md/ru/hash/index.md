# Hash

Функции группы вычисляют хеш-значения диапазонов байтов и во время выполнения программы, и во время
её компиляции. В нескольких функциях реализованы известные некриптографические алгоритмы, а в
функции `siphash` реализован алгоритм SipHash-2-4 с секретным ключом. Объект шаблона класса
`scl::hash::key` хранит хеш-значение в собственном типе и может использоваться как метка `case`
оператора `switch`, ключ неупорядоченного контейнера и аргумент шаблона. Поэтому ветвь программы
может выбираться по строке через целое число, вычисленное при компиляции.

Каждый элемент диапазона читается хеш-функцией как один байт. Поэтому диапазон более широких
элементов передаётся ей через представление `scl::hash::byte_view`, в котором все байты каждого
элемента выдаются в одном и том же порядке на любой платформе. Массив с известной границей не
принимается, так как его типом задаётся размер хранилища, а не длина данных, которые в нём лежат.

Все сущности группы объявлены в пространстве имён `scl::hash`, а концепты в пространстве имён
`scl::hash::concepts`. Исключение составляет специализация `std::hash<scl::hash::key<Hasher>>`,
объявленная в пространстве имён `std`. Группа не является криптографической библиотекой, и данные не
защищаются от чтения ни одной её функцией.

- Заголовок: `#include <scl/utility/hash.h>`

| Заголовочный файл | Страница | Объявляет |
|---|---|---|
| `<scl/utility/hash/concepts.h>` | [Концепты входных данных хеш-функции](concepts.md) | `concepts::byte_element`, `concepts::integer_element`, `concepts::hashable_range` |
| `<scl/utility/hash/byte_view.h>` | [Представление байтов многобайтовых элементов](byte_view.md) | `byte_view` |
| `<scl/utility/hash/djb2.h>` | [Хеш-функция djb2a](djb2.md) | `djb2`, `djb2_hasher` |
| `<scl/utility/hash/fnv1a.h>` | [Хеш-функция FNV-1a](fnv1a.md) | `fnv1a`, `fnv1a_hasher` |
| `<scl/utility/hash/jenkins_one_at_a_time.h>` | [Хеш-функция Jenkins one-at-a-time](jenkins_one_at_a_time.md) | `jenkins_one_at_a_time`, `jenkins_one_at_a_time_hasher` |
| `<scl/utility/hash/sdbm.h>` | [Хеш-функция SDBM](sdbm.md) | `sdbm`, `sdbm_hasher` |
| `<scl/utility/hash/siphash.h>` | [Хеш-функция SipHash-2-4](siphash.md) | `siphash`, `siphash_key`, `siphash_default_key`, `siphash_hasher` |
| `<scl/utility/hash/key.h>` | [Ключ на основе хеш-значения](key.md) | `key`, `concepts::byte_hasher`, `std::hash<key<Hasher>>` |

## Сравнение алгоритмов

| Функция | Ширина | Ключ | Продолжает прежнее значение |
|---|---|---|---|
| `siphash` | 64 бита | 128 бит | нет |
| `fnv1a` | 64 бита | нет | да |
| `djb2` | 64 бита | нет | да |
| `sdbm` | 64 бита | нет | да |
| `jenkins_one_at_a_time` | 32 бита | нет | нет |

Если алгоритм хеширования известен и ключ в нём не используется, то можно подобрать много входных
данных с одним хеш-значением и тем самым замедлить хеш-таблицу. Для SipHash-2-4 такие данные нельзя
подобрать без знания ключа, если ключ выбран случайно во время выполнения и хранится в тайне.
Секретный ключ передаётся функциональному объекту `siphash_hasher` аргументом шаблона, который
известен при компиляции, поэтому ключ, выбранный во время выполнения, передаётся прямо функции
`siphash`. Хеш-значение объекта типа `scl::hash::key<>` вычисляется с ключом `siphash_default_key`,
который известен всем, поэтому такой защиты у этого объекта нет.

## Документация группы

### Концепты

- [Концепты входных данных хеш-функции](concepts.md) - элемент и диапазон, которые принимает
  хеш-функция

### Шаблоны функций

- [Представление байтов многобайтовых элементов](byte_view.md) - диапазон целых чисел в виде байтов,
  начиная с младшего
- [Хеш-функция djb2a](djb2.md) - 64-разрядное хеш-значение djb2a
- [Хеш-функция FNV-1a](fnv1a.md) - 64-разрядное хеш-значение FNV-1a
- [Хеш-функция Jenkins one-at-a-time](jenkins_one_at_a_time.md) - 32-разрядное хеш-значение Jenkins
  one-at-a-time
- [Хеш-функция SDBM](sdbm.md) - 64-разрядное хеш-значение SDBM
- [Хеш-функция SipHash-2-4](siphash.md) - 64-разрядное хеш-значение SipHash-2-4 с секретным ключом

### Шаблоны классов

- [Ключ на основе хеш-значения](key.md) - хеш-значение как метка `case`, ключ контейнера и аргумент
  шаблона

### Примеры

- [`example/hash/byte_view`](../../../../example/hash/byte_view/hash_byte_view_example.cpp)
- [`example/hash/concepts`](../../../../example/hash/concepts/hash_concepts_example.cpp)
- [`example/hash/djb2`](../../../../example/hash/djb2/hash_djb2_example.cpp)
- [`example/hash/fnv1a`](../../../../example/hash/fnv1a/hash_fnv1a_example.cpp)
- [`example/hash/jenkins_one_at_a_time`](../../../../example/hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp)
- [`example/hash/key`](../../../../example/hash/key/hash_key_example.cpp)
- [`example/hash/key_nttp`](../../../../example/hash/key_nttp/hash_key_nttp_example.cpp)
- [`example/hash/sdbm`](../../../../example/hash/sdbm/hash_sdbm_example.cpp)
- [`example/hash/siphash`](../../../../example/hash/siphash/hash_siphash_example.cpp)
- [`example/quick_start/hash`](../../../../example/quick_start/hash/quick_start_hash_example.cpp)

---

Далее: [Концепты входных данных хеш-функции](concepts.md) | [К главной странице](../Main.md)
