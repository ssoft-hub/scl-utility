#include <gtest_utils.h>

#include "hash_test_ranges.h"

#include <scl/utility/hash/fnv1a.h>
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
 * @brief Tests of the function template scl::hash::fnv1a and the function object
 *        scl::hash::fnv1a_hasher: the FNV-1a value, the continuation of a value, the input they
 *        take and the exceptions they let through.
 */

namespace
{
    /**
     * Satisfied when the function template scl::hash::fnv1a takes an argument of @p Range.
     */
    template <typename Range>
    concept fnv1a_takes = requires(
        Range && range) { ::scl::hash::fnv1a(static_cast<Range &&>(range)); };

    /**
     * The values the FNV-1a step gives from its offset basis for each prefix of the reference text,
     * from 0 to 20 bytes.
     */
    constexpr ::std::array<::std::uint64_t, 21> reference_values{0xcbf29ce484222325ULL,
        0xaf63ad4c86019cafULL, 0x07fc1707b4bd207aULL, 0x4e7b6a181d5dda58ULL, 0xb98fb1f9e67a23d1ULL,
        0xc94f50a2a18afe1fULL, 0x9cc42e587f2de15eULL, 0x8f3c28601af603b8ULL, 0x593c2a4dd0080bfdULL,
        0xa947a7387dabffbfULL, 0x50c0aafd8b4330b2ULL, 0x7a935fd3a32bf689ULL, 0x7462bf9e43b49151ULL,
        0x785ccbed0bd2b7f6ULL, 0x586615cb170ded16ULL, 0x43647b182caa7a69ULL, 0x2e373913e5ad677dULL,
        0x353d16cf45a6312eULL, 0x1cff08335965b9f2ULL, 0xab148a40e7da6261ULL, 0x8e48f749f81498b1ULL};

    /**
     * Returns the first length from 0 to 20 at which scl::hash::fnv1a of @p prefix differs from
     * the reference value, or 21 where no length does.
     */
    template <typename Prefix>
    constexpr ::std::size_t first_length_off_reference(Prefix prefix)
    {
        for (::std::size_t length = 0; length < reference_values.size(); ++length)
            if (::scl::hash::fnv1a(prefix(length)) != reference_values[length])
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
 * @test The function template scl::hash::fnv1a returns a value of 64 bits.
 */
TEST(Fnv1aTest, Fnv1aReturnsAValueOf64Bits)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(::scl::hash::fnv1a("a"sv)), ::std::uint64_t>));
}

/**
 * @test The function template scl::hash::fnv1a gives the values the FNV-1a specification gives,
 *       during compilation.
 */
TEST(Fnv1aTest, Fnv1aGivesTheReferenceValuesDuringCompilation)
{
    STATIC_EXPECT_EQ(::scl::hash::fnv1a(""sv), 0xcbf29ce484222325ull);
    STATIC_EXPECT_EQ(::scl::hash::fnv1a("a"sv), 0xaf63dc4c8601ec8cull);
    STATIC_EXPECT_EQ(::scl::hash::fnv1a("foobar"sv), 0x85944171f73967e8ull);
}

/**
 * @test The function template scl::hash::fnv1a gives the values the FNV-1a specification gives, at
 *       run time.
 */
TEST(Fnv1aTest, Fnv1aGivesTheReferenceValuesAtRunTime)
{
    EXPECT_EQ(::scl::hash::fnv1a(::std::string{""}), 0xcbf29ce484222325ull);
    EXPECT_EQ(::scl::hash::fnv1a(::std::string{"a"}), 0xaf63dc4c8601ec8cull);
    EXPECT_EQ(::scl::hash::fnv1a(::std::string{"foobar"}), 0x85944171f73967e8ull);
}

/**
 * @test The function template scl::hash::fnv1a gives the values the FNV-1a step gives during
 *       compilation for every length of a prefix of the reference text, both over a range whose
 *       bytes lie in one block of memory and over one whose bytes do not.
 */
TEST(Fnv1aTest, Fnv1aGivesTheReferenceValuesForEveryLengthDuringCompilation)
{
    STATIC_EXPECT_EQ(first_length_off_reference(hash_test::reference_prefix), reference_values.size());
    STATIC_EXPECT_EQ(first_length_off_reference(hash_test::scattered_prefix), reference_values.size());
}

/**
 * @test The function template scl::hash::fnv1a gives the values the FNV-1a step gives at run time
 *       for every length of a prefix of the reference text, both over a range whose bytes lie in
 *       one block of memory and over one whose bytes do not.
 */
TEST(Fnv1aTest, Fnv1aGivesTheReferenceValuesForEveryLengthAtRunTime)
{
    ::std::string const text{hash_test::reference_text};
    for (::std::size_t length = 0; length < reference_values.size(); ++length)
    {
        SCOPED_TRACE(length);
        ::std::string_view const prefix = ::std::string_view{text}.substr(0, length);
        EXPECT_EQ(::scl::hash::fnv1a(prefix), reference_values[length]);
        EXPECT_EQ(
            ::scl::hash::fnv1a(prefix | ::std::views::transform([](char const c) noexcept {
            return c;
        })),
            reference_values[length]);
    }
}

