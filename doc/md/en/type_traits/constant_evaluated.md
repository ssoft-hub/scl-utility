# Computing an expression during compilation

The tag `scl::constant_evaluated` guarantees that an expression is computed during compilation,
while the function it calls remains an ordinary `constexpr` function. The expression
`expr | scl::constant_evaluated` is a constant evaluation of `expr`, so its value is known as soon
as the program compiles.

A call of a `constexpr` function outside a constant context may run at run time unless it is folded
during compilation. A constant context, such as a `constexpr` variable declared apart, guarantees
computation during compilation, and a `consteval` function guarantees it as well but cannot be
called at run time. The guarantee of the tag covers only the expression it stands on, so the same
function is still called at run time with values that become known only then.

- Header: `#include <scl/utility/type_traits/constant_evaluated.h>`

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

## Semantics

### Evaluation

- **Constant evaluation.** The operator `|` of the tag is declared `consteval`, so every call of it
  is a constant expression, and the left operand is computed during compilation.
- **`std::is_constant_evaluated()`.** The call `std::is_constant_evaluated()` inside the left
  operand returns `true`, except with the compiler defect below.
- **Compiler defect.** By the rule of the standard the arguments of an immediate invocation are
  evaluated as a constant evaluation. GCC 14 releases without the fix of
  [GCC bug 119150](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=119150) break this rule and may
  evaluate the operand as an ordinary expression. The call `std::is_constant_evaluated()` inside
  the operand then returns `false`, so a function that chooses its branch by that call takes
  the branch meant for run time. That branch is computed during compilation where it can be and at
  run time otherwise, so the guarantee of the tag does not hold with such a compiler.

### Result

The expression `expr | scl::constant_evaluated` has the value of `expr`. Its type is
`std::decay_t<decltype((expr))>`, because the operand is taken by value:

| Type of `expr` | Type of the result |
|---|---|
| `T`, `T const`, `T &`, `T const &` | `T` |
| array `T[N]` | pointer `T *` |
| function `R(Args...)` | pointer `R (*)(Args...)` |

### Operand

The left operand has to be a constant expression at the place where the tag is written:

| Operand | Result |
|---|---|
| a constant expression | its value is computed during compilation |
| not a constant expression in an ordinary function or in a templated function without `constexpr` | the program does not compile |
| not a constant expression in a templated function declared `constexpr` or in a lambda expression | the enclosing function becomes `consteval` on some compilers and does not compile on the others |
| the same, called with a value known only at run time | the program does not compile on any compiler |

- **Supported use.** The module supports the tag only on an operand that is constant where it is
  written, because the third row differs between compilers.
- **Templated function.** Function templates, member functions of class templates and the like are
  templated functions.

### Precedence

- **Higher precedence.** Operators of higher precedence, such as `==`, `+` and `&`, bind before `|`,
  so they fall into its left operand, and a part of a larger expression is put in parentheses, as in
  `ipv4(text) == (ipv4("192.168.0.1") | scl::constant_evaluated)`.
- **Lower precedence.** The operators `?:`, `&&`, `||` and assignment leave only their last operand
  under the tag. In `flag ? a : b | scl::constant_evaluated` only `b` is computed during
  compilation.
- **Run-time part.** An expression whose tag stands on a part known only at run time does not
  compile.

### Call

The call `scl::constant_evaluated(expr)` has the meaning of `expr | scl::constant_evaluated`, with
the same evaluation, result and requirement on the operand. The parentheses of the call bound
the operand, so precedence does not affect it. The call names the member `operator()` of the tag, so
lookup never reaches an `operator|` declared in the namespace of the operand.

### Other operators `|`

- **Ambiguity.** A type whose namespace declares an `operator|` that takes this type on the left and
  any right operand makes `x | scl::constant_evaluated` ambiguous, and the expression does not
  compile.
- **Solution.** The call `scl::constant_evaluated(x)` stays unambiguous for such a type, so it is
  written in place of the operator `|`.

### Where the tag changes nothing

An initialiser that is a constant expression is computed during compilation without the tag in these
places:

| Initialiser of | Computed during compilation without the tag |
|---|---|
| a `constexpr` variable | yes |
| a `const` variable of an integral or enumeration type | yes |
| a variable with static or thread storage duration | yes |
| a local reference | depends on the compiler |
| a local variable of another kind, such as `double const` or a variable without `const` | no |

The tag is therefore needed for an initialiser of the last two rows and for an expression used as
an operand, an argument or a return value.

### Tag

- **Object and type.** The object `scl::constant_evaluated` is the tag of the type
  `scl::constant_evaluated_t`.
- **Explicit constructor.** The default constructor of the type is `explicit`, so the tag is written
  by its name rather than as `{}`.

## Examples

An ordinary `constexpr` function:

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

Its value is computed during compilation inside a function called at run time, beside a call of
the same function with a value known only then:

<!-- snippet: example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp value -->
```cpp
static bool is_gateway(std::string_view const text)
{
    return ipv4(text) == (ipv4("192.168.0.1") | scl::constant_evaluated);
}
```

The call `std::is_constant_evaluated()` returns `true` on the left of the tag, while the same call
outside it returns `false`:

<!-- snippet: example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp check -->
```cpp
constexpr bool computed_during_compilation() noexcept { return std::is_constant_evaluated(); }

static bool checked_at_run_time()
{
    return computed_during_compilation() | scl::constant_evaluated;
}
```

The call form for a type whose namespace declares an `operator|` taking that type on the left and
any right operand:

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

## See also

- [`example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp`](../../../../example/type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp)

---

Previous: [Finding the signature of a callable type](signature.md) | [Back to the group](index.md) |
[Back to the main page](../Main.md)
