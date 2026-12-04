#pragma once

/**
 * @file
 * @brief The tag that forces an expression to be computed during compilation.
 * @ingroup scl_utility_type_traits
 */

namespace scl
{
    /**
     * @brief Type of the tag @ref scl::constant_evaluated.
     * @ingroup scl_utility_type_traits
     *
     * The expression `expr | scl::constant_evaluated` calls an immediate function, declared
     * `consteval`, so the expression `expr` is a constant evaluation at the place where it is
     * written, and its value is computed during compilation. The call
     * `scl::constant_evaluated(expr)` has the same meaning and stays unambiguous where
     * the namespace of the operand declares an `operator|` taking that operand on the left and any
     * right operand. A function called in `expr` stays `constexpr` and is called at run time
     * elsewhere.
     *
     * The guarantee relies on the rule of the standard that the arguments of an immediate
     * invocation are evaluated as a constant evaluation. GCC 14 releases without the fix of GCC bug
     * 119150 (https://gcc.gnu.org/bugzilla/show_bug.cgi?id=119150) break this rule and may evaluate
     * the operand as an ordinary expression, where `std::is_constant_evaluated()` returns `false`.
     * A function that chooses its branch by that call then takes the branch meant for run time,
     * computed during compilation where it can be and at run time otherwise.
     *
     * @snippet type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp value
     */
    struct constant_evaluated_t
    {
        explicit constexpr constant_evaluated_t() noexcept = default;

        template <typename Value>
        [[nodiscard]]
        consteval Value operator()(Value value) const noexcept
        {
            return value;
        }

        template <typename Value>
        [[nodiscard]]
        friend consteval Value operator|(
            Value value, [[maybe_unused]] ::scl::constant_evaluated_t const tag) noexcept
        {
            return value;
        }
    };

    /**
     * @brief The tag that forces an expression to be computed during compilation.
     * @ingroup scl_utility_type_traits
     *
     * @snippet type_traits/constant_evaluated/type_traits_constant_evaluated_example.cpp value
     */
    inline constexpr ::scl::constant_evaluated_t constant_evaluated{};
} // namespace scl

// =============================================================================
// Documentation
// =============================================================================

/**
 * @fn scl::constant_evaluated_t::constant_evaluated_t()
 * @brief Creates the tag.
 *
 * The constructor is `explicit`, so a tag is written by its name @ref scl::constant_evaluated
 * rather than as `{}`.
 */

/**
 * @fn scl::constant_evaluated_t::operator()(Value value) const
 * @brief Returns @p value, computed during compilation.
 *
 * The call `scl::constant_evaluated(expr)` has the meaning of `expr | scl::constant_evaluated`,
 * with the same requirement on the argument the operator `|` states. The parentheses of the call
 * bound the argument, so precedence does not affect it. The call names this member of the tag, so
 * lookup never reaches an `operator|` declared in the namespace of the argument.
 *
 * @tparam Value  Type of the value, deduced from the argument taken by value.
 * @param  value  Value of the argument.
 * @return @p value.
 */

/**
 * @fn scl::constant_evaluated_t::operator|(Value value, ::scl::constant_evaluated_t const tag)
 * @brief Returns @p value, computed during compilation.
 *
 * The operator is an immediate function, so each call of it is a constant expression. The left
 * operand is required to be a constant expression where the tag is written. An operand that is not
 * one, such as a parameter of the enclosing function, makes the program ill-formed in an ordinary
 * function and in a templated function without `constexpr`. A lambda expression and a templated
 * function declared `constexpr`, such as a function template or a member function of a class
 * template, become immediate functions on some compilers when they hold such an operand and are
 * refused on the others, so such a use is not supported.
 *
 * @tparam Value  Type of the value, deduced from the left operand taken by value.
 * @param  value  Value of the left operand.
 * @param  tag    The tag @ref scl::constant_evaluated.
 * @return @p value.
 */
