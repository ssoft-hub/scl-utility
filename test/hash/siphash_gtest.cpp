#include <gtest_utils.h>

#include <scl/utility/hash/key.h>
#include <scl/utility/hash/siphash.h>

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
 * @brief Tests of the function template scl::hash::siphash, the key scl::hash::siphash_default_key
 *        and the function object scl::hash::siphash_hasher: the SipHash-2-4 value, its key,
 *        the input they take and the exceptions they let through.
 */

namespace
{
    /**
     * The bytes `0x00` to `0x3f`, the input of the reference vectors of SipHash.
     */
    constexpr auto reference_input = [] {
        ::std::array<char, 64> bytes{};
        for (::std::size_t i = 0; i < bytes.size(); ++i)
            bytes[i] = static_cast<char>(i);
        return bytes;
    }();

    /**
     * The reference values of SipHash-2-4 under its reference key, one for each length of a prefix
     * of the reference input, from 0 to 63 bytes.
     */
    constexpr ::std::array<::std::uint64_t, 64> reference_values{0x726fdb47dd0e0e31ULL,
        0x74f839c593dc67fdULL, 0x0d6c8009d9a94f5aULL, 0x85676696d7fb7e2dULL, 0xcf2794e0277187b7ULL,
        0x18765564cd99a68dULL, 0xcbc9466e58fee3ceULL, 0xab0200f58b01d137ULL, 0x93f5f5799a932462ULL,
        0x9e0082df0ba9e4b0ULL, 0x7a5dbbc594ddb9f3ULL, 0xf4b32f46226bada7ULL, 0x751e8fbc860ee5fbULL,
        0x14ea5627c0843d90ULL, 0xf723ca908e7af2eeULL, 0xa129ca6149be45e5ULL, 0x3f2acc7f57c29bdbULL,
        0x699ae9f52cbe4794ULL, 0x4bc1b3f0968dd39cULL, 0xbb6dc91da77961bdULL, 0xbed65cf21aa2ee98ULL,
        0xd0f2cbb02e3b67c7ULL, 0x93536795e3a33e88ULL, 0xa80c038ccd5ccec8ULL, 0xb8ad50c6f649af94ULL,
        0xbce192de8a85b8eaULL, 0x17d835b85bbb15f3ULL, 0x2f2e6163076bcfadULL, 0xde4daaaca71dc9a5ULL,
        0xa6a2506687956571ULL, 0xad87a3535c49ef28ULL, 0x32d892fad841c342ULL, 0x7127512f72f27cceULL,
        0xa7f32346f95978e3ULL, 0x12e0b01abb051238ULL, 0x15e034d40fa197aeULL, 0x314dffbe0815a3b4ULL,
        0x027990f029623981ULL, 0xcadcd4e59ef40c4dULL, 0x9abfd8766a33735cULL, 0x0e3ea96b5304a7d0ULL,
        0xad0c42d6fc585992ULL, 0x187306c89bc215a9ULL, 0xd4a60abcf3792b95ULL, 0xf935451de4f21df2ULL,
        0xa9538f0419755787ULL, 0xdb9acddff56ca510ULL, 0xd06c98cd5c0975ebULL, 0xe612a3cb9ecba951ULL,
        0xc766e62cfcadaf96ULL, 0xee64435a9752fe72ULL, 0xa192d576b245165aULL, 0x0a8787bf8ecb74b2ULL,
        0x81b3e73d20b49b6fULL, 0x7fa8220ba3b2eceaULL, 0x245731c13ca42499ULL, 0xb78dbfaf3a8d83bdULL,
        0xea1ad565322a1a0bULL, 0x60e61c23a3795013ULL, 0x6606d7e446282b93ULL, 0x6ca4ecb15c5f91e1ULL,
        0x9f626da15c9625f3ULL, 0xe51b38608ef25f57ULL, 0x958a324ceb064572ULL};

    /**
     * Returns the first @p length bytes of the reference input.
     */
    constexpr ::std::string_view reference_prefix(::std::size_t const length) noexcept
    {
        return ::std::string_view{reference_input.data(), length};
    }

    /**
     * Returns the first @p length bytes of the reference input as a range whose elements do not lie
     * in one block of memory.
     */
    constexpr auto scattered_prefix(::std::size_t const length) noexcept
    {
        return reference_prefix(length) | ::std::views::transform([](char const c) noexcept {
            return c;
        });
    }

