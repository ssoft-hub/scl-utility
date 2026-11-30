# Set of enumeration values

An object of the type `scl::flags<Enum>` holds a set of values of the enumeration `Enum` in place of
a bit mask of an integer type. Each value takes one bit whose number equals the value itself, so
the enumerators need no values written as powers of two. The operators of set algebra compute
the union, the intersection, the symmetric difference and the difference of sets, and the values
a set holds are iterated as a range. Every operation on a set can run both at run time and at
compile time.

- Header: `#include <scl/utility/flags.h>`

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

## Semantics

### Template parameters

- **Enumeration.** The parameter `Enum` is constrained by the concept
  [`scl::concepts::enum_type`](../concepts/type_category.md), so a scoped and an unscoped
  enumeration are both accepted. The type `Enum` must carry neither `const` nor `volatile`, so
  a program that names a type such as `scl::flags<permission const>` does not compile. A set uses
  only the numeric values of the type `Enum`, so the behaviour of the set does not depend on
  the kind of the enumeration.
- **Width.** The parameter `BitCount` sets the width of the set, the greatest number of values it
  can hold. The width is 32 by default. For example, a set of the type `scl::flags<permission, 4>`
  can hold the values from `0` to `3`. For an enumeration without enumerators, the width may be 0.
  Such a set holds no value, so the member function `any()` returns `false`, the member function
  `none()` returns `true`, and the member function `size()` returns 0.
- **Greatest width.** The width cannot exceed the greatest value of `std::size_t` minus 63. When
  the width is greater, the build fails where the class template is first instantiated with that
  width, and the message of the error reads
  `scl::flags: BitCount leaves no room to round up to whole words in std::size_t`.
- **Size and alignment.** The bits of a set are kept in an array of 32-bit integers, and in an array
  of 64-bit integers where the width exceeds 32 and the type `std::size_t` has 64 bits. For a width
  of at least 1 the size of a set is therefore the size of one integer multiplied by the number of
  integers its width needs, and the alignment of a set is the alignment of that integer. For
  example, a set of the type `scl::flags<permission, 100>` takes 16 bytes whether the type
  `std::size_t` has 64 bits or 32 bits. The size and the alignment of a set for each width are
  given in the table:

  | Width | 64-bit `std::size_t` | 32-bit `std::size_t` |
  |---|---|---|
  | from 1 to 32 | 4 bytes, alignment 4 | 4 bytes, alignment 4 |
  | from 33 to 64 | 8 bytes, alignment 8 | 8 bytes, alignment 4 |
  | `N` above 64 | `8 * ((N + 63) / 64)` bytes, alignment 8 | `4 * ((N + 31) / 32)` bytes, alignment 4 |

  The width of the integers that hold the bits was chosen from the measurements given on the page
  [Flags Benchmarks](benchmark.md).

### Requirement on the enumeration

- **Range of the enumerators.** The value of every enumerator of `Enum` must lie in the range from
  `0` to `BitCount - 1`. For example, an enumerator `invalid = -1` breaks the requirement at any
  width, and an enumerator `count` whose value is the number of the other enumerators breaks it at
  every width not greater than the value of `count`.
- **Check at compile time.** The requirement is checked at compile time when the compiler and
  the standard library support the static reflection of C++26 and the compiler supports the message
  of `static_assert` computed in constant evaluation. A program that breaks the requirement then
  fails to build, and the message of the error gives the cause:

  | Message | Cause |
  |---|---|
  | `scl::flags: an enumerator of Enum has a negative value` | an enumerator has a negative value |
  | `scl::flags: BitCount must be at least N` | the enumerators need the width `N`, which is greater than `BitCount` |
  | `scl::flags: an enumerator of Enum exceeds every width` | the value of an enumerator fits no set |

- **Point of the check.** The check runs where the class template is first instantiated with that
  enumeration and that width, for example where an object of the set type is first created, and
  covers only the enumerators declared before that point. The alias declaration
  `using permissions = scl::flags<permission>;` is not such a point, since the template is not
  instantiated there. When the enumeration is declared at the point of instantiation without its
  list of enumerators, as in `enum class E : int;`, the enumerators of its later definition are not
  checked.
