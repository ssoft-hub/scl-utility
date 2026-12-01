#include <gtest_utils.h>

#include "hash_test_ranges.h"

#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <ranges>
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
     * The values the description of Bob Jenkins gives for each prefix of the reference text, from 0
     * to 20 bytes.
     */
    constexpr ::std::array<::std::uint32_t, 21> reference_values{0x00000000U, 0x6e3c5c6bU,
        0xa35e1092U, 0xd291be8eU, 0x3fda85c6U, 0x1aff8bfcU, 0x15a183e9U, 0x7f59eb20U, 0x4f9447cbU,
        0x19f0f6dcU, 0x921893beU, 0xab864e8bU, 0xf6361f26U, 0xcae77770U, 0x58fea193U, 0x03999679U,
        0xf02202c7U, 0x74f0c499U, 0x6054d108U, 0x13f08d4aU, 0x8fb49a70U};

    /**
     * Returns the first length from 0 to 20 at which scl::hash::jenkins_one_at_a_time of @p prefix
     * differs from the reference value, or 21 where no length does.
     */
    template <typename Prefix>
    constexpr ::std::size_t first_length_off_reference(Prefix prefix)
    {
        for (::std::size_t length = 0; length < reference_values.size(); ++length)
            if (::scl::hash::jenkins_one_at_a_time(prefix(length)) != reference_values[length])
                return length;
        return reference_values.size();
    }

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
 * @test The function template scl::hash::jenkins_one_at_a_time gives the values the description of
 *       Bob Jenkins gives during compilation for every length of a prefix of the reference text,
 *       both over a range whose bytes lie in one block of memory and over one whose bytes do not.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeGivesTheReferenceValuesForEveryLengthDuringCompilation)
{
    STATIC_EXPECT_EQ(first_length_off_reference(hash_test::reference_prefix), reference_values.size());
    STATIC_EXPECT_EQ(first_length_off_reference(hash_test::scattered_prefix), reference_values.size());
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time gives the values the description of
 *       Bob Jenkins gives at run time for every length of a prefix of the reference text, both over
 *       a range whose bytes lie in one block of memory and over one whose bytes do not.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeGivesTheReferenceValuesForEveryLengthAtRunTime)
{
    ::std::string const text{hash_test::reference_text};
    for (::std::size_t length = 0; length < reference_values.size(); ++length)
    {
        SCOPED_TRACE(length);
        ::std::string_view const prefix = ::std::string_view{text}.substr(0, length);
        EXPECT_EQ(::scl::hash::jenkins_one_at_a_time(prefix), reference_values[length]);
        EXPECT_EQ(
            ::scl::hash::jenkins_one_at_a_time(prefix | ::std::views::transform([](char const c) noexcept {
            return c;
        })),
            reference_values[length]);
    }
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time gives the value of the same bytes
 *       for a range of volatile bytes that lie in one block of memory.
 */
TEST(JenkinsOneAtATimeTest, JenkinsOneAtATimeGivesTheValueOfTheSameBytesForVolatileBytes)
{
    ::std::string text{hash_test::reference_text};
    ::std::span<char volatile> const bytes{text};
    EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time(bytes),
        ::scl::hash::jenkins_one_at_a_time(::std::string_view{text}));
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
