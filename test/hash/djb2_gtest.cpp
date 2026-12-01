#include <gtest_utils.h>

#include "hash_test_ranges.h"

#include <scl/utility/hash/djb2.h>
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
 * @brief Tests of the function template scl::hash::djb2 and the function object
 *        scl::hash::djb2_hasher: the djb2a value, the continuation of a value, the input they take
 *        and the exceptions they let through.
 */

namespace
{
    /**
     * Satisfied when the function template scl::hash::djb2 takes an argument of @p Range.
     */
    template <typename Range>
    concept djb2_takes = requires(
        Range && range) { ::scl::hash::djb2(static_cast<Range &&>(range)); };

    /**
     * The values the djb2a recurrence gives from 5381 for each prefix of the reference text, from 0
     * to 20 bytes.
     */
    constexpr ::std::array<::std::uint64_t, 21> reference_values{0x0000000000001505ULL,
        0x000000000002b595ULL, 0x0000000000596804ULL, 0x000000000b8668b6ULL, 0x000000017c537f45ULL,
        0x0000003106c367d1ULL, 0x00000651df3061c4ULL, 0x0000d08dc53c9a72ULL, 0x001ae2466ccfe885ULL,
        0x03772b1406ccf91dULL, 0x725c8d94e06c1c84ULL, 0xbdee4030edefad65ULL, 0x7bb6464eabe55a67ULL,
        0xf27f10242890a724ULL, 0x426114a93aa58bc0ULL, 0x8e83a9d08f5703a5ULL, 0x5ef8e3e27a377823ULL,
        0x3e156031c1267ce4ULL, 0x00c16669e5f6190cULL, 0x18ee33a6a4b93ae5ULL, 0x36b4a87b3be097efULL};

    /**
     * Returns the first length from 0 to 20 at which scl::hash::djb2 of @p prefix differs from
     * the reference value, or 21 where no length does.
     */
    template <typename Prefix>
    constexpr ::std::size_t first_length_off_reference(Prefix prefix)
    {
        for (::std::size_t length = 0; length < reference_values.size(); ++length)
            if (::scl::hash::djb2(prefix(length)) != reference_values[length])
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
 * @test The function template scl::hash::djb2 returns a value of 64 bits.
 */
TEST(Djb2Test, Djb2ReturnsAValueOf64Bits)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(::scl::hash::djb2("a"sv)), ::std::uint64_t>));
}

/**
 * @test The function template scl::hash::djb2 gives the values the djb2a recurrence gives, during
 *       compilation.
 */
TEST(Djb2Test, Djb2GivesTheReferenceValuesDuringCompilation)
{
    STATIC_EXPECT_EQ(::scl::hash::djb2(""sv), 5381ull);
    STATIC_EXPECT_EQ(::scl::hash::djb2("a"sv), 177604ull);
    STATIC_EXPECT_EQ(::scl::hash::djb2("foobar"sv), 6950610457746ull);
}

/**
 * @test The function template scl::hash::djb2 gives the values the djb2a recurrence gives, at run
 *       time.
 */
TEST(Djb2Test, Djb2GivesTheReferenceValuesAtRunTime)
{
    EXPECT_EQ(::scl::hash::djb2(::std::string{""}), 5381ull);
    EXPECT_EQ(::scl::hash::djb2(::std::string{"a"}), 177604ull);
    EXPECT_EQ(::scl::hash::djb2(::std::string{"foobar"}), 6950610457746ull);
}

/**
 * @test The function template scl::hash::djb2 gives the values the djb2a recurrence gives during
 *       compilation for every length of a prefix of the reference text, both over a range whose
 *       bytes lie in one block of memory and over one whose bytes do not.
 */
TEST(Djb2Test, Djb2GivesTheReferenceValuesForEveryLengthDuringCompilation)
{
    STATIC_EXPECT_EQ(first_length_off_reference(hash_test::reference_prefix), reference_values.size());
    STATIC_EXPECT_EQ(first_length_off_reference(hash_test::scattered_prefix), reference_values.size());
}

/**
 * @test The function template scl::hash::djb2 gives the values the djb2a recurrence gives at run
 *       time for every length of a prefix of the reference text, both over a range whose bytes lie
 *       in one block of memory and over one whose bytes do not.
 */
TEST(Djb2Test, Djb2GivesTheReferenceValuesForEveryLengthAtRunTime)
{
    ::std::string const text{hash_test::reference_text};
    for (::std::size_t length = 0; length < reference_values.size(); ++length)
    {
        SCOPED_TRACE(length);
        ::std::string_view const prefix = ::std::string_view{text}.substr(0, length);
        EXPECT_EQ(::scl::hash::djb2(prefix), reference_values[length]);
        EXPECT_EQ(
            ::scl::hash::djb2(prefix | ::std::views::transform([](char const c) noexcept {
            return c;
        })),
            reference_values[length]);
    }
}