- **Without the check.** Unless both features are supported, the requirement is not checked, so
  an enumerator out of range is detected only by a call that receives it. Such an enumerator can be
  detected at compile time as well, as described below in the item "Set of all the values".
- **Same layout.** The check adds no data and no step at run time, so a set has the same layout with
  and without the check.

### `SCL_HAS_FLAGS_ALL`

- **Value.** The static member function `all()` and the operator `~` are declared only when
  the macro expands to `1`. The macro expands to `1` when the compiler and the standard library
  support the static reflection of C++26 (the macro `__cpp_lib_reflection` is defined), since only
  reflection lists the enumerators. Otherwise the macro expands to `0`.
- **Testing the macro.** The macro is always defined, so a program should test it with `#if` rather
  than `#ifdef`.

### Member types

The member types of a set name these types:

| Member type | Type |
|---|---|
| `enum_type` | `Enum`, the enumeration of the set |
| `value_type` | `Enum`, the type of the values iteration yields |
| `size_type` | `std::size_t`, the type the member functions `size()` and `capacity()` return |
| `difference_type` | `std::ptrdiff_t`, the type of a distance between two iterators |
| `iterator`, `const_iterator` | one iterator type |
| `reverse_iterator`, `const_reverse_iterator` | `std::reverse_iterator<const_iterator>` |

- **The name `enum_type`.** The member type `enum_type` shares its name with the concept
  `scl::concepts::enum_type` but is not that concept.
