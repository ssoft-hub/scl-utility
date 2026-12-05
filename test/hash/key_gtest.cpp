#include <gtest_utils.h>

#include "hash_test_ranges.h"

#include <scl/utility/hash/djb2.h>
#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>
#include <scl/utility/hash/siphash.h>

#include <array>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

using namespace ::std::string_view_literals;

/**
 * @file
 * @brief Tests of the class template scl::hash::key, the concept scl::hash::concepts::byte_hasher
 *        and the specialisation std::hash<scl::hash::key<Hasher>>: building a key, comparing it,
 *        converting it, and using it as a case label, the key of a container and a template
 *        argument.
 */

namespace
{
    /**
     * A hasher of the caller's own that gives the length of the text, so the values of its keys are
     * known without computing a hash.
     */
    struct length_hasher
    {
        using result_type = ::std::uint64_t;

        [[nodiscard]]
        constexpr result_type operator()(::std::string_view const text) const noexcept
        {
            return text.size();
        }
    };

    /**
     * A type with an integer member type `result_type` and no call operator.
     */
    struct hasher_without_call
    {
        using result_type = ::std::uint64_t;
    };

    /**
     * A type whose call operator returns a type other than its member type `result_type`.
     */
    struct hasher_with_other_result
    {
        using result_type = ::std::uint64_t;

        [[nodiscard]]
        constexpr ::std::uint32_t operator()(::std::string_view) const noexcept
        {
            return 0;
        }
    };

    /**
     * A type whose only call operator is not constant.
     */
    struct hasher_with_mutable_call
    {
        using result_type = ::std::uint64_t;

        [[nodiscard]]
        constexpr result_type operator()(::std::string_view const text) noexcept
        {
            return text.size();
        }
    };

    /**
     * A type whose member type `result_type` is not an integer type.
     */
    struct hasher_with_floating_result
    {
        using result_type = double;

        [[nodiscard]]
        constexpr result_type operator()(::std::string_view const text) const noexcept
        {
            return static_cast<double>(text.size());
        }
    };

    /**
     * A type that cannot be default-initialised.
     */
    struct hasher_without_default
    {
        using result_type = ::std::uint64_t;

        explicit hasher_without_default(int) noexcept {}

        [[nodiscard]]
        constexpr result_type operator()(::std::string_view const text) const noexcept
        {
            return text.size();
        }
    };

    /**
     * A hasher whose default constructor may throw.
     */
    struct throwing_init_hasher
    {
        using result_type = ::std::uint64_t;

        throwing_init_hasher() noexcept(false) {}

        [[nodiscard]]
        constexpr result_type operator()(::std::string_view const text) const noexcept
        {
            return text.size();
        }
    };

    /**
     * Satisfied when a key of @p Hasher is built from an argument of @p Range.
     */
    template <typename Hasher, typename Range>
    concept key_takes = ::std::constructible_from<::scl::hash::key<Hasher>, Range>;

    /**
     * Satisfied when the type scl::hash::key<Hasher> can be named.
     */
    template <typename Hasher>
    concept key_is_named = requires { typename ::scl::hash::key<Hasher>; };

    /**
     * Satisfied when any of `==`, `!=`, `<`, `<=`, `>`, `>=` and `<=>` takes @p Left and @p Right.
     */
    template <typename Left, typename Right>
    concept compares_with = requires(Left const & left, Right const & right) { left == right; } ||
        requires(Left const & left, Right const & right) { left != right; } ||
        requires(Left const & left, Right const & right) { left < right; } ||
        requires(Left const & left, Right const & right) { left <= right; } ||
        requires(Left const & left, Right const & right) { left > right; } ||
        requires(Left const & left, Right const & right) { left >= right; } ||
        requires(Left const & left, Right const & right) { left <=> right; };

    /**
     * Satisfied when `==` takes @p Left and @p Right.
     */
    template <typename Left, typename Right>
    concept equality_with = requires(Left const & left, Right const & right) { left == right; };

