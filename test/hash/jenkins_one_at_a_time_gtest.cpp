#include <gtest_utils.h>

#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>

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
 * @brief Tests of the function template scl::hash::jenkins_one_at_a_time and the function object
 *        scl::hash::jenkins_one_at_a_time_hasher: the Jenkins one-at-a-time value, the input they
 *        take and the exceptions they let through.
 */

namespace
{
    /**
     * Satisfied when the function template scl::hash::jenkins_one_at_a_time takes an argument of
     * @p Range.
     */
    template <typename Range>
    concept jenkins_one_at_a_time_takes = requires(
        Range && range) { ::scl::hash::jenkins_one_at_a_time(static_cast<Range &&>(range)); };

    /**
     * Satisfied when the function template scl::hash::jenkins_one_at_a_time takes an initial value
     * after a range of @p Range.
     */
    template <typename Range>
    concept takes_an_initial_value = requires(
        Range const & range) { ::scl::hash::jenkins_one_at_a_time(range, 0u); };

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
 * @test The function template scl::hash::jenkins_one_at_a_time returns a value of 32 bits.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeReturnsAValueOf32Bits)
{
    STATIC_EXPECT_TRUE(
        (::std::is_same_v<decltype(::scl::hash::jenkins_one_at_a_time("a"sv)), ::std::uint32_t>));
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time gives the values the description of
 *       Bob Jenkins gives, during compilation.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeGivesTheReferenceValuesDuringCompilation)
{
    STATIC_EXPECT_EQ(::scl::hash::jenkins_one_at_a_time(""sv), 0x00000000u);
    STATIC_EXPECT_EQ(::scl::hash::jenkins_one_at_a_time("a"sv), 0xca2e9442u);
    STATIC_EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time("The quick brown fox jumps over the lazy dog"sv), 0x519e91f5u);
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time gives the values the description of
 *       Bob Jenkins gives, at run time.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeGivesTheReferenceValuesAtRunTime)
{
    EXPECT_EQ(::scl::hash::jenkins_one_at_a_time(::std::string{""}), 0x00000000u);
    EXPECT_EQ(::scl::hash::jenkins_one_at_a_time(::std::string{"a"}), 0xca2e9442u);
    EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time(::std::string{"The quick brown fox jumps over the lazy dog"}),
        0x519e91f5u);
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time takes no initial value.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeTakesNoInitialValue)
{
    STATIC_EXPECT_FALSE(takes_an_initial_value<::std::string_view>);
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time gives one value for one text,
 *       whether it is a string view, a string, a span, a std::array or a vector of its characters.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeGivesOneValueForEverySpellingOfOneText)
{
    static constexpr ::std::array<char, 5> held{'h', 'e', 'l', 'l', 'o'};
    STATIC_EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time(held), ::scl::hash::jenkins_one_at_a_time("hello"sv));
    STATIC_EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time(::std::span{held}),
        ::scl::hash::jenkins_one_at_a_time("hello"sv));
    EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time(::std::string{"hello"}),
        ::scl::hash::jenkins_one_at_a_time("hello"sv));
    EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time(::std::vector<char>{'h', 'e', 'l', 'l', 'o'}),
        ::scl::hash::jenkins_one_at_a_time("hello"sv));
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time refuses a bounded array.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeRefusesABoundedArray)
{
    STATIC_EXPECT_FALSE(jenkins_one_at_a_time_takes<char const(&)[3]>);
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time refuses a range of elements wider
 * than one byte.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeRefusesAWiderElement)
{
    STATIC_EXPECT_FALSE(jenkins_one_at_a_time_takes<::std::u16string_view>);
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time throws nothing where traversing
 *       the range throws nothing.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeThrowsNothingWhereTheTraversalThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::jenkins_one_at_a_time(::std::declval<::std::string_view>())));
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time may throw where traversing the range
 * may throw.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeMayThrowWhereTheTraversalMayThrow)
{
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::jenkins_one_at_a_time(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The call operator of the function object scl::hash::jenkins_one_at_a_time_hasher returns
 *       the value of scl::hash::jenkins_one_at_a_time.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeHasherReturnsTheValueOfJenkinsOneAtATime)
{
    STATIC_EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time_hasher{}("hello"sv),
        ::scl::hash::jenkins_one_at_a_time("hello"sv));
}

/**
 * @test The call operator of the function object scl::hash::jenkins_one_at_a_time_hasher throws
 *       nothing where scl::hash::jenkins_one_at_a_time throws nothing.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeHasherThrowsNothingWhereJenkinsOneAtATimeThrowsNothing)
{
    STATIC_EXPECT_TRUE(
        noexcept(::scl::hash::jenkins_one_at_a_time_hasher{}(::std::declval<::std::string_view>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::jenkins_one_at_a_time_hasher{}(
            ::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The function object scl::hash::jenkins_one_at_a_time_hasher satisfies the concept
 *       scl::hash::concepts::byte_hasher.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeHasherIsAByteHasher)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::jenkins_one_at_a_time_hasher>);
}