- **One iterator type.** The types `iterator` and `const_iterator` are one type. The reason is given
  in the section [Iteration](#iteration).

### Bit of a value

- **Number of the bit.** The value of an enumerator gives the number of its bit. For example,
  the enumerators `read`, `write`, `execute` and `remove` of the enumeration `permission` in
  the examples below have the values from `0` to `3` and take the first four bits.
- **Value in range.** A value is in range when it is not negative and is less than `BitCount`.
- **Value without an enumerator.** A set also accepts a value that has no enumerator, such as
  the result of the cast `static_cast<permission>(5)`, when that value is in range.

### Value out of range

- **Rejection.** A value out of range is an error of the program, so every member function and every
  operator that takes a value of the type `Enum` rejects such a value. For example, the call
  `set.contains(value)` returns `false` for a value the set does not hold, while for a value out of
  range it returns no result.
- **Outcome of the call.** The outcome depends on where the call runs:

  | Where the call runs | Outcome |
  |---|---|
  | in constant evaluation | the call is not a constant expression, so a program that makes such a call where a constant expression is required, for example in the initializer of a `constexpr` variable, does not compile |
  | at run time | the call throws `std::out_of_range` |
  | at run time, when [`SCL_HAS_EXCEPTIONS`](../preprocessor/exceptions.md) is `0` | the call ends the program through `std::abort()` |

- **List of values.** The member functions `all_of`, `any_of` and `none_of` reject a value out of
  range in any position of the argument list, even when the earlier values already decide
  the result.
- **Source of the value.** A value out of range comes, for example, from a `static_cast` or from
  an enumerator that breaks the requirement on the enumeration and was not checked at compile time.
- **Set of all the values.** Even without the check, a new enumerator out of range can be detected
  at compile time when a set of all the values of the enumeration is declared `constexpr` beside
  the enumeration and every new enumerator is added to that set. The build then fails as soon as
  an enumerator out of range is added to the set. The constant `all_permissions` in the examples
  below is declared this way.

### Construction

- **Empty set.** The default constructor builds an empty set. The expression `scl::flags<Enum>{}`
  also builds an empty set through the default constructor.
- **Set of values.** The constructor `flags(Values... values)` builds a set of the given values, for
  example `scl::flags<permission>{permission::read, permission::write}`.
- **Type of the arguments.** Every argument of the constructor must have the type `Enum`. So a call
  does not compile when an argument is an integer or a value of another enumeration.
- **Explicit type of the set.** The type `Enum` is not deduced from the arguments, so the type of
  the set is spelled out. For example, the expression `scl::flags{permission::read}` does not
  compile.
- **The expression `A | B`.** When `A` and `B` are enumerators of `Enum`, the expression `A | B`
  does not build a set of two values. For an unscoped enumeration the expression yields an integer,
  and no constructor takes an integer, so `scl::flags<Enum>{A | B}` does not compile. For a scoped
  enumeration the expression `A | B` itself does not compile. So a set of two values is written
  `scl::flags<Enum>{A, B}`.
- **An operator `|` declared by the program.** When the program declares an operator `|` that
  returns the enumeration, as for a bit mask, the expression `A | B` yields one value of
  the enumeration. The set then holds that one value rather than the values `A` and `B`.
- **One value.** The constructor is not declared `explicit`, so one value converts to a set
  implicitly. For example, a function that takes a set also takes one value, and the comparison
  `set == value` is true when the set holds that value alone.

### Queries

The queries on a set `set` return these results:

| Query | Result |
|---|---|
| `set[value]`, `set.contains(value)` | `true` when the set holds the value `value` |
| `set.all_of(a, b, ...)` | `true` when the set holds every one of the values |
| `set.any_of(a, b, ...)` | `true` when the set holds at least one of the values |
| `set.none_of(a, b, ...)` | `true` when the set holds none of the values |
| `set.all_of(other)` | `true` when the set `other` is a subset of the set `set` |
| `set.any_of(other)` | `true` when the sets intersect |
| `set.none_of(other)` | `true` when the sets do not intersect |
| `set.any()`, `static_cast<bool>(set)` | `true` when the set holds at least one value |
| `set.none()`, `set.empty()` | `true` when the set is empty |
| `set.size()` | the number of the values the set holds |
| `set.capacity()` | the width `BitCount` |

- **Call without arguments.** The calls `all_of()` and `none_of()` without arguments return `true`,
  and the call `any_of()` without arguments returns `false`.
- **Query about another set.** The queries that take another set throw no exception, since a set
  holds no value out of range.
- **Conversion to `bool`.** The conversion is declared `explicit`. So a set converts to `bool` in
  a condition, such as `if (set)`, but does not convert implicitly, as in the initialization
  `bool held = set;`.
- **All the values of the enumeration.** The static member function `all()` returns the set of
  the values of every enumerator of `Enum`. Enumerators of equal value share one bit, and a value
  without an enumerator is not in the result. So the call `set.all_of(set.all())` returns `true`
  exactly when the set `set` holds the values of all the enumerators.
- **Defining the enumeration.** A program should define the enumeration with its list of enumerators
  before the first call to `all()`. When the translation unit holds only a declaration of
  the enumeration without that list, as in `enum class E : int;`, the call `all()` does not compile.
- **Without the function `all()`.** When the macro `SCL_HAS_FLAGS_ALL` expands to `0`, a program
  should declare a set of all the values `every` and call `set.all_of(every)`.

### Set algebra

The operators on the sets `a` and `b` return these sets:

| Operator | Result |
|---|---|
| `a \| b` | the union |
| `a & b` | the intersection |
| `a ^ b` | the symmetric difference |
| `a - b` | the difference |
| `~a` | the complement, when the macro `SCL_HAS_FLAGS_ALL` expands to `1` |

- **Value as the right operand.** The right operand can be one value of the type `Enum`, and it
  counts as a set of that one value. A value out of range in the right operand is rejected, as
  described above in the section "Value out of range".
- **Left operand.** The operators are declared as member functions, so the left operand must be
  a set. For example, the expression `permission::write | set` does not compile.
- **Complement.** The expression `~set` returns the values of the enumerators that the set `set`
  does not hold, that is, the difference `set.all() - set`. So the complement holds no value without
  an enumerator, even when the enumerators are fewer than `BitCount` or leave gaps between their
  values. For example, for a set `set` that holds a value without an enumerator, `~~set` differs
  from `set`.
- **Without the operator `~`.** When the macro `SCL_HAS_FLAGS_ALL` expands to `0`, a program should
  compute the complement of a set `set` as the difference `every - set`, where `every` is a set of
  all the values the program declares.

### Modification

- **Compound operators.** The operators `|=`, `&=`, `^=` and `-=` modify the left operand and return
  a reference to it. The right operand can be a set or one value of the type `Enum`.
- **Clearing.** The member function `clear()` removes every value and throws no exception.

### Iteration

- **Range.** A set is a bidirectional range and satisfies the concepts
  `std::ranges::bidirectional_range` and `std::ranges::sized_range`. So a set can be passed to
  the views of the header `<ranges>` and to the algorithms of the namespace `std::ranges`.
- **Order.** Iteration yields the values the set holds as `Enum` in ascending order. The member
  functions `cbegin()` and `cend()` return the same iterators as `begin()` and `end()`.
- **Reverse order.** The member function `rbegin()` returns a reverse iterator to the greatest value
  the set holds, and the member function `rend()` returns a reverse iterator past the least one.
  The reverse iterators yield the values in descending order. The member functions `crbegin()` and
  `crend()` return the same reverse iterators as `rbegin()` and `rend()`.
- **Dereference.** Dereferencing an iterator returns a value rather than a reference into the set.
  So the set cannot be modified through an iterator, and the types `iterator` and `const_iterator`
  are one type.
- **Member types of the iterator.** The member types `value_type` and `reference` of the iterator
  name `Enum`, the member type `pointer` names `void`, and the member type `difference_type` names
  `std::ptrdiff_t`.
- **Category.** The iterator satisfies the concept `std::bidirectional_iterator`, and its member
  types `iterator_concept` and `iterator_category` name `std::bidirectional_iterator_tag`. So
  a function that reads the category of an iterator, such as `std::prev`, moves this iterator
  backward correctly.
- **Reference to `*it`.** Through the member type `iterator_category` the iterator is placed in
  the category Cpp17BidirectionalIterator, whose requirements the standard sets apart from
  the concepts. Those requirements demand that the dereference return a reference, while
  the dereference of this iterator returns a value. So the iterator should not be passed to
  an algorithm that keeps a reference or a pointer to `*it`.
- **Validity.** Any change of the set invalidates all the iterators of that set, since an iterator
  may then stand at a value the set no longer holds. The end of the lifetime of the set invalidates
  them as well, since an iterator keeps a pointer to its set.
- **Default iterator.** An iterator built by the default constructor belongs to no set. Such
  an iterator can only be compared with another such iterator, copied, assigned and destroyed.

### Comparison

- **Equality.** Two sets are equal when they hold the same values. The operator `!=` is the negation
  of the operator `==`.
- **No order.** The operator `<=>` is not declared, since inclusion of sets is a partial order that
  the member function `all_of(other)` already checks, and an order by bits means nothing for
  an enumeration.

## Examples

Declaring the enumeration and the type of a set of its values:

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

Declaring the set of all the values, so that the build fails as soon as an enumerator out of range
is added to it:

<!-- snippet: example/flags/common/flags_common_example.cpp universe -->
```cpp
constexpr permissions all_permissions{
    permission::read, permission::write, permission::execute, permission::remove};
```

Choosing the width of the set:

<!-- snippet: example/flags/common/flags_common_example.cpp width -->
```cpp
using small_permissions = scl::flags<permission, 4>;

static_assert(small_permissions::capacity() == 4);
static_assert(permissions::capacity() == 32);
```

Asking whether a set holds given values or the values of another set:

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

Passing one value where a set is expected:

<!-- snippet: example/flags/common/flags_common_example.cpp convert -->
```cpp
constexpr bool allows(permissions held, permissions required) { return held.all_of(required); }

static_assert(allows(granted, permission::read));
static_assert(permissions{permission::read} == permission::read);
static_assert(granted != permission::read);
```

Combining sets:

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

The set of all the values and the complement, when the macro `SCL_HAS_FLAGS_ALL` expands to `1`:

<!-- snippet: example/flags/common/flags_common_example.cpp all -->
```cpp
#if SCL_HAS_FLAGS_ALL
static_assert(permissions::all() == all_permissions);
static_assert(~granted == permissions{permission::execute, permission::remove});
#endif
```

Iterating the values a set holds in both directions:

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

## See also

- [`example/flags/common/flags_common_example.cpp`](../../../../example/flags/common/flags_common_example.cpp)

---

Next: [Flags Benchmarks](benchmark.md) | [Back to the group](index.md) |
[Back to the main page](../Main.md)