    /**
     * An unscoped enumeration, whose enumerator converts to an integer.
     */
    enum compared_colour
    {
        compared_red
    };

    /**
     * A class derived from the default key.
     */
    struct derived_key : ::scl::hash::key<>
    {
        constexpr explicit derived_key(::std::string_view const text)
            : ::scl::hash::key<>{text}
        {}
    };

    /**
     * A class that converts to an integer.
     */
    struct converts_to_integer
    {
        [[nodiscard]]
        constexpr operator ::std::uint64_t() const noexcept
        {
            return 1;
        }
    };

    /**
     * A class that converts to the default key.
     */
    struct converts_to_key
    {
        [[nodiscard]]
        constexpr operator ::scl::hash::key<>() const noexcept
        {
            return ::scl::hash::key<>{"a"sv};
        }
    };

    /**
     * A class that converts to an integer and declares a comparison of its own with the default
     * key.
     */
    struct named_identifier
    {
        [[nodiscard]]
        constexpr operator ::std::uint64_t() const noexcept
        {
            return 1;
        }

        [[nodiscard]]
        friend constexpr bool operator==(named_identifier const &, ::scl::hash::key<> const &) noexcept
        {
            return true;
        }
    };

    /**
     * Returns the code of @p text, choosing it by a `switch` statement on a key of length_hasher.
     */
    int length_code_of(::std::string_view const text)
    {
        switch (::scl::hash::key<length_hasher>{text})
        {
        case ::scl::hash::key<length_hasher>{"ab"sv}:
            return 2;
        default:
            return 0;
        }
    }

    /**
     * A class template whose instantiations are told apart by a key.
     */
    template <::scl::hash::key<> Key>
    struct tagged
    {
        static constexpr ::scl::hash::key<> id = Key;
    };

    /**
     * A class template whose instantiations are told apart by a key of the hasher length_hasher.
     */
    template <::scl::hash::key<length_hasher> Key>
    struct measured
    {};

    /**
     * Returns the code of @p command, choosing it by a `switch` statement on a key.
     */
    int code_of(::std::string_view const command)
    {
        switch (::scl::hash::key<>{command})
        {
        case ::scl::hash::key<>{"start"sv}:
            return 1;
        case ::scl::hash::key<>{"stop"sv}:
            return 2;
        default:
            return 0;
        }
    }
} // namespace

/**
 * @test A key of each hasher of the group holds the value its hasher computes over the range.
 */
TEST(KeyConstructionTest, KeyHoldsTheValueItsHasherComputes)
{
    STATIC_EXPECT_EQ(
        ::scl::hash::key<::scl::hash::fnv1a_hasher>{"hello"sv}.value, ::scl::hash::fnv1a("hello"sv));
    STATIC_EXPECT_EQ(
        ::scl::hash::key<::scl::hash::djb2_hasher>{"hello"sv}.value, ::scl::hash::djb2("hello"sv));
    STATIC_EXPECT_EQ(
        ::scl::hash::key<::scl::hash::sdbm_hasher>{"hello"sv}.value, ::scl::hash::sdbm("hello"sv));
    STATIC_EXPECT_EQ(
        ::scl::hash::key<::scl::hash::jenkins_one_at_a_time_hasher>{"hello"sv}.value,
        ::scl::hash::jenkins_one_at_a_time("hello"sv));
    STATIC_EXPECT_EQ(::scl::hash::key<>{"hello"sv}.value, ::scl::hash::siphash("hello"sv));
}

/**
 * @test A key is built at run time as well as during compilation.
 */
TEST(KeyConstructionTest, KeyIsBuiltAtRunTime)
{
    ::std::string const text{"hello"};

    EXPECT_EQ(::scl::hash::key<length_hasher>{text}.value, 5U);
}

