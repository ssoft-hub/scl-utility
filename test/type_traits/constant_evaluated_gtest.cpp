#include <gtest_utils.h>

#include <scl/utility/type_traits/constant_evaluated.h>

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>

/**
 * @file
 * @brief Tests of the tag scl::constant_evaluated: the value and the type of the expression it
 *        marks and the evaluation of that expression during compilation.
 */

namespace
{
    /**
     * Returns whether the call is a constant evaluation.
     */
    constexpr bool is_constant_call() noexcept { return ::std::is_constant_evaluated(); }

    /**
     * An ordinary constexpr function that returns the length of @p text.
     */
    constexpr ::std::size_t length_of(::std::string_view const text) noexcept
    {
        return text.size();
    }

    /**
     * Whether the compiler is GCC 14, whose releases without the fix of GCC bug 119150
     * (https://gcc.gnu.org/bugzilla/show_bug.cgi?id=119150) may evaluate the operand of the tag as
     * an ordinary expression, as the page of the tag states.
     */
#if defined(__GNUC__) && !defined(__clang__) && __GNUC__ == 14
    constexpr bool gcc_14_defect = true;
#else
    constexpr bool gcc_14_defect = false;
#endif

    /**
     * A constant of type `int`.
     */
    constexpr int answer = 42;

    /**
     * Returns a reference to a constant of type `int`.
     */
    constexpr int const & answer_ref() noexcept { return answer; }

    /**
     * An array of constants of type `int`.
     */
    constexpr int digits[] = {1, 2, 3};

    /**
     * Takes an object of @p Type.
     */
    template <typename Type>
    void take(Type) noexcept;

    /**
     * Satisfied when an object of @p Type is copy-initialised from empty braces.
     */
    template <typename Type>
    concept initialised_from_braces = requires { take<Type>({}); };

    /**
     * Returns @p value, read at run time through a volatile object.
     */
    int run_time_value(int const value) noexcept
    {
        int volatile copy = value;
        return copy;
    }
} // namespace

namespace
{
    namespace pipes
    {
        /**
         * A type whose namespace declares an operator | taking it on the left and any right
         * operand.
         */
        struct source
        {
            int value;
        };

        /**
         * Takes any right operand, as a library of pipes declares it.
         */
        template <typename Right>
        constexpr int operator|(source const left, [[maybe_unused]] Right const & right) noexcept
        {
            return left.value;
        }
    } // namespace pipes

    /**
     * Satisfied when `|` takes @p Left and @p Right.
     */
    template <typename Left, typename Right>
    concept piped = requires(Left const & left, Right const & right) { left | right; };
} // namespace

/**
 * @test In a context that is not constant, the call `std::is_constant_evaluated()` inside the left
 *       operand of `expr | scl::constant_evaluated` returns `true`.
 */
TEST(ConstantEvaluatedTest, EvaluatesDuringCompilation)
{
    if (gcc_14_defect)
        GTEST_SKIP() << "GCC 14 may evaluate the operand as an ordinary expression";
    // The variable is not const, because the initialiser of a const variable of integral type is
    // constant-evaluated anyway.
    bool tagged = is_constant_call() | ::scl::constant_evaluated;
    EXPECT_TRUE(tagged);
}

/**
 * @test `expr | scl::constant_evaluated` has the value of `expr`.
 */
TEST(ConstantEvaluatedTest, KeepsTheValue)
{
    STATIC_EXPECT_EQ(length_of("start") | ::scl::constant_evaluated, 5U);
    STATIC_EXPECT_EQ(::std::uint8_t{7} | ::scl::constant_evaluated, 7U);
    STATIC_EXPECT_EQ(answer_ref() | ::scl::constant_evaluated, answer);
}

/**
 * @test `expr | scl::constant_evaluated` has the type `std::decay_t<decltype((expr))>`: a value,
 *       a constant and a reference give the type without cv-qualifiers and reference, an array and
 *       a function give a pointer.
 */
TEST(ConstantEvaluatedTest, TakesTheOperandByValue)
{
    using value_result = decltype(length_of("start") | ::scl::constant_evaluated);
    using constant_result = decltype(answer | ::scl::constant_evaluated);
    using reference_result = decltype(answer_ref() | ::scl::constant_evaluated);
    using array_result = decltype(digits | ::scl::constant_evaluated);
    using function_result = decltype(length_of | ::scl::constant_evaluated);
    STATIC_EXPECT_TRUE((::std::is_same_v<value_result, ::std::size_t>));
    STATIC_EXPECT_TRUE((::std::is_same_v<constant_result, int>));
    STATIC_EXPECT_TRUE((::std::is_same_v<reference_result, int>));
    STATIC_EXPECT_TRUE((::std::is_same_v<array_result, int const *>));
    STATIC_EXPECT_TRUE((::std::is_same_v<function_result, decltype(&length_of)>));
}

/**
 * @test A constexpr function computed through the tag in one place is called at run time with a
 *       value known only then in another place of the same function.
 */
TEST(ConstantEvaluatedTest, LeavesTheFunctionCallableAtRunTime)
{
    auto const offset = static_cast<::std::size_t>(run_time_value(1));
    ::std::size_t const tagged = length_of("start") | ::scl::constant_evaluated;
    ::std::size_t const at_run_time = length_of(::std::string_view{"start"}.substr(offset));
    EXPECT_EQ(tagged, 5U);
    EXPECT_EQ(at_run_time, 4U);
}

/**
 * @test The tag is an object of the type scl::constant_evaluated_t, written by its name rather than
 *       as `{}`, because the default constructor of the type is explicit.
 */
TEST(ConstantEvaluatedTest, TagIsWrittenByItsName)
{
    STATIC_EXPECT_TRUE(
        (::std::is_same_v<decltype(::scl::constant_evaluated), ::scl::constant_evaluated_t const>));
    STATIC_EXPECT_TRUE(::std::is_default_constructible_v<::scl::constant_evaluated_t>);
    STATIC_EXPECT_FALSE(initialised_from_braces<::scl::constant_evaluated_t>);
}

/**
 * @test The call scl::constant_evaluated(expr) is a constant evaluation of expr with the value and
 *       the type `expr | scl::constant_evaluated` has.
 */
TEST(ConstantEvaluatedTest, CallFormEvaluatesDuringCompilation)
{
    if (gcc_14_defect)
        GTEST_SKIP() << "GCC 14 may evaluate the operand as an ordinary expression";
    // The variable is not const, because the initialiser of a const variable of integral type is
    // constant-evaluated anyway.
    bool called = ::scl::constant_evaluated(is_constant_call());
    EXPECT_TRUE(called);
    STATIC_EXPECT_TRUE(
        (::std::is_same_v<decltype(::scl::constant_evaluated(length_of("start"))), ::std::size_t>));
    STATIC_EXPECT_EQ(::scl::constant_evaluated(length_of("start")), 5U);
}

/**
 * @test A generic operator | in the namespace of the operand makes the operator form ambiguous,
 *       and the call form computes the value all the same.
 */
TEST(ConstantEvaluatedTest, CallFormResolvesAnAmbiguousOperator)
{
    STATIC_EXPECT_FALSE((piped<pipes::source, ::scl::constant_evaluated_t>));
    STATIC_EXPECT_EQ(::scl::constant_evaluated(pipes::source{3}).value, 3);
}
