#include <gtest_utils.h>

#include "hash_test_ranges.h"

#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>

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
     * The values the SDBM recurrence gives from 0 for each prefix of the reference text, from 0 to
     * 20 bytes.
     */
    constexpr ::std::array<::std::uint64_t, 21> reference_values{0x0000000000000000ULL,
        0x0000000000000030ULL, 0x0000000000300c01ULL, 0x0000003017d3f471ULL, 0x003023a9d19a2802ULL,
        0x2f829864bcf1d8b2ULL, 0x49883dbc58365403ULL, 0x564389900961acf3ULL, 0xc42ee3d3fbfc9004ULL,
        0x2b5e0d27932b7134ULL, 0xb94ccfe8a8e4dc05ULL, 0x69cfd3266c57259cULL, 0xdd4b62cbcf0e41c6ULL,
        0xd8591f363648301dULL, 0x5d24e49f8be0d787ULL, 0xd0b3cf2443dc0a9eULL, 0x2b643dc8bdc49d48ULL,
        0xeb73f22b50aab51fULL, 0xe3b3e9538f219309ULL, 0xf299fab1cc4c2fa0ULL, 0xae967e0d765fb8caULL};

    /**
     * Returns the first length from 0 to 20 at which scl::hash::sdbm of @p prefix differs from
     * the reference value, or 21 where no length does.
     */
    template <typename Prefix>
    constexpr ::std::size_t first_length_off_reference(Prefix prefix)
    {
        for (::std::size_t length = 0; length < reference_values.size(); ++length)
            if (::scl::hash::sdbm(prefix(length)) != reference_values[length])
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
 * @test The function template scl::hash::sdbm gives the values the SDBM recurrence gives during
 *       compilation for every length of a prefix of the reference text, both over a range whose
 *       bytes lie in one block of memory and over one whose bytes do not.
 */
TEST(SdbmTest, SdbmGivesTheReferenceValuesForEveryLengthDuringCompilation)
{
    STATIC_EXPECT_EQ(first_length_off_reference(hash_test::reference_prefix), reference_values.size());
    STATIC_EXPECT_EQ(first_length_off_reference(hash_test::scattered_prefix), reference_values.size());
}

/**
 * @test The function template scl::hash::sdbm gives the values the SDBM recurrence gives at run
 *       time for every length of a prefix of the reference text, both over a range whose bytes lie
 *       in one block of memory and over one whose bytes do not.
 */
TEST(SdbmTest, SdbmGivesTheReferenceValuesForEveryLengthAtRunTime)
{
    ::std::string const text{hash_test::reference_text};
    for (::std::size_t length = 0; length < reference_values.size(); ++length)
    {
        SCOPED_TRACE(length);
        ::std::string_view const prefix = ::std::string_view{text}.substr(0, length);
        EXPECT_EQ(::scl::hash::sdbm(prefix), reference_values[length]);
        EXPECT_EQ(
            ::scl::hash::sdbm(prefix | ::std::views::transform([](char const c) noexcept {
            return c;
        })),
            reference_values[length]);
    }
}

/**
 * @test The function template scl::hash::sdbm gives the value of the same bytes for a range of
 *       volatile bytes that lie in one block of memory.
 */
TEST(SdbmTest, SdbmGivesTheValueOfTheSameBytesForVolatileBytes)
{
    ::std::string text{hash_test::reference_text};
    ::std::span<char volatile> const bytes{text};
    EXPECT_EQ(::scl::hash::sdbm(bytes), ::scl::hash::sdbm(::std::string_view{text}));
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
    STATIC_EXPECT_EQ(
        ::scl::hash::sdbm(
            hash_test::reference_text.substr(9), ::scl::hash::sdbm(hash_test::reference_prefix(9))),
        reference_values[20]);
    STATIC_EXPECT_EQ(
        ::scl::hash::sdbm(
            hash_test::scattered_prefix(20) | ::std::views::drop(9),
            ::scl::hash::sdbm(hash_test::scattered_prefix(9))),
        reference_values[20]);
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