    /**
     * Returns the first length from 0 to 63 at which scl::hash::siphash of @p prefix differs from
     * the reference value, or 64 where no length does.
     */
    template <typename Prefix>
    constexpr ::std::size_t first_length_off_reference(Prefix prefix)
    {
        for (::std::size_t length = 0; length < reference_values.size(); ++length)
            if (::scl::hash::siphash(prefix(length), ::scl::hash::siphash_default_key) !=
                reference_values[length])
                return length;
        return reference_values.size();
    }

    /**
     * A key other than scl::hash::siphash_default_key.
     */
    constexpr ::scl::hash::siphash_key other_key{.k0 = 0x0123456789abcdefULL, .k1 = 0xfedcba9876543210ULL};

    /**
     * Satisfied when the function template scl::hash::siphash takes an argument of @p Range.
     */
    template <typename Range>
    concept siphash_takes = requires(
        Range && range) { ::scl::hash::siphash(static_cast<Range &&>(range)); };

    /**
     * Satisfied when the function template scl::hash::siphash takes an initial value after a range
     * of @p Range.
     */
    template <typename Range>
    concept takes_an_initial_value = requires(
        Range const & range) { ::scl::hash::siphash(range, 0u); };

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
 * @test The function template scl::hash::siphash returns a value of 64 bits.
 */
TEST(SipHashTest, SiphashReturnsAValueOf64Bits)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(::scl::hash::siphash("a"sv)), ::std::uint64_t>));
}

/**
 * @test The key scl::hash::siphash_default_key holds the bytes `0x00` to `0x0f` in order, the low
 *       half in `k0` and the high half in `k1`.
 */
TEST(SipHashTest, SiphashDefaultKeyHoldsTheBytesOfTheReferenceKey)
{
    STATIC_EXPECT_EQ(::scl::hash::siphash_default_key.k0, 0x0706050403020100ULL);
    STATIC_EXPECT_EQ(::scl::hash::siphash_default_key.k1, 0x0f0e0d0c0b0a0908ULL);
}

/**
 * @test The function template scl::hash::siphash gives the reference values of SipHash-2-4 under
 *       its reference key during compilation, for every length from 0 to 63 bytes, both over
 *       a range whose bytes lie in one block of memory and over one whose bytes do not.
 */
TEST(SipHashTest, SiphashGivesTheReferenceValuesDuringCompilation)
{
    STATIC_EXPECT_EQ(first_length_off_reference(reference_prefix), reference_values.size());
    STATIC_EXPECT_EQ(first_length_off_reference(scattered_prefix), reference_values.size());
}

/**
 * @test The function template scl::hash::siphash gives the reference values of SipHash-2-4 at run
 *       time, for every length from 0 to 63 bytes, both over a range whose bytes lie in one block
 *       of memory and over one whose bytes do not.
 */
TEST(SipHashTest, SiphashGivesTheReferenceValuesAtRunTime)
{
    ::std::string const input{reference_input.begin(), reference_input.end()};
    for (::std::size_t length = 0; length < reference_values.size(); ++length)
    {
        SCOPED_TRACE(length);
        ::std::string_view const prefix = ::std::string_view{input}.substr(0, length);
        EXPECT_EQ(::scl::hash::siphash(prefix), reference_values[length]);
        EXPECT_EQ(
            ::scl::hash::siphash(prefix | ::std::views::transform([](char const c) noexcept {
            return c;
        })),
            reference_values[length]);
    }
}

/**
 * @test The function template scl::hash::siphash gives the reference values of SipHash-2-4 at run
 *       time, for every length from 0 to 63 bytes, over a range whose first byte lies at an odd
 *       address.
 */
TEST(SipHashTest, SiphashGivesTheReferenceValuesFromAnOddAddress)
{
    ::std::string const input = "x" + ::std::string{reference_input.begin(), reference_input.end()};
    for (::std::size_t length = 0; length < reference_values.size(); ++length)
    {
        SCOPED_TRACE(length);
        EXPECT_EQ(::scl::hash::siphash(::std::string_view{input}.substr(1, length)), reference_values[length]);
    }
}

/**
 * @test The function template scl::hash::siphash gives the value of the same bytes for a range of
 *       volatile bytes that lie in one block of memory.
 */
TEST(SipHashTest, SiphashGivesTheValueOfTheSameBytesForVolatileBytes)
{
    ::std::string input{reference_input.begin(), reference_input.end()};
    ::std::span<char volatile> const bytes{input};
    EXPECT_EQ(::scl::hash::siphash(bytes), ::scl::hash::siphash(::std::string_view{input}));
}

/**
 * @test The function template scl::hash::siphash hashes under scl::hash::siphash_default_key where
 *       no key is given.
 */
