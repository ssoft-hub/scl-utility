#include <gtest_utils.h>

#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

using namespace ::std::string_view_literals;

/**
 * @file
 * @brief Tests of the function template scl::hash::sdbm and the function object
 *        scl::hash::sdbm_hasher: the SDBM value, the continuation of a value, the input they take
 *        and the exceptions they let through.
 */

namespace
{
    /**
     * Satisfied when the function template scl::hash::sdbm takes an argument of @p Range.
     */
    template <typename Range>
    concept sdbm_takes = requires(
        Range && range) { ::scl::hash::sdbm(static_cast<Range &&>(range)); };

    /**
     * A range of characters whose member function `begin` may throw.
     */
    struct throwing_begin_range
    {
        ::std::string_view text;

        char const * begin() const { return text.data(); }

        char const * end() const noexcept { return text.data() + text.size(); }
    };
} // namespace

/**
 * @test The function template scl::hash::sdbm returns a value of 64 bits.
 */
TEST(SdbmTest, SdbmReturnsAValueOf64Bits)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(::scl::hash::sdbm("a"sv)), ::std::uint64_t>));
}

/**
 * @test The function template scl::hash::sdbm gives the values the SDBM recurrence gives, during
 *       compilation.
 */
TEST(SdbmTest, SdbmGivesTheReferenceValuesDuringCompilation)
{
    STATIC_EXPECT_EQ(::scl::hash::sdbm(""sv), 0ull);
    STATIC_EXPECT_EQ(::scl::hash::sdbm("a"sv), 97ull);
    STATIC_EXPECT_EQ(::scl::hash::sdbm("foobar"sv), 4831595605266758413ull);
}

/**
 * @test The function template scl::hash::sdbm gives the values the SDBM recurrence gives, at run
 *       time.
 */
TEST(SdbmTest, SdbmGivesTheReferenceValuesAtRunTime)
{
    EXPECT_EQ(::scl::hash::sdbm(::std::string{""}), 0ull);
    EXPECT_EQ(::scl::hash::sdbm(::std::string{"a"}), 97ull);
    EXPECT_EQ(::scl::hash::sdbm(::std::string{"foobar"}), 4831595605266758413ull);
}

/**
 * @test The function template scl::hash::sdbm starts from 0 where no initial value is given.
 */
TEST(SdbmTest, SdbmStartsFromItsDefaultInitialValue)
{
    STATIC_EXPECT_EQ(::scl::hash::sdbm("a"sv), ::scl::hash::sdbm("a"sv, 0ull));
}

/**
 * @test The function template scl::hash::sdbm returns the initial value it is given for an empty
 *       range.
 */
TEST(SdbmTest, SdbmLeavesTheInitialValueOfAnEmptyRange)
{
    STATIC_EXPECT_EQ(::scl::hash::sdbm(""sv, 42ull), 42ull);
}

/**
 * @test The function template scl::hash::sdbm continues a previous value, so two ranges hashed one
 *       after the other give the value of the two joined.
 */
TEST(SdbmTest, SdbmContinuesAPreviousValue)
{
    STATIC_EXPECT_EQ(::scl::hash::sdbm("bar"sv, ::scl::hash::sdbm("foo"sv)), ::scl::hash::sdbm("foobar"sv));
}

/**
 * @test The function template scl::hash::sdbm gives one value for one text, whether it is a string
 *       view, a string, a span, a std::array or a vector of its characters.
 */
TEST(SdbmTest, SdbmGivesOneValueForEverySpellingOfOneText)
{
    static constexpr ::std::array<char, 5> held{'h', 'e', 'l', 'l', 'o'};
    STATIC_EXPECT_EQ(::scl::hash::sdbm(held), ::scl::hash::sdbm("hello"sv));
    STATIC_EXPECT_EQ(::scl::hash::sdbm(::std::span{held}), ::scl::hash::sdbm("hello"sv));
    EXPECT_EQ(::scl::hash::sdbm(::std::string{"hello"}), ::scl::hash::sdbm("hello"sv));
    EXPECT_EQ(::scl::hash::sdbm(::std::vector<char>{'h', 'e', 'l', 'l', 'o'}), ::scl::hash::sdbm("hello"sv));
}

/**
 * @test The function template scl::hash::sdbm refuses a bounded array.
 */
TEST(SdbmTest, SdbmRefusesABoundedArray) { STATIC_EXPECT_FALSE(sdbm_takes<char const(&)[3]>); }

/**
 * @test The function template scl::hash::sdbm refuses a range of elements wider than one byte.
 */
TEST(SdbmTest, SdbmRefusesAWiderElement) { STATIC_EXPECT_FALSE(sdbm_takes<::std::u16string_view>); }

/**
 * @test The function template scl::hash::sdbm throws nothing where traversing the range throws
 *       nothing.
 */
TEST(SdbmTest, SdbmThrowsNothingWhereTheTraversalThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::sdbm(::std::declval<::std::string_view>())));
}

/**
 * @test The function template scl::hash::sdbm may throw where traversing the range may throw.
 */
TEST(SdbmTest, SdbmMayThrowWhereTheTraversalMayThrow)
{
    STATIC_EXPECT_FALSE(noexcept(::scl::hash::sdbm(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The call operator of the function object scl::hash::sdbm_hasher returns the value of
 *       scl::hash::sdbm with the default initial value.
 */
TEST(SdbmTest, SdbmHasherReturnsTheValueOfSdbm)
{
    STATIC_EXPECT_EQ(::scl::hash::sdbm_hasher{}("hello"sv), ::scl::hash::sdbm("hello"sv));
}

/**
 * @test The call operator of the function object scl::hash::sdbm_hasher throws nothing where
 *       scl::hash::sdbm throws nothing.
 */
TEST(SdbmTest, SdbmHasherThrowsNothingWhereSdbmThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::sdbm_hasher{}(::std::declval<::std::string_view>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::sdbm_hasher{}(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The function object scl::hash::sdbm_hasher satisfies the concept
 *       scl::hash::concepts::byte_hasher.
 */
TEST(SdbmTest, SdbmHasherIsAByteHasher)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::sdbm_hasher>);
}
