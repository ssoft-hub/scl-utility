#include <gtest_utils.h>

#include <scl/utility/hash/jenkins_one_at_a_time.h>

#include <array>
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace ::std::string_view_literals;

namespace
{
    /// Satisfied when @ref scl::hash::jenkins_one_at_a_time accepts @p Range.
    template <typename Range>
    concept jenkins_one_at_a_time_takes = requires(
        Range const & range) { ::scl::hash::jenkins_one_at_a_time(range); };
} // namespace

using namespace ::scl::hash;

/**
 * @test Empty range returns 0 after finalization (h=0 is a fixed point).
 */
TEST(JenkinsOneAtATimeTest, EmptyRangeReturnsZero)
{
    STATIC_EXPECT_EQ(jenkins_one_at_a_time(::std::string_view{}), 0u);
}

/**
 * @test Identical inputs produce identical results (determinism).
 */
TEST(JenkinsOneAtATimeTest, Deterministic)
{
    STATIC_EXPECT_EQ(jenkins_one_at_a_time("hello"sv), jenkins_one_at_a_time("hello"sv));
}

/**
 * @test Different inputs produce different hash values.
 */
TEST(JenkinsOneAtATimeTest, DifferentInputsDifferentHashes)
{
    STATIC_EXPECT_NE(jenkins_one_at_a_time("hello"sv), jenkins_one_at_a_time("world"sv));
    STATIC_EXPECT_NE(jenkins_one_at_a_time("hello"sv), jenkins_one_at_a_time(::std::string_view{}));
    STATIC_EXPECT_NE(jenkins_one_at_a_time("ab"sv), jenkins_one_at_a_time("ba"sv));
}

/**
 * @test Result type is std::uint32_t (Jenkins one-at-a-time is a 32-bit algorithm).
 */
TEST(JenkinsOneAtATimeTest, ResultType)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(jenkins_one_at_a_time("hello"sv)), ::std::uint32_t>));
}

/**
 * @test Constexpr evaluation produces a non-zero value.
 */
TEST(JenkinsOneAtATimeTest, Constexpr)
{
    STATIC_EXPECT_NE(jenkins_one_at_a_time("constexpr"sv), 0u);
}

/**
 * @test One text produces one value, however it is spelled.
 */
TEST(JenkinsOneAtATimeTest, OneTextHashesAlikeHoweverSpelled)
{
    static constexpr ::std::array<char, 5> held{'h', 'e', 'l', 'l', 'o'};
    STATIC_EXPECT_EQ(jenkins_one_at_a_time("hello"sv), jenkins_one_at_a_time(held));
    STATIC_EXPECT_EQ(jenkins_one_at_a_time("hello"sv), jenkins_one_at_a_time(::std::span{held}));
    EXPECT_EQ(jenkins_one_at_a_time("hello"sv), jenkins_one_at_a_time(::std::string{"hello"}));
    EXPECT_EQ(
        jenkins_one_at_a_time("hello"sv),
        jenkins_one_at_a_time(::std::vector<char>{'h', 'e', 'l', 'l', 'o'}));
}

/**
 * @test An array is refused and a wider element with it, while a span over the array
 *       names the bytes the array holds.
 */
TEST(JenkinsOneAtATimeTest, ArrayIsRefusedAndASpanNamesItsBytes)
{
    static constexpr char raw[3]{'a', 'b', 'c'};
    STATIC_EXPECT_TRUE(jenkins_one_at_a_time_takes<::std::string_view>);
    STATIC_EXPECT_FALSE(jenkins_one_at_a_time_takes<char[3]>);
    STATIC_EXPECT_FALSE(jenkins_one_at_a_time_takes<::std::u16string_view>);
    STATIC_EXPECT_EQ(
        jenkins_one_at_a_time(::std::span{raw}), jenkins_one_at_a_time(::std::string_view{"abc"}));
}

/**
 * @test A trailing zero is one more byte.
 */
TEST(JenkinsOneAtATimeTest, ATrailingZeroIsOneMoreByte)
{
    STATIC_EXPECT_NE(jenkins_one_at_a_time(::std::string_view{"abc", 4}), jenkins_one_at_a_time("abc"sv));
}

/**
 * @test jenkins_one_at_a_time_hasher callable produces the same result as the free function.
 */
TEST(JenkinsOneAtATimeTest, HasherMatchesFreeFunction)
{
    STATIC_EXPECT_EQ(jenkins_one_at_a_time_hasher{}("hello"sv), jenkins_one_at_a_time("hello"sv));
}

/**
 * @test The value Jenkins' one-at-a-time hash gives for the three bytes of "abc",
 *       including the three finalisation steps.
 */
TEST(JenkinsOneAtATimeTest, ThreeBytesAnswerTheSpecifiedValue)
{
    STATIC_EXPECT_EQ(jenkins_one_at_a_time("abc"sv), 3977453403u);
}
