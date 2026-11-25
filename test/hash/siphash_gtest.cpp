#include <gtest_utils.h>

#include <scl/utility/hash/key.h>
#include <scl/utility/hash/siphash.h>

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
 * @brief Tests of the function template scl::hash::siphash, the key scl::hash::siphash_default_key
 *        and the function object scl::hash::siphash_hasher: the SipHash-2-4 value, its key,
 *        the input they take and the exceptions they let through.
 */

namespace
{
    /**
     * The bytes `0x00` to `0x0e`, the input of the reference vectors of SipHash.
     */
    constexpr ::std::array<char, 15> reference_input{'\x00', '\x01', '\x02', '\x03', '\x04', '\x05',
        '\x06', '\x07', '\x08', '\x09', '\x0a', '\x0b', '\x0c', '\x0d', '\x0e'};

    /**
     * Returns the first @p length bytes of the reference input.
     */
    constexpr ::std::string_view reference_prefix(::std::size_t const length) noexcept
    {
        return ::std::string_view{reference_input.data(), length};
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
 *       its reference key during compilation, for inputs shorter than a block, of one block and
 *       longer than a block.
 */
TEST(SipHashTest, SiphashGivesTheReferenceValuesDuringCompilation)
{
    constexpr auto key = ::scl::hash::siphash_default_key;
    STATIC_EXPECT_EQ(::scl::hash::siphash(reference_prefix(0), key), 0x726fdb47dd0e0e31ULL);
    STATIC_EXPECT_EQ(::scl::hash::siphash(reference_prefix(1), key), 0x74f839c593dc67fdULL);
    STATIC_EXPECT_EQ(::scl::hash::siphash(reference_prefix(7), key), 0xab0200f58b01d137ULL);
    STATIC_EXPECT_EQ(::scl::hash::siphash(reference_prefix(8), key), 0x93f5f5799a932462ULL);
    STATIC_EXPECT_EQ(::scl::hash::siphash(reference_prefix(15), key), 0xa129ca6149be45e5ULL);
}

/**
 * @test The function template scl::hash::siphash gives the reference values of SipHash-2-4 at run
 *       time.
 */
TEST(SipHashTest, SiphashGivesTheReferenceValuesAtRunTime)
{
    ::std::string const input{reference_input.begin(), reference_input.end()};
    EXPECT_EQ(::scl::hash::siphash(::std::string_view{input}.substr(0, 8)), 0x93f5f5799a932462ULL);
    EXPECT_EQ(::scl::hash::siphash(::std::string_view{input}), 0xa129ca6149be45e5ULL);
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