/**
 * @test The member type `value_type` of a key is the result type of its hasher.
 */
TEST(KeyConstructionTest, KeyValueTypeIsTheResultTypeOfItsHasher)
{
    STATIC_EXPECT_TRUE((
        ::std::is_same_v<::scl::hash::key<::scl::hash::fnv1a_hasher>::value_type, ::std::uint64_t>));
    STATIC_EXPECT_TRUE(
        (::std::is_same_v<::scl::hash::key<::scl::hash::djb2_hasher>::value_type, ::std::uint64_t>));
    STATIC_EXPECT_TRUE(
        (::std::is_same_v<::scl::hash::key<::scl::hash::sdbm_hasher>::value_type, ::std::uint64_t>));
    STATIC_EXPECT_TRUE((::std::is_same_v<
        ::scl::hash::key<::scl::hash::jenkins_one_at_a_time_hasher>::value_type, ::std::uint32_t>));
    STATIC_EXPECT_TRUE((::std::is_same_v<::scl::hash::key<>::value_type, ::std::uint64_t>));
}

/**
 * @test The default hasher of a key is scl::hash::siphash_hasher<>, and a key built from a range
 *       with no template argument is a key of that hasher.
 */
TEST(KeyConstructionTest, KeyHasTheDefaultHasherSiphash)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<::scl::hash::key<>::hasher_type, ::scl::hash::siphash_hasher<>>));
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(::scl::hash::key{"start"sv}), ::scl::hash::key<>>));
}

/**
 * @test A key gives one value for one text, whether it is a string view, a string or a std::array
 *       of its characters.
 */
TEST(KeyConstructionTest, KeyGivesOneValueForEverySpellingOfOneText)
{
    static constexpr ::std::array<char, 5> held{'s', 't', 'a', 'r', 't'};

    STATIC_EXPECT_EQ(::scl::hash::key<>{held}, ::scl::hash::key<>{"start"sv});
    EXPECT_EQ(::scl::hash::key<>{::std::string{"start"}}, ::scl::hash::key<>{"start"sv});
}

/**
 * @test A key refuses a bounded array.
 */
TEST(KeyConstructionTest, KeyRefusesABoundedArray)
{
    STATIC_EXPECT_FALSE((key_takes<::scl::hash::fnv1a_hasher, char const(&)[3]>));
}

/**
 * @test A key refuses a range of elements wider than one byte.
 */
TEST(KeyConstructionTest, KeyRefusesAWiderElement)
{
    STATIC_EXPECT_FALSE((key_takes<::scl::hash::fnv1a_hasher, ::std::u16string_view>));
}

/**
 * @test A key takes a range only where the constant call operator of its hasher takes it.
 */
TEST(KeyConstructionTest, KeyTakesOnlyARangeItsHasherTakes)
{
    STATIC_EXPECT_TRUE((key_takes<length_hasher, ::std::string_view>));
    STATIC_EXPECT_FALSE((key_takes<length_hasher, ::std::array<char, 5> const &>));
}

/**
 * @test The constructor of a key throws nothing where creating the hasher and its call throw
 *       nothing.
 */
TEST(KeyConstructionTest, KeyThrowsNothingWhereItsHasherThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::key<length_hasher>{"four"sv}));
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::key<>{"four"sv}));
}

/**
 * @test The constructor of a key may throw where creating the hasher may throw.
 */
TEST(KeyConstructionTest, KeyMayThrowWhereCreatingItsHasherMayThrow)
{
    STATIC_EXPECT_FALSE(noexcept(::scl::hash::key<throwing_init_hasher>{"four"sv}));
}

/**
 * @test The constructor of a key may throw where the call of its hasher may throw.
 */
TEST(KeyConstructionTest, KeyMayThrowWhereTheCallOfItsHasherMayThrow)
{
    using risky = hash_test::throwing_range<hash_test::throwing_operation::dereference>;

    STATIC_EXPECT_FALSE(noexcept(::scl::hash::key<>{::std::declval<risky &>()}));
}

