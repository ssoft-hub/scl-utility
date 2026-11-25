#include <gtest_utils.h>

#include "hash_test_ranges.h"

#include <scl/utility/hash/concepts.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <forward_list>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

/**
 * @file
 * @brief Tests of the concepts scl::hash::concepts::byte_element,
 *        scl::hash::concepts::integer_element and scl::hash::concepts::hashable_range: the elements
 *        and the ranges a hash function of the group takes.
 */

namespace
{
    /**
     * A hash function of the caller's own, constrained by the concept
     * scl::hash::concepts::hashable_range.
     */
    template <::scl::hash::concepts::hashable_range Range>
    constexpr ::std::uint64_t rolling(Range && range)
    {
        ::std::uint64_t h = 0;
        for (::std::ranges::range_value_t<Range> const c : static_cast<Range &&>(range))
            h = (h * 31ull) + static_cast<::std::uint8_t>(c);
        return h;
    }

    /**
     * Satisfied when the function template rolling takes an argument of @p Range.
     */
    template <typename Range>
    concept rolling_takes = requires(Range & range) { rolling(range); };
} // namespace

/**
 * @test The concept scl::hash::concepts::byte_element holds for a trivially copyable type of one
 *       byte that is not empty.
 */
TEST(HashConceptsTest, ByteElementHoldsForATriviallyCopyableTypeOfOneByte)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_element<char>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_element<signed char>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_element<unsigned char>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_element<char8_t>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_element<::std::byte>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_element<hash_test::byte_enum>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_element<hash_test::one_byte>);
}

/**
 * @test The concept scl::hash::concepts::byte_element does not hold for a type wider than one byte.
 */
TEST(HashConceptsTest, ByteElementFailsForAWiderType)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_element<char16_t>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_element<int>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_element<hash_test::two_bytes>);
}

/**
 * @test The concept scl::hash::concepts::byte_element does not hold for a type of one byte that is
 *       not trivially copyable.
 */
TEST(HashConceptsTest, ByteElementFailsForATypeThatIsNotTriviallyCopyable)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_element<hash_test::counted_byte>);
}

/**
 * @test The concept scl::hash::concepts::byte_element does not hold for an empty class.
 */
TEST(HashConceptsTest, ByteElementFailsForAnEmptyClass)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_element<hash_test::empty>);
}

/**
 * @test The concept scl::hash::concepts::integer_element holds for an integer type and
 *       an enumeration of any width.
 */
TEST(HashConceptsTest, IntegerElementHoldsForAnIntegerOrAnEnumeration)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::integer_element<char>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::integer_element<char16_t>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::integer_element<::std::uint32_t>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::integer_element<hash_test::byte_enum>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::integer_element<hash_test::wide_enum>);
}

/**
 * @test The concept scl::hash::concepts::integer_element does not hold for a floating-point type.
 */
TEST(HashConceptsTest, IntegerElementFailsForAFloatingPointType)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::integer_element<double>);
}

/**
 * @test The concept scl::hash::concepts::integer_element does not hold for a class.
 */
TEST(HashConceptsTest, IntegerElementFailsForAClass)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::integer_element<hash_test::one_byte>);
}

/**
 * @test The concept scl::hash::concepts::hashable_range holds for a range of one-byte elements that
 *       is not a bounded array, a std::array and a view over an array included.
 */
TEST(HashConceptsTest, HashableRangeHoldsForAByteRangeThatIsNoBoundedArray)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::hashable_range<::std::string_view>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::hashable_range<::std::span<char const>>);
    STATIC_EXPECT_TRUE((::scl::hash::concepts::hashable_range<::std::span<char const, 4>>));
    STATIC_EXPECT_TRUE((::scl::hash::concepts::hashable_range<::std::array<char, 64>>));
    STATIC_EXPECT_TRUE(::scl::hash::concepts::hashable_range<::std::vector<::std::byte>>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::hashable_range<::std::forward_list<char>>);
    STATIC_EXPECT_TRUE(
        ::scl::hash::concepts::hashable_range<decltype(::std::views::all(::std::declval<char (&)[64]>()))>);
}

/**
 * @test The concept scl::hash::concepts::hashable_range does not hold for a bounded array of any
 *       element, a string literal included.
 */
TEST(HashConceptsTest, HashableRangeFailsForABoundedArray)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::hashable_range<char[64]>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::hashable_range<char const(&)[6]>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::hashable_range<::std::byte[4]>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::hashable_range<unsigned char[4]>);
}

/**
 * @test The concept scl::hash::concepts::hashable_range does not hold for a range of elements wider
 *       than one byte.
 */
TEST(HashConceptsTest, HashableRangeFailsForAWiderElement)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::hashable_range<::std::u16string_view>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::hashable_range<::std::vector<int>>);
}

/**
 * @test The concept scl::hash::concepts::hashable_range does not hold for a type that is no range.
 */
TEST(HashConceptsTest, HashableRangeFailsForATypeThatIsNoRange)
{
    STATIC_EXPECT_FALSE(::scl::hash::concepts::hashable_range<int>);
}

/**
 * @test A function template of the caller's own constrained by the concept
 *       scl::hash::concepts::hashable_range takes a range the hash functions of the group take and
 *       refuses a bounded array.
 */
TEST(HashConceptsTest, HashableRangeGivesAFunctionOfTheCallerTheInputOfTheGroup)
{
    STATIC_EXPECT_TRUE(rolling_takes<::std::string_view>);
    STATIC_EXPECT_FALSE(rolling_takes<char[4]>);
    STATIC_EXPECT_EQ(rolling(::std::string_view{"ab"}), (97U * 31U) + 98U);
}
