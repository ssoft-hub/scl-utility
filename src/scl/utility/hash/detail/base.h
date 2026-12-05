#pragma once

/**
 * @file base.h
 * @brief Shared input preparation for the ScL hash functions.
 * @internal
 * @ingroup scl_utility_hash
 */

#include <scl/utility/attribute/inline.h>
#include <scl/utility/hash/concepts.h>

#include <bit>
#include <concepts>
#include <cstdint>
#include <ranges>
#include <type_traits>
#include <utility>

namespace scl::hash::detail::concepts
{
    /**
     * @brief Satisfied when a range-for loop over @p Range throws nothing.
     * @internal
     * @ingroup scl_utility_hash
     *
     * The loop calls `std::ranges::begin` and `std::ranges::end`, compares the iterator with
     * the sentinel, increments and dereferences the iterator, and converts the reference to
     * the element type. The concept requires each of these operations to be `noexcept`. Destroying
     * an iterator or a sentinel throws nothing because the concept `std::ranges::range` requires
     * it, and copying or destroying an element throws nothing because the concept
     * @ref scl::hash::concepts::byte_element stands beside this one on every declaration.
     *
     * The customisation point objects `std::ranges::begin` and `std::ranges::end` return
     * a decay-copy of the iterator. A standard library that counts that copy in their specification
     * reports `false` for an iterator whose move constructor can throw, although the loop moves
     * nothing, so the concept follows the stricter of the two readings.
     *
     * @tparam Range  Range to check.
     */
    template <typename Range>
    concept nothrow_iterable = ::std::ranges::range<Range> &&
        ::std::is_nothrow_convertible_v<
            ::std::ranges::range_reference_t<Range>, ::std::ranges::range_value_t<Range>> &&
        requires(Range & range, ::std::ranges::iterator_t<Range> & position, ::std::ranges::sentinel_t<Range> & last) {
            {
                ::std::ranges::begin(range)
            } noexcept;
            {
                ::std::ranges::end(range)
            } noexcept;
            {
                position != last
            } noexcept;
            {
                ++position
            } noexcept;
            {
                *position
            } noexcept;
        };

    /**
     * @brief Satisfied when @p Range can be traversed through a constant reference with the same
     *        element type.
     * @internal
     * @ingroup scl_utility_hash
     *
     * A range whose constant traversal yields a wider element than its mutable traversal does not
     * satisfy the concept. The constraint that accepted the range checked the mutable element, and
     * the loop converts every element to that type, so a wider element would reach the hash value
     * narrowed.
     *
     * @tparam Range  Range to check.
     */
    template <typename Range>
    concept same_element_as_const = ::std::ranges::range<Range const> &&
        ::std::same_as<::std::ranges::range_value_t<Range const>, ::std::ranges::range_value_t<Range>>;
} // namespace scl::hash::detail::concepts

namespace scl::hash::detail
{
    /**
     * @brief Returns @p range as a constant reference where its element type stays the same, and
     *        unchanged otherwise.
     * @internal
     * @ingroup scl_utility_hash
     *
     * A container whose copies share one buffer makes its own copy of the buffer when it is read
     * through a non-constant reference. A hash function only reads, so it reads through a constant
     * reference wherever the range allows it. A view over a mutable object still reaches that
     * object mutably, however the view itself is qualified.
     *
     * @tparam Range  Type of the range.
     * @param  range  Range to read.
     * @return @p range as a constant reference, or @p range forwarded unchanged.
     */
    template <typename Range>
    [[nodiscard]]
    constexpr decltype(auto) read_only(Range && range) noexcept
    {
        if constexpr (::scl::hash::detail::concepts::same_element_as_const<::std::remove_reference_t<Range>>)
            return ::std::as_const(range);
        else
            return ::std::forward<Range>(range);
    }
} // namespace scl::hash::detail

namespace scl::hash::detail::concepts
{
    /**
     * @brief Satisfied when a hash function traverses @p Range without throwing.
     * @internal
     * @ingroup scl_utility_hash
     *
     * A hash function traverses the range that @ref scl::hash::detail::read_only returns for it.
     *
     * @tparam Range  Type of the argument of the hash function.
     */
    template <typename Range>
    concept nothrow_traversable = ::scl::hash::detail::concepts::nothrow_iterable<
        decltype(::scl::hash::detail::read_only(::std::declval<Range &&>()))>;
} // namespace scl::hash::detail::concepts