TEST(SipHashTest, SiphashTakesTheDefaultKeyWhereNoneIsGiven)
{
    STATIC_EXPECT_EQ(
        ::scl::hash::siphash("start"sv), ::scl::hash::siphash("start"sv, ::scl::hash::siphash_default_key));
}

/**
 * @test The function template scl::hash::siphash gives another value under a key other than
 *       the default.
 */
TEST(SipHashTest, SiphashHashesUnderTheKeyItIsGiven)
{
    STATIC_EXPECT_NE(::scl::hash::siphash("start"sv, other_key), ::scl::hash::siphash("start"sv));
}

/**
 * @test The function template scl::hash::siphash gives one value for one text, whether it is
 *       a string view, a string, a span, a std::array or a vector of its characters.
 */
TEST(SipHashTest, SiphashGivesOneValueForEverySpellingOfOneText)
{
    static constexpr ::std::array<char, 5> held{'h', 'e', 'l', 'l', 'o'};
    STATIC_EXPECT_EQ(::scl::hash::siphash(held), ::scl::hash::siphash("hello"sv));
    STATIC_EXPECT_EQ(::scl::hash::siphash(::std::span{held}), ::scl::hash::siphash("hello"sv));
    EXPECT_EQ(::scl::hash::siphash(::std::string{"hello"}), ::scl::hash::siphash("hello"sv));
    EXPECT_EQ(::scl::hash::siphash(::std::vector<char>{'h', 'e', 'l', 'l', 'o'}), ::scl::hash::siphash("hello"sv));
}

/**
 * @test The function template scl::hash::siphash refuses a bounded array.
 */
TEST(SipHashTest, SiphashRefusesABoundedArray)
{
    STATIC_EXPECT_FALSE(siphash_takes<char const(&)[3]>);
}

/**
 * @test The function template scl::hash::siphash refuses a range of elements wider than one byte.
 */
TEST(SipHashTest, SiphashRefusesAWiderElement)
{
    STATIC_EXPECT_FALSE(siphash_takes<::std::u16string_view>);
}

/**
 * @test The function template scl::hash::siphash throws nothing where traversing the range throws
 *       nothing.
 */
TEST(SipHashTest, SiphashThrowsNothingWhereTheTraversalThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::siphash(::std::declval<::std::string_view>())));
}

/**
 * @test The function template scl::hash::siphash may throw where traversing the range may throw.
 */
TEST(SipHashTest, SiphashMayThrowWhereTheTraversalMayThrow)
{
    STATIC_EXPECT_FALSE(noexcept(::scl::hash::siphash(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test The call operator of the function object scl::hash::siphash_hasher returns the value of
 *       scl::hash::siphash under the key given as its template argument.
 */
TEST(SipHashTest, SiphashHasherReturnsTheValueOfSiphashUnderItsKey)
{
    STATIC_EXPECT_EQ(
        ::scl::hash::siphash_hasher<other_key>{}("hello"sv), ::scl::hash::siphash("hello"sv, other_key));
    STATIC_EXPECT_EQ(::scl::hash::siphash_hasher<>{}("hello"sv), ::scl::hash::siphash("hello"sv));
}

/**
 * @test The call operator of the function object scl::hash::siphash_hasher throws nothing where
 *       scl::hash::siphash throws nothing.
 */
TEST(SipHashTest, SiphashHasherThrowsNothingWhereSiphashThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::siphash_hasher<>{}(::std::declval<::std::string_view>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::siphash_hasher<>{}(::std::declval<throwing_begin_range const &>())));
}

/**
 * @test Function objects scl::hash::siphash_hasher with different keys are different types, and so
 *       are the keys built with them.
 */
TEST(SipHashTest, SiphashHashersOfDifferentKeysAreDifferentTypes)
{
    using default_hasher = ::scl::hash::siphash_hasher<>;
    using other_hasher = ::scl::hash::siphash_hasher<other_key>;
    STATIC_EXPECT_FALSE((::std::is_same_v<default_hasher, other_hasher>));
    STATIC_EXPECT_FALSE(
        (::std::is_same_v<::scl::hash::key<default_hasher>, ::scl::hash::key<other_hasher>>));
}

/**
 * @test The function object scl::hash::siphash_hasher satisfies the concept
 *       scl::hash::concepts::byte_hasher.
 */
TEST(SipHashTest, SiphashHasherIsAByteHasher)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<::scl::hash::siphash_hasher<other_key>>);
}

/**
 * @test The function template scl::hash::siphash takes no initial value after the range.
 */
TEST(SipHashTest, SiphashTakesNoInitialValue)
{
    STATIC_EXPECT_FALSE(takes_an_initial_value<::std::string_view>);
}