/**
 * @test Two keys of one type compare by their values with `==`, `!=`, `<`, `<=`, `>` and `>=`.
 */
TEST(KeyComparisonTest, KeysOfOneTypeCompareByTheirValues)
{
    constexpr ::scl::hash::key<length_hasher> two{"ab"sv};
    constexpr ::scl::hash::key<length_hasher> three{"abc"sv};

    STATIC_EXPECT_TRUE(two == ::scl::hash::key<length_hasher>{"ab"sv});
    STATIC_EXPECT_TRUE(two != three);
    STATIC_EXPECT_TRUE(two < three);
    STATIC_EXPECT_TRUE(two <= three);
    STATIC_EXPECT_TRUE(three > two);
    STATIC_EXPECT_TRUE(three >= two);
}

/**
 * @test Two different texts with one hash value give equal keys.
 */
TEST(KeyComparisonTest, TextsOfOneHashValueGiveEqualKeys)
{
    STATIC_EXPECT_EQ(::scl::hash::key<length_hasher>{"ab"sv}, ::scl::hash::key<length_hasher>{"cd"sv});
}

/**
 * @test A key does not compare with a key of another hasher, one algorithm under another secret key
 *       included, in either order of the operands.
 */
TEST(KeyComparisonTest, KeyDoesNotCompareWithAKeyOfAnotherHasher)
{
#if defined(_MSC_VER) && !defined(__clang__)
#pragma warning(push)
// MSVC reports the object it creates for the template argument as an unused constant.
#pragma warning(disable: 5264)
#endif
    using other_key_hasher = ::scl::hash::siphash_hasher<::scl::hash::siphash_key{.k0 = 1U, .k1 = 2U}>;
#if defined(_MSC_VER) && !defined(__clang__)
#pragma warning(pop)
#endif

    STATIC_EXPECT_FALSE((compares_with<::scl::hash::key<>, ::scl::hash::key<other_key_hasher>>));
    STATIC_EXPECT_FALSE((compares_with<::scl::hash::key<other_key_hasher>, ::scl::hash::key<>>));
    STATIC_EXPECT_FALSE((compares_with<
        ::scl::hash::key<::scl::hash::fnv1a_hasher>, ::scl::hash::key<::scl::hash::djb2_hasher>>));
    STATIC_EXPECT_FALSE((compares_with<
        ::scl::hash::key<::scl::hash::djb2_hasher>, ::scl::hash::key<::scl::hash::fnv1a_hasher>>));
    STATIC_EXPECT_FALSE((compares_with<
        ::scl::hash::key<::scl::hash::fnv1a_hasher>,
        ::scl::hash::key<::scl::hash::jenkins_one_at_a_time_hasher>>));
}

/**
 * @test A key does not compare with an integer, in either order of the operands.
 */
TEST(KeyComparisonTest, KeyDoesNotCompareWithAnInteger)
{
    STATIC_EXPECT_FALSE((compares_with<::scl::hash::key<>, ::std::uint64_t>));
    STATIC_EXPECT_FALSE((compares_with<::std::uint64_t, ::scl::hash::key<>>));
    STATIC_EXPECT_FALSE((compares_with<::scl::hash::key<>, int>));
    STATIC_EXPECT_FALSE((
        compares_with<::scl::hash::key<::scl::hash::jenkins_one_at_a_time_hasher>, ::std::uint32_t>));
}

/**
 * @test A key does not compare with a floating-point number.
 */
TEST(KeyComparisonTest, KeyDoesNotCompareWithAFloatingPointNumber)
{
    STATIC_EXPECT_FALSE((compares_with<::scl::hash::key<>, double>));
}

/**
 * @test A key does not compare with an enumerator of an unscoped enumeration.
 */