namespace scl::hash::detail
{
    /**
     * @brief Returns a named @p range as @ref scl::hash::detail::read_only returns it, and
     *        a temporary unchanged.
     * @internal
     * @ingroup scl_utility_hash
     *
     * The range adaptor object `std::views::all` builds a `std::ranges::ref_view` over a constant
     * reference, and over a temporary that view dangles after the full expression. Given
     * the temporary as an rvalue, the adaptor builds a `std::ranges::owning_view`, which keeps
     * the source alive, so a temporary is passed through unchanged.
     *
     * @tparam Range  Type of the range.
     * @param  range  Range to view.
     * @return @p range read through @ref scl::hash::detail::read_only when it is an lvalue, and
     *         @p range forwarded unchanged otherwise.
     */
    template <typename Range>
    [[nodiscard]]
    constexpr decltype(auto) view_source(Range && range) noexcept
    {
        if constexpr (::std::is_lvalue_reference_v<Range>)
            return ::scl::hash::detail::read_only(range);
        else
            return ::std::forward<Range>(range);
    }

    /**
     * @brief The view the function template @ref scl::hash::byte_view builds over a source of type
     *        @p Range.
     * @internal
     * @ingroup scl_utility_hash
     *
     * @tparam Range  Type of the source.
     */
    template <typename Range>
    using viewed_source_t =
        ::std::views::all_t<decltype(::scl::hash::detail::view_source(::std::declval<Range &&>()))>;

    /**
     * @brief Returns the bits of a one-byte @p value as `std::uint8_t`.
     * @internal
     * @ingroup scl_utility_hash
     *
     * @tparam Element  Type of the element.
     * @param  value    Element to convert.
     * @return The bits of @p value.
     */
    template <::scl::hash::concepts::byte_element Element>
    [[nodiscard]]
    SCL_FORCE_INLINE
    constexpr ::std::uint8_t as_byte(Element const value) noexcept
    {
        return ::std::bit_cast<::std::uint8_t>(value);
    }

    /**
     * @brief Returns the bits of @p value as an unsigned integer of the width of @p Element.
     * @internal
     * @ingroup scl_utility_hash
     *
     * The function template @ref scl::hash::byte_view reads the result one byte at a time,
     * the least significant byte first. The trait `std::make_unsigned_t` maps an enumeration to
     * an unsigned integer type of the same width.
     *
     * @tparam Element  Type of the element.
     * @param  value    Element to convert.
     * @return The bits of @p value.
     */
    template <::scl::hash::concepts::integer_element Element>
    [[nodiscard]]
    SCL_FORCE_INLINE
    constexpr auto element_bits(Element const value) noexcept
    {
        if constexpr (sizeof(Element) == 1)
            return ::scl::hash::detail::as_byte(value);
        else
            return static_cast<::std::make_unsigned_t<Element>>(value);
    }

    /**
     * @brief The type @ref scl::hash::detail::element_bits returns for @p Element.
     * @internal
     * @ingroup scl_utility_hash
     *
     * @tparam Element  Type of the element.
     */
    template <typename Element>
    using element_bits_t = decltype(::scl::hash::detail::element_bits(::std::declval<Element>()));

    /**
     * @brief The range a view of @p View traverses: the container under a `std::ranges::ref_view`
     *        or a `std::ranges::owning_view`, and @p View itself otherwise.
     * @internal
     * @ingroup scl_utility_hash
     *
     * The standard declares the functions `begin` and `end` of these two views without `noexcept`,
     * though each only calls the function of its container, so the guarantee of a traversal is read
     * from the container.
     *
     * @tparam View  Type of the view, constant where it is traversed through a reference to
     *               a constant.
     */
    template <typename View>
    struct traversed_range
    {
        using type = View;
    };

    /**
     * @brief The container under a `std::ranges::ref_view`, which the view refers to.
     * @internal
     * @ingroup scl_utility_hash
     *
     * @tparam Range  Type of the container.
     */
    template <typename Range>
    struct traversed_range<::std::ranges::ref_view<Range>>
    {
        using type = Range;
    };

    /**
     * @brief The container under a constant `std::ranges::ref_view`, which the view still refers to
     *        as it is.
     * @internal
     * @ingroup scl_utility_hash
     *
     * @tparam Range  Type of the container.
     */
    template <typename Range>
    struct traversed_range<::std::ranges::ref_view<Range> const>
    {
        using type = Range;
    };

    /**
     * @brief The container a `std::ranges::owning_view` owns.
     * @internal
     * @ingroup scl_utility_hash
     *
     * @tparam Range  Type of the container.
     */
    template <typename Range>
    struct traversed_range<::std::ranges::owning_view<Range>>
    {
        using type = Range;
    };

    /**
     * @brief The container a constant `std::ranges::owning_view` owns, traversed as a constant.
     * @internal
     * @ingroup scl_utility_hash
     *
     * @tparam Range  Type of the container.
     */
    template <typename Range>
    struct traversed_range<::std::ranges::owning_view<Range> const>
    {
        using type = Range const;
    };

    /**
     * @brief The type @ref scl::hash::detail::traversed_range gives for @p View.
     * @internal
     * @ingroup scl_utility_hash
     *
     * @tparam View  Type of the view.
     */
    template <typename View>
    using traversed_range_t = ::scl::hash::detail::traversed_range<View>::type;
} // namespace scl::hash::detail
