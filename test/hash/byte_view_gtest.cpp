#include <gtest_utils.h>

#include "hash_test_ranges.h"

#include <scl/utility/hash/byte_view.h>
#include <scl/utility/hash/concepts.h>
#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/key.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <forward_list>
#include <list>
#include <memory>
#include <ranges>
#include <span>
#include <sstream>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

using namespace ::std::string_view_literals;

/**
 * @file
 * @brief Tests of the function template scl::hash::byte_view: the bytes it gives for the elements
 *        of a range, the view it returns and the exceptions it lets through.
 */

namespace
{
    /**
     * Satisfied when the function template scl::hash::byte_view takes an lvalue of @p Range.
     */
    template <typename Range>
    concept byte_view_takes = requires(Range & range) { ::scl::hash::byte_view(range); };

    /**
     * The type of the view the function template scl::hash::byte_view returns for an lvalue of
     * @p Range.
     */
    template <typename Range>
    using view_of = decltype(::scl::hash::byte_view(::std::declval<Range &>()));

    /**
     * The type of the view the function template scl::hash::byte_view returns for an expression of
     * the type @p Source, an lvalue where @p Source is a reference and an rvalue otherwise.
     */
    template <typename Source>
    using view_from = decltype(::scl::hash::byte_view(::std::declval<Source>()));
} // namespace

/**
 * @test The view the function template scl::hash::byte_view returns gives elements of the type
 *       std::uint8_t.
 */
TEST(HashByteViewTest, ByteViewGivesBytes)
{
    STATIC_EXPECT_TRUE((
        ::std::is_same_v<::std::ranges::range_value_t<view_of<::std::u16string_view>>, ::std::uint8_t>));
}

/**
 * @test The function template scl::hash::byte_view gives the `sizeof(element)` bytes of each
 *       element, the least significant first.
 */
TEST(HashByteViewTest, ByteViewGivesTheBytesOfEachElementTheLeastSignificantFirst)
{
    static constexpr ::std::uint32_t values[]{0x04030201U, 0x08070605U};
    static constexpr ::std::uint8_t expected[]{1, 2, 3, 4, 5, 6, 7, 8};

    STATIC_EXPECT_TRUE(
        ::std::ranges::equal(::scl::hash::byte_view(::std::span{values}), ::std::span{expected}));
}

/**
 * @test The function template scl::hash::byte_view gives ten bytes for the text `u"start"`, and its
 *       hash value differs from that of the five bytes of `"start"`.
 */
TEST(HashByteViewTest, ByteViewMakesAWideTextAnotherInputThanANarrowOne)
{
    STATIC_EXPECT_EQ(::scl::hash::byte_view(u"start"sv).size(), 10U);
    STATIC_EXPECT_NE(::scl::hash::fnv1a(::scl::hash::byte_view(u"start"sv)), ::scl::hash::fnv1a("start"sv));
}

/**
 * @test The function template scl::hash::byte_view reads the high byte of an element, so
 *       the characters U+0100 and U+0200 give different hash values.
 */
TEST(HashByteViewTest, ByteViewReadsTheHighByteOfAnElement)
{
    STATIC_EXPECT_NE(
        ::scl::hash::fnv1a(::scl::hash::byte_view(u"\u0100"sv)),
        ::scl::hash::fnv1a(::scl::hash::byte_view(u"\u0200"sv)));
}

/**
 * @test The function template scl::hash::byte_view passes a one-byte element through unchanged.
 */
TEST(HashByteViewTest, ByteViewPassesAOneByteElementUnchanged)
{
    STATIC_EXPECT_EQ(::scl::hash::fnv1a(::scl::hash::byte_view("start"sv)), ::scl::hash::fnv1a("start"sv));
}

/**
 * @test The function template scl::hash::byte_view takes a range of an enumeration.
 */
TEST(HashByteViewTest, ByteViewTakesARangeOfAnEnumeration)
{
    STATIC_EXPECT_TRUE(byte_view_takes<::std::vector<hash_test::byte_enum>>);
}

/**
 * @test The function template scl::hash::byte_view refuses a range of a floating-point type.
 */
TEST(HashByteViewTest, ByteViewRefusesAFloatingPointElement)
{
    STATIC_EXPECT_FALSE(byte_view_takes<::std::vector<double>>);
}

/**
 * @test The function template scl::hash::byte_view refuses a bounded array of any element.
 */
TEST(HashByteViewTest, ByteViewRefusesABoundedArray)
{
    STATIC_EXPECT_FALSE(byte_view_takes<char[4]>);
    STATIC_EXPECT_FALSE(byte_view_takes<char16_t[4]>);
    STATIC_EXPECT_FALSE(byte_view_takes<::std::uint32_t[4]>);
}

/**
 * @test The view of the function template scl::hash::byte_view is a range the concept
 *       scl::hash::concepts::hashable_range takes.
 */