TEST(KeyComparisonTest, KeyDoesNotCompareWithAnUnscopedEnumerator)
{
    STATIC_EXPECT_FALSE((compares_with<::scl::hash::key<>, compared_colour>));
}

/**
 * @test A key does not compare with an object that converts to an integer and not to the key.
 */
TEST(KeyComparisonTest, KeyDoesNotCompareWithAnObjectThatConvertsToAnInteger)
{
    STATIC_EXPECT_FALSE((compares_with<::scl::hash::key<>, converts_to_integer>));
    STATIC_EXPECT_FALSE((compares_with<converts_to_integer, ::scl::hash::key<>>));
}

/**
 * @test A key compares with an object of a derived class as with a key.
 */
TEST(KeyComparisonTest, KeyComparesWithAnObjectOfADerivedClass)
{
    STATIC_EXPECT_TRUE((equality_with<derived_key, ::scl::hash::key<>>));
    STATIC_EXPECT_TRUE(::scl::hash::key<>{"a"sv} == derived_key{"a"sv});
}

/**
 * @test A key compares with an object that converts to the key as with a key.
 */
TEST(KeyComparisonTest, KeyComparesWithAnObjectThatConvertsToTheKey)
{
    STATIC_EXPECT_TRUE(::scl::hash::key<>{"a"sv} == converts_to_key{});
}

/**
 * @test An operand that does not convert to the hash value type keeps its own comparison with
 *       a key, std::optional of the key included.
 */
TEST(KeyComparisonTest, AnOperandThatDoesNotConvertToTheValueKeepsItsComparison)
{
    STATIC_EXPECT_TRUE(
        ::scl::hash::key<>{"a"sv} == ::std::optional<::scl::hash::key<>>{::scl::hash::key<>{"a"sv}});
    STATIC_EXPECT_TRUE((equality_with<::std::optional<::scl::hash::key<>>, ::scl::hash::key<>>));
}

/**
 * @test A comparison declared for the key type itself is kept, even for an operand that converts to
 *       an integer.
 */
TEST(KeyComparisonTest, AComparisonDeclaredForTheKeyTypeIsKept)
{
    STATIC_EXPECT_TRUE(named_identifier{} == ::scl::hash::key<>{"a"sv});
}

/**
 * @test A key converts to its member type `value_type` implicitly and gives its value.
 */
TEST(KeyConversionTest, KeyConvertsToItsValueImplicitly)
{
    constexpr ::scl::hash::key<length_hasher> key{"four"sv};
    constexpr ::std::uint64_t value = key;

    STATIC_EXPECT_EQ(value, 4U);
}

/**
 * @test A key stands as the condition of a `switch` statement, and a key built from a constant
 *       stands as its case label.
 */
TEST(KeySwitchTest, KeyChoosesACaseOfASwitchStatement)
{
    EXPECT_EQ(code_of("start"), 1);
    EXPECT_EQ(code_of("stop"), 2);
    EXPECT_EQ(code_of("pause"), 0);
}

/**
 * @test A case label of a `switch` statement takes every text whose hash value equals the value of
 *       the label, a text the label was not written for included.
 */
TEST(KeySwitchTest, ACaseLabelTakesEveryTextOfItsHashValue) { EXPECT_EQ(length_code_of("zz"), 2); }

/**
 * @test The specialisation std::hash<scl::hash::key<Hasher>> returns the value of a key converted
 *       to std::size_t, during compilation as well.
 */
TEST(KeyStdHashTest, StdHashReturnsTheValueOfTheKey)
{
    constexpr ::scl::hash::key<length_hasher> key{"four"sv};

    STATIC_EXPECT_EQ(::std::hash<::scl::hash::key<length_hasher>>{}(key), ::std::size_t{4});
}

/**
 * @test A key serves as the key of std::unordered_map.
 */
