#include <gtest_utils.h>

#include "hash_test_ranges.h"

#include <scl/utility/hash/byte_view.h>
#include <scl/utility/hash/djb2.h>
#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>
#include <scl/utility/hash/siphash.h>

#include <array>
#include <cstddef>
#include <ranges>
#include <span>
#include <string_view>
#include <vector>

/**
 * @file
 * @brief Tests of what every hash function of the group does with its range: the ranges it takes
 *        and the exceptions their traversal lets through.
 */

namespace
{
    /**
     * Satisfied when the function object @p Hasher takes an argument of @p Range.
     */
    template <typename Hasher, typename Range>
    concept hasher_takes = requires(Range & range) { Hasher{}(range); };

    /**
     * The text every range of the cases below holds.
     */
    constexpr ::std::string_view abc{"abc"};
} // namespace

/**
 * @test Every hash function of the group hashes a range whose sentinel is of a type of its own.
 */
TEST(HashInputTest, EveryHashFunctionHashesARangeWithASentinelOfItsOwnType)
{
    ::std::string_view const text{"abcx"};
    auto const taken = ::std::views::take_while(text, [](char const c) { return c != 'x'; });

    EXPECT_EQ(::scl::hash::fnv1a(taken), ::scl::hash::fnv1a(abc));
    EXPECT_EQ(::scl::hash::djb2(taken), ::scl::hash::djb2(abc));
    EXPECT_EQ(::scl::hash::sdbm(taken), ::scl::hash::sdbm(abc));
    EXPECT_EQ(::scl::hash::jenkins_one_at_a_time(taken), ::scl::hash::jenkins_one_at_a_time(abc));
    EXPECT_EQ(::scl::hash::siphash(taken), ::scl::hash::siphash(abc));
}

/**
 * @test Every hash function of the group hashes a range traversed only through a reference to
 *       a non-constant.
 */
TEST(HashInputTest, EveryHashFunctionHashesARangeTraversedOnlyWhileMutable)
{
    auto counted = abc | ::std::views::transform(hash_test::mutable_identity{});

    EXPECT_EQ(::scl::hash::fnv1a(counted), ::scl::hash::fnv1a(abc));
    EXPECT_EQ(::scl::hash::djb2(counted), ::scl::hash::djb2(abc));
    EXPECT_EQ(::scl::hash::sdbm(counted), ::scl::hash::sdbm(abc));
    EXPECT_EQ(::scl::hash::jenkins_one_at_a_time(counted), ::scl::hash::jenkins_one_at_a_time(abc));
    EXPECT_EQ(::scl::hash::siphash(counted), ::scl::hash::siphash(abc));
}

/**
 * @test A hash function of the group reads a range whose reference is a proxy through its element
 *       type.
 */
TEST(HashInputTest, AHashFunctionReadsAProxyReferenceThroughTheElementType)
{
    hash_test::throwing_range<hash_test::throwing_operation::conversion> const proxied;

    EXPECT_EQ(::scl::hash::fnv1a(proxied), ::scl::hash::fnv1a(abc));
}

/**
 * @test A hash function of the group reads a range of std::byte as the values of its bytes.
 */
TEST(HashInputTest, AHashFunctionReadsBytesAsTheirValues)
{
    static constexpr ::std::byte bytes[]{::std::byte{'a'}, ::std::byte{'b'}, ::std::byte{'c'}};

    STATIC_EXPECT_EQ(::scl::hash::fnv1a(::std::span{bytes}), ::scl::hash::fnv1a(abc));
}

/**
 * @test Every hash function of the group reads a named container whose copies share one buffer
 *       through a reference to a constant, so hashing it does not separate the buffer.
 */
TEST(HashInputTest, EveryHashFunctionReadsANamedContainerThroughAReferenceToAConstant)
{
    hash_test::shared_buffer named;

    named.held->mutable_reads = 0;
    [[maybe_unused]]
    auto const by_fnv1a = ::scl::hash::fnv1a(named);
    EXPECT_EQ(named.held->mutable_reads, 0);

    named.held->mutable_reads = 0;
    [[maybe_unused]]
    auto const by_djb2 = ::scl::hash::djb2(named);
    EXPECT_EQ(named.held->mutable_reads, 0);

    named.held->mutable_reads = 0;
    [[maybe_unused]]
    auto const by_sdbm = ::scl::hash::sdbm(named);
    EXPECT_EQ(named.held->mutable_reads, 0);

    named.held->mutable_reads = 0;
    [[maybe_unused]]
    auto const by_jenkins = ::scl::hash::jenkins_one_at_a_time(named);
    EXPECT_EQ(named.held->mutable_reads, 0);

    named.held->mutable_reads = 0;
    [[maybe_unused]]
    auto const by_siphash = ::scl::hash::siphash(named);
    EXPECT_EQ(named.held->mutable_reads, 0);
}