/**
 * @test The function template scl::hash::djb2 gives the value of the same bytes for a range of
 *       volatile bytes that lie in one block of memory.
 */
TEST(Djb2Test, Djb2GivesTheValueOfTheSameBytesForVolatileBytes)
{
    ::std::string text{hash_test::reference_text};
    ::std::span<char volatile> const bytes{text};
    EXPECT_EQ(::scl::hash::djb2(bytes), ::scl::hash::djb2(::std::string_view{text}));
}

/**
 * @test The function template scl::hash::djb2 starts from 5381 where no initial value is given.
 */
TEST(Djb2Test, Djb2StartsFromItsDefaultInitialValue)
{
    STATIC_EXPECT_EQ(::scl::hash::djb2("a"sv), ::scl::hash::djb2("a"sv, 5381ull));
}

/**
 * @test The function template scl::hash::djb2 returns the initial value it is given for an empty
 *       range.
 */
TEST(Djb2Test, Djb2LeavesTheInitialValueOfAnEmptyRange)
{
    STATIC_EXPECT_EQ(::scl::hash::djb2(""sv, 42ull), 42ull);
}

/**
 * @test The function template scl::hash::djb2 continues a previous value, so two ranges hashed one
 *       after the other give the value of the two joined.
 */
TEST(Djb2Test, Djb2ContinuesAPreviousValue)
{
    STATIC_EXPECT_EQ(::scl::hash::djb2("bar"sv, ::scl::hash::djb2("foo"sv)), ::scl::hash::djb2("foobar"sv));
}

/**
 * @test The function template scl::hash::djb2 gives one value for one text, whether it is a string
 *       view, a string, a span, a std::array or a vector of its characters.
 */
TEST(Djb2Test, Djb2GivesOneValueForEverySpellingOfOneText)
{
    static constexpr ::std::array<char, 5> held{'h', 'e', 'l', 'l', 'o'};
    STATIC_EXPECT_EQ(::scl::hash::djb2(held), ::scl::hash::djb2("hello"sv));
    STATIC_EXPECT_EQ(::scl::hash::djb2(::std::span{held}), ::scl::hash::djb2("hello"sv));
    EXPECT_EQ(::scl::hash::djb2(::std::string{"hello"}), ::scl::hash::djb2("hello"sv));
    EXPECT_EQ(::scl::hash::djb2(::std::vector<char>{'h', 'e', 'l', 'l', 'o'}), ::scl::hash::djb2("hello"sv));
}

/**
 * @test The function template scl::hash::djb2 refuses a bounded array.
 */
TEST(Djb2Test, Djb2RefusesABoundedArray) { STATIC_EXPECT_FALSE(djb2_takes<char const(&)[3]>); }

/**
 * @test The function template scl::hash::djb2 refuses a range of elements wider than one byte.
 */
TEST(Djb2Test, Djb2RefusesAWiderElement) { STATIC_EXPECT_FALSE(djb2_takes<::std::u16string_view>); }

/**
 * @test The function template scl::hash::djb2 throws nothing where traversing the range throws
 *       nothing.
 */
TEST(Djb2Test, Djb2ThrowsNothingWhereTheTraversalThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::djb2(::std::declval<::std::string_view>())));
}

/**
 * @test The function template scl::hash::djb2 may throw where traversing the range may throw.
 */
TEST(Djb2Test, Djb2MayThrowWhereTheTraversalMayThrow)
{
    STATIC_EXPECT_FALSE(noexcept(::scl::hash::djb2(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The call operator of the function object scl::hash::djb2_hasher returns the value of
 *       scl::hash::djb2 with the default initial value.
 */
TEST(Djb2Test, Djb2HasherReturnsTheValueOfDjb2)
{
    STATIC_EXPECT_EQ(::scl::hash::djb2_hasher{}("hello"sv), ::scl::hash::djb2("hello"sv));
}

/**
 * @test The call operator of the function object scl::hash::djb2_hasher throws nothing where
 *       scl::hash::djb2 throws nothing.
 */
TEST(Djb2Test, Djb2HasherThrowsNothingWhereDjb2ThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::djb2_hasher{}(::std::declval<::std::string_view>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::djb2_hasher{}(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The function object scl::hash::djb2_hasher satisfies the concept
 *       scl::hash::concepts::byte_hasher.
 */
TEST(Djb2Test, Djb2HasherIsAByteHasher)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::djb2_hasher>);
}