TEST(HashByteViewTest, ByteViewIsAHashableRange)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::hashable_range<view_of<::std::u16string_view>>);
    STATIC_EXPECT_TRUE(::scl::hash::concepts::hashable_range<view_of<::std::vector<int> const>>);
}

/**
 * @test The view of the function template scl::hash::byte_view refers to a named container, so
 *       a change of the container shows through the view.
 */
TEST(HashByteViewTest, ByteViewRefersToANamedContainer)
{
    ::std::vector<char16_t> text{u'A', u'B'};
    auto const bytes = ::scl::hash::byte_view(text);
    text[0] = u'C';

    EXPECT_EQ(*::std::ranges::begin(bytes), 0x43U);
}

/**
 * @test The view of the function template scl::hash::byte_view holds a copy of a named view, so
 *       a later change of the named view does not reach it.
 */
TEST(HashByteViewTest, ByteViewCopiesANamedView)
{
    ::std::u16string_view text{u"AB"};
    auto const bytes = ::scl::hash::byte_view(text);
    text = u"CD";

    EXPECT_EQ(*::std::ranges::begin(bytes), 0x41U);
}

/**
 * @test The view of the function template scl::hash::byte_view owns a container passed as
 *       a temporary, so the source outlives the expression that built the view.
 */
TEST(HashByteViewTest, ByteViewOwnsATemporaryContainer)
{
    auto const held = ::std::make_shared<::std::array<char16_t, 3>>(
        ::std::array<char16_t, 3>{u'A', u'B', u'C'});
    auto const bytes = ::scl::hash::byte_view(hash_test::counted_buffer{held});

    EXPECT_EQ(held.use_count(), 2);
    EXPECT_EQ(::scl::hash::fnv1a(bytes), ::scl::hash::fnv1a(::scl::hash::byte_view(u"ABC"sv)));
}

/**
 * @test The function template scl::hash::byte_view gives a forward range where the source is
 *       a forward range, a list and a forward list included.
 */
TEST(HashByteViewTest, ByteViewIsAForwardRangeOverAForwardSource)
{
    STATIC_EXPECT_TRUE(::std::ranges::forward_range<view_of<::std::u16string_view>>);
    STATIC_EXPECT_TRUE(::std::ranges::forward_range<view_of<::std::list<char16_t>>>);
    STATIC_EXPECT_TRUE(::std::ranges::forward_range<view_of<::std::forward_list<char16_t>>>);
}

/**
 * @test The function template scl::hash::byte_view gives an input range over a source that can be
 *       read once, and the bytes of that source.
 */
TEST(HashByteViewTest, ByteViewIsAnInputRangeOverAnInputSource)
{
    ::std::istringstream stream{"A B"};
    auto words = ::std::ranges::istream_view<char>(stream);

    STATIC_EXPECT_FALSE(::std::ranges::forward_range<view_of<decltype(words)>>);
    EXPECT_EQ(::scl::hash::fnv1a(::scl::hash::byte_view(words)), ::scl::hash::fnv1a("AB"sv));
}

/**
 * @test The function template scl::hash::byte_view takes a source that has neither random access
 *       nor a size.
 */
TEST(HashByteViewTest, ByteViewNeedsNeitherRandomAccessNorASize)
{
    ::std::forward_list<char16_t> const wide{u'A', u'B'};
    auto kept = u"AxB"sv | ::std::views::filter([](char16_t const c) { return c != u'x'; });

    EXPECT_EQ(
        ::scl::hash::fnv1a(::scl::hash::byte_view(wide)),
        ::scl::hash::fnv1a(::scl::hash::byte_view(u"AB"sv)));
    STATIC_EXPECT_TRUE(byte_view_takes<decltype(kept)>);
    STATIC_EXPECT_TRUE(byte_view_takes<::std::deque<char16_t>>);
}

/**
 * @test The view of the function template scl::hash::byte_view is sized where the source is sized,
 *       with the element count times the width of one element.
 */
TEST(HashByteViewTest, ByteViewIsSizedWhereTheSourceIsSized)
{
    STATIC_EXPECT_EQ(::scl::hash::byte_view(u"AB"sv).size(), 4U);
    STATIC_EXPECT_TRUE(::std::ranges::sized_range<view_of<::std::list<char16_t>>>);
}

/**
 * @test The view of the function template scl::hash::byte_view is not sized where the source is not
 *       sized.
 */
TEST(HashByteViewTest, ByteViewIsNotSizedWhereTheSourceIsNotSized)
{
    STATIC_EXPECT_FALSE(::std::ranges::sized_range<view_of<::std::forward_list<char16_t>>>);
}

/**
 * @test The view of the function template scl::hash::byte_view is iterated through a reference to
 *       a constant where the source is.
 */
TEST(HashByteViewTest, ByteViewIsIteratedAsAConstantWhereTheSourceIs)
{
    STATIC_EXPECT_TRUE(::std::ranges::range<view_of<::std::u16string_view> const>);
}

/**
 * @test The view of the function template scl::hash::byte_view is not iterated through a reference
 *       to a constant where the source is not.
 */