/**
 * @test A hash function of the group reads a temporary container whose copies share one buffer
 *       through a reference to a constant.
 */
TEST(HashInputTest, AHashFunctionReadsATemporaryContainerThroughAReferenceToAConstant)
{
    hash_test::shared_buffer const source;
    [[maybe_unused]]
    auto const by_fnv1a = ::scl::hash::fnv1a(hash_test::shared_buffer{source});

    EXPECT_EQ(source.held->mutable_reads, 0);
}

/**
 * @test A hash function of the group reads, through a reference to a non-constant, a range whose
 *       traversal through a reference to a constant gives a wider element, because its concept
 *       weighed the element of that traversal.
 */
TEST(HashInputTest, AHashFunctionTraversesTheElementItsConceptWeighed)
{
    hash_test::widening_range source;

    EXPECT_EQ(::scl::hash::fnv1a(source), ::scl::hash::fnv1a(abc));
}

/**
 * @test A hash function of the group throws nothing where no operation of the traversal throws.
 */
TEST(HashInputTest, AHashFunctionThrowsNothingWhereTheTraversalThrowsNothing)
{
    using hash_test::throwing_operation;

    STATIC_EXPECT_TRUE(
        noexcept(::scl::hash::fnv1a(
            ::std::declval<hash_test::throwing_range<throwing_operation::none> &>())));
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::fnv1a(::std::declval<hash_test::shared_buffer &>())));
    STATIC_EXPECT_TRUE(
        noexcept(::scl::hash::fnv1a(
            ::std::declval<hash_test::mutable_throwing_range<throwing_operation::none> &>())));
}

/**
 * @test A hash function of the group may throw where any one operation of the traversal may throw:
 *       the call of `begin` or of `end`, the comparison, the increment, the dereference and
 *       the conversion of the reference to the element type.
 */
TEST(HashInputTest, AHashFunctionMayThrowWhereOneOperationOfTheTraversalMayThrow)
{
    using hash_test::throwing_operation;
    using hash_test::throwing_range;

    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<throwing_range<throwing_operation::begin> &>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<throwing_range<throwing_operation::end> &>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<throwing_range<throwing_operation::compare> &>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<throwing_range<throwing_operation::increment> &>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<throwing_range<throwing_operation::dereference> &>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<throwing_range<throwing_operation::conversion> &>())));
}

/**
 * @test A hash function of the group may throw where the comparison of the iterator with a sentinel
 *       of another type may throw.
 */
TEST(HashInputTest, AHashFunctionMayThrowWhereTheComparisonWithTheSentinelMayThrow)
{
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<hash_test::distinct_sentinel_range &>())));
}

/**
 * @test Every function object of the group takes a range of one-byte elements and refuses a bounded
 *       array and a range of wider elements, as the function template it calls does.
 */
TEST(HashInputTest, EveryHasherTakesTheInputOfItsFunction)
{
    STATIC_EXPECT_TRUE((hasher_takes<::scl::hash::fnv1a_hasher, ::std::string_view>));
    STATIC_EXPECT_TRUE((hasher_takes<::scl::hash::djb2_hasher, ::std::string_view>));
    STATIC_EXPECT_TRUE((hasher_takes<::scl::hash::sdbm_hasher, ::std::string_view>));
    STATIC_EXPECT_TRUE((hasher_takes<::scl::hash::jenkins_one_at_a_time_hasher, ::std::string_view>));
    STATIC_EXPECT_TRUE((hasher_takes<::scl::hash::siphash_hasher<>, ::std::string_view>));

    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::fnv1a_hasher, char[4]>));
    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::djb2_hasher, char[4]>));
    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::sdbm_hasher, char[4]>));
    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::jenkins_one_at_a_time_hasher, char[4]>));
    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::siphash_hasher<>, char[4]>));

    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::fnv1a_hasher, ::std::u16string_view>));
    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::djb2_hasher, ::std::u16string_view>));
    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::sdbm_hasher, ::std::u16string_view>));
    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::jenkins_one_at_a_time_hasher, ::std::u16string_view>));
    STATIC_EXPECT_FALSE((hasher_takes<::scl::hash::siphash_hasher<>, ::std::u16string_view>));
}