/**
 * @test The function template scl::hash::fnv1a gives the value of the same bytes for a range of
 *       volatile bytes that lie in one block of memory.
 */
TEST(Fnv1aTest, Fnv1aGivesTheValueOfTheSameBytesForVolatileBytes)
{
    ::std::string text{hash_test::reference_text};
    ::std::span<char volatile> const bytes{text};
    EXPECT_EQ(::scl::hash::fnv1a(bytes), ::scl::hash::fnv1a(::std::string_view{text}));
}

/**
 * @test The function template scl::hash::fnv1a starts from the offset basis of FNV-1a where no
 *       initial value is given.
 */
TEST(Fnv1aTest, Fnv1aStartsFromItsDefaultInitialValue)
{
    STATIC_EXPECT_EQ(::scl::hash::fnv1a("a"sv), ::scl::hash::fnv1a("a"sv, 14695981039346656037ull));
}

/**
 * @test The function template scl::hash::fnv1a returns the initial value it is given for an empty
 *       range.
 */
TEST(Fnv1aTest, Fnv1aLeavesTheInitialValueOfAnEmptyRange)
{
    STATIC_EXPECT_EQ(::scl::hash::fnv1a(""sv, 42ull), 42ull);
}

/**
 * @test The function template scl::hash::fnv1a continues a previous value, so two ranges hashed one
 *       after the other give the value of the two joined.
 */
TEST(Fnv1aTest, Fnv1aContinuesAPreviousValue)
{
    STATIC_EXPECT_EQ(
        ::scl::hash::fnv1a("bar"sv, ::scl::hash::fnv1a("foo"sv)), ::scl::hash::fnv1a("foobar"sv));
}

/**
 * @test The function template scl::hash::fnv1a gives one value for one text, whether it is a string
 *       view, a string, a span, a std::array or a vector of its characters.
 */
TEST(Fnv1aTest, Fnv1aGivesOneValueForEverySpellingOfOneText)
{
    static constexpr ::std::array<char, 5> held{'h', 'e', 'l', 'l', 'o'};
    STATIC_EXPECT_EQ(::scl::hash::fnv1a(held), ::scl::hash::fnv1a("hello"sv));
    STATIC_EXPECT_EQ(::scl::hash::fnv1a(::std::span{held}), ::scl::hash::fnv1a("hello"sv));
    EXPECT_EQ(::scl::hash::fnv1a(::std::string{"hello"}), ::scl::hash::fnv1a("hello"sv));
    EXPECT_EQ(::scl::hash::fnv1a(::std::vector<char>{'h', 'e', 'l', 'l', 'o'}), ::scl::hash::fnv1a("hello"sv));
}

/**
 * @test The function template scl::hash::fnv1a refuses a bounded array.
 */
TEST(Fnv1aTest, Fnv1aRefusesABoundedArray) { STATIC_EXPECT_FALSE(fnv1a_takes<char const(&)[3]>); }

/**
 * @test The function template scl::hash::fnv1a refuses a range of elements wider than one byte.
 */
TEST(Fnv1aTest, Fnv1aRefusesAWiderElement)
{
    STATIC_EXPECT_FALSE(fnv1a_takes<::std::u16string_view>);
}

/**
 * @test The function template scl::hash::fnv1a throws nothing where traversing the range throws
 *       nothing.
 */
TEST(Fnv1aTest, Fnv1aThrowsNothingWhereTheTraversalThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::fnv1a(::std::declval<::std::string_view>())));
}

/**
 * @test The function template scl::hash::fnv1a may throw where traversing the range may throw.
 */
TEST(Fnv1aTest, Fnv1aMayThrowWhereTheTraversalMayThrow)
{
    STATIC_EXPECT_FALSE(noexcept(::scl::hash::fnv1a(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The call operator of the function object scl::hash::fnv1a_hasher returns the value of
 *       scl::hash::fnv1a with the default initial value.
 */
TEST(Fnv1aTest, Fnv1aHasherReturnsTheValueOfFnv1a)
{
    STATIC_EXPECT_EQ(::scl::hash::fnv1a_hasher{}("hello"sv), ::scl::hash::fnv1a("hello"sv));
}

/**
 * @test The call operator of the function object scl::hash::fnv1a_hasher throws nothing where
 *       scl::hash::fnv1a throws nothing.
 */
TEST(Fnv1aTest, Fnv1aHasherThrowsNothingWhereFnv1aThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::fnv1a_hasher{}(::std::declval<::std::string_view>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a_hasher{}(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The function object scl::hash::fnv1a_hasher satisfies the concept
 *       scl::hash::concepts::byte_hasher.
 */
TEST(Fnv1aTest, Fnv1aHasherIsAByteHasher)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::fnv1a_hasher>);
}