TEST(HashByteViewTest, ByteViewIsNotIteratedAsAConstantWhereTheSourceIsNot)
{
    auto kept = u"AxB"sv | ::std::views::filter([](char16_t const c) { return c != u'x'; });

    STATIC_EXPECT_FALSE(::std::ranges::range<decltype(::scl::hash::byte_view(kept)) const>);
    EXPECT_EQ(
        ::scl::hash::fnv1a(::scl::hash::byte_view(kept)),
        ::scl::hash::fnv1a(::scl::hash::byte_view(u"AB"sv)));
}

/**
 * @test The function template scl::hash::byte_view throws nothing for a view, and for a named
 *       container exactly where `std::views::all` takes the container without throwing.
 */
TEST(HashByteViewTest, ByteViewThrowsNothingWhereTakingTheSourceThrowsNothing)
{
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::byte_view(::std::declval<::std::u16string_view>())));
    STATIC_EXPECT_EQ(
        noexcept(::scl::hash::byte_view(::std::declval<::std::vector<char16_t> &>())),
        noexcept(::std::views::all(::std::declval<::std::vector<char16_t> &>())));
}

/**
 * @test The function template scl::hash::byte_view may throw where moving the source into the view
 *       may throw.
 */
TEST(HashByteViewTest, ByteViewMayThrowWhereMovingTheSourceMayThrow)
{
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::byte_view(::std::declval<hash_test::move_throwing_range>())));
}

/**
 * @test The view of the function template scl::hash::byte_view throws nothing while traversed where
 *       the traversal of the source throws nothing, so a hash function over it throws nothing
 *       either.
 */
TEST(HashByteViewTest, ByteViewTraversalThrowsNothingWhereTheSourceTraversalThrowsNothing)
{
    using hash_test::throwing_operation;

    STATIC_EXPECT_TRUE(noexcept(::scl::hash::fnv1a(::std::declval<view_from<::std::u16string_view>>())));
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::fnv1a(::std::declval<view_from<::std::u16string &>>())));
    STATIC_EXPECT_TRUE(
        noexcept(::scl::hash::fnv1a(::std::declval<view_from<::std::vector<char16_t> const &>>())));
    STATIC_EXPECT_TRUE(noexcept(::scl::hash::fnv1a(::std::declval<view_from<::std::vector<char16_t>>>())));
    STATIC_EXPECT_TRUE(
        noexcept(::scl::hash::fnv1a(
            ::std::declval<view_from<hash_test::throwing_range<throwing_operation::none> &>>())));
}

/**
 * @test The view of the function template scl::hash::byte_view may throw while traversed where any
 *       one operation of the traversal of the source may throw, the moves of its iterator and its
 *       sentinel included.
 */
TEST(HashByteViewTest, ByteViewTraversalMayThrowWhereTheSourceTraversalMayThrow)
{
    using hash_test::throwing_operation;
    using hash_test::throwing_range;

    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(
            ::std::declval<view_from<throwing_range<throwing_operation::begin> &>>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<view_from<throwing_range<throwing_operation::end> &>>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(
            ::std::declval<view_from<throwing_range<throwing_operation::compare> &>>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(
            ::std::declval<view_from<throwing_range<throwing_operation::increment> &>>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(
            ::std::declval<view_from<throwing_range<throwing_operation::dereference> &>>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(
            ::std::declval<view_from<throwing_range<throwing_operation::conversion> &>>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<view_from<hash_test::move_throwing_iterator_range &>>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<view_from<hash_test::move_throwing_sentinel_range &>>())));
    STATIC_EXPECT_FALSE(
        noexcept(::scl::hash::fnv1a(::std::declval<view_from<hash_test::distinct_sentinel_range &>>())));
}

/**
 * @test The size of the view of the function template scl::hash::byte_view throws exactly where
 *       the size of the source throws.
 */
TEST(HashByteViewTest, ByteViewSizeThrowsWhereTheSourceSizeThrows)
{
    using hash_test::throwing_operation;

    hash_test::sized_throwing_range<throwing_operation::none> safe;
    hash_test::sized_throwing_range<throwing_operation::size> risky;

    STATIC_EXPECT_TRUE(noexcept(::scl::hash::byte_view(safe).size()));
    STATIC_EXPECT_FALSE(noexcept(::scl::hash::byte_view(risky).size()));
}

/**
 * @test A key built over the view of the function template scl::hash::byte_view serves a `switch`
 *       statement on a wide string.
 */
TEST(HashByteViewTest, AKeyOverTheViewServesASwitchOnAWideString)
{
    auto const code_of = [](::std::u16string_view const command) {
        switch (::scl::hash::key<>{::scl::hash::byte_view(command)})
        {
        case ::scl::hash::key<>{::scl::hash::byte_view(u"start"sv)}:
            return 1;
        default:
            return 0;
        }
    };

    EXPECT_EQ(code_of(u"start"), 1);
    EXPECT_EQ(code_of(u"stop"), 0);
}