TEST(KeyStdHashTest, KeyServesAnUnorderedMap)
{
    ::std::unordered_map<::scl::hash::key<>, int> map;
    map[::scl::hash::key<>{"one"sv}] = 1;
    map[::scl::hash::key<>{"two"sv}] = 2;

    EXPECT_EQ(map.at(::scl::hash::key<>{"one"sv}), 1);
    EXPECT_EQ(map.at(::scl::hash::key<>{"two"sv}), 2);
}

/**
 * @test A key serves as the key of std::unordered_set, which keeps one copy of equal keys.
 */
TEST(KeyStdHashTest, KeyServesAnUnorderedSet)
{
    ::std::unordered_set<::scl::hash::key<>> set{
        ::scl::hash::key<>{"one"sv}, ::scl::hash::key<>{"one"sv}, ::scl::hash::key<>{"two"sv}};

    EXPECT_EQ(set.size(), 2U);
}

/**
 * @test A key serves as a template argument, keys of different values give different
 *       instantiations, and the instantiation holds the key.
 */
TEST(KeyTemplateArgumentTest, KeyServesAsATemplateArgument)
{
#if defined(_MSC_VER) && !defined(__clang__)
#pragma warning(push)
// MSVC reports the object it creates for the template argument as an unused constant.
#pragma warning(disable: 5264)
#endif
    STATIC_EXPECT_FALSE((
        ::std::is_same_v<tagged<::scl::hash::key<>{"one"sv}>, tagged<::scl::hash::key<>{"two"sv}>>));
#if defined(_MSC_VER) && !defined(__clang__)
#pragma warning(pop)
#endif
    STATIC_EXPECT_EQ(tagged<::scl::hash::key<>{"one"sv}>::id, ::scl::hash::key<>{"one"sv});
}

/**
 * @test Two keys with one value are one template argument, whatever bytes they were built from.
 */
TEST(KeyTemplateArgumentTest, KeysOfOneValueAreOneTemplateArgument)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<
        measured<::scl::hash::key<length_hasher>{"ab"sv}>,
        measured<::scl::hash::key<length_hasher>{"cd"sv}>>));
}

/**
 * @test The concept scl::hash::concepts::byte_hasher holds for every hasher of the group and for
 *       a hasher of the caller's own that takes text.
 */
TEST(KeyByteHasherTest, ByteHasherHoldsForEveryHasherOfTheGroupAndForAnOwnHasher)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::fnv1a_hasher>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::djb2_hasher>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::sdbm_hasher>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::jenkins_one_at_a_time_hasher>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::siphash_hasher<>>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<length_hasher>);
}

/**
 * @test The concept scl::hash::concepts::byte_hasher does not hold for a type without a constant
 *       call operator on a std::string_view that returns `result_type`.
 */
TEST(KeyByteHasherTest, ByteHasherFailsWithoutAConstantCallOnText)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_hasher<hasher_without_call>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_hasher<hasher_with_other_result>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_hasher<hasher_with_mutable_call>);
}

/**
 * @test The concept scl::hash::concepts::byte_hasher does not hold for a type whose member type
 *       `result_type` is not an integer type.
 */
TEST(KeyByteHasherTest, ByteHasherFailsWithoutAnIntegerResult)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_hasher<hasher_with_floating_result>);
}

/**
 * @test The concept scl::hash::concepts::byte_hasher does not hold for a type that cannot be
 *       default-initialised.
 */
TEST(KeyByteHasherTest, ByteHasherFailsWithoutADefaultInitialisation)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_hasher<hasher_without_default>);
}

/**
 * @test The type scl::hash::key<Hasher> cannot be named for a type that does not satisfy
 *       the concept scl::hash::concepts::byte_hasher, and can be named for a type that does.
 */
TEST(KeyByteHasherTest, KeyRefusesATypeThatIsNoByteHasher)
{
    STATIC_EXPECT_FALSE(key_is_named<hasher_without_call>);
    STATIC_EXPECT_TRUE(key_is_named<length_hasher>);
}
