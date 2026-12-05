#pragma once

/**
 * @file base.h
 * @brief Shared input preparation for the ScL hash functions.
 * @internal
 * @ingroup scl_utility_hash
 */

#include <scl/utility/hash/concepts.h>

#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstring>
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

namespace scl::hash::detail::concepts
{
    /**
     * @brief Satisfied when the elements of @p Range lie in one block of memory whose address and
     *        length are taken without an exception.
     * @internal
     * @ingroup scl_utility_hash
     *
     * A hash function reads such a range through the address of its first element and its length,
     * and the result does not change, since each element is one byte.
     * A range of volatile elements is read one element at a time, since `std::memcpy` does not
     * take the address of a volatile object.
     *
     * @tparam Range  Range to check.
     */
    template <typename Range>
    concept nothrow_contiguous = ::std::ranges::contiguous_range<Range> &&
        ::std::ranges::sized_range<Range> &&
        !::std::is_volatile_v<::std::remove_reference_t<::std::ranges::range_reference_t<Range>>> &&
        requires(Range & range) {
            {
                ::std::ranges::data(range)
            } noexcept;
            {
                ::std::ranges::size(range)
            } noexcept;
        };
} // namespace scl::hash::detail::concepts

namespace scl::hash::detail
{
    /**
     * @brief Returns the unsigned integer whose bytes, the least significant first, are those at
     *        @p bytes.
     * @internal
     * @ingroup scl_utility_hash
     *
     * At run time on a platform that stores the least significant byte first the function copies
     * the bytes by `std::memcpy`, which a compiler turns into one load. Elsewhere, and in constant
     * evaluation, where `std::memcpy` is not available, it assembles the integer by shifts.
     *
     * @tparam Word     Unsigned integer type to return.
     * @tparam Element  Type of the element.
     * @param  bytes    Address of the first of `sizeof(Word)` elements.
     * @return The integer.
     */
    template <::std::unsigned_integral Word, ::scl::hash::concepts::byte_element Element>
    [[nodiscard]]
    constexpr Word load_word(Element const * const bytes) noexcept
    {
        if (!::std::is_constant_evaluated() && ::std::endian::native == ::std::endian::little)
        {
            Word word{};
            ::std::memcpy(&word, bytes, sizeof(Word));
            return word;
        }
        Word word{};
        for (::std::size_t i = 0; i < sizeof(Word); ++i)
            // NOLINTNEXTLINE(cppcoreguidelines-pro-bounds-pointer-arithmetic): contiguous range
            word |= static_cast<Word>(static_cast<Word>(::scl::hash::detail::as_byte(bytes[i])) << (8 * i));
        return word;
    }

    /**
     * @brief The form of the loop by which @ref scl::hash::detail::fold_bytes reads a contiguous
     *        source.
     * @internal
     * @ingroup scl_utility_hash
     *
     * The enumerator `range` names one byte at each iteration of a range-based `for` over the
     * source, and the enumerator `indexed` one byte at each iteration of a loop over the index of
     * a byte. The enumerator `grouped` names the first `length % 4` bytes taken one at a time and
     * the other bytes taken four at each iteration.
     */
    enum class byte_loop : ::std::uint8_t
    {
        range,
        indexed,
        grouped
    };

    /**
     * @brief Applies @p step to the value and to each byte of @p source in order, starting from
     *        @p h, and returns the last value.
     * @internal
     * @ingroup scl_utility_hash
     *
     * Where @p source satisfies the concept
     * @ref scl::hash::detail::concepts::nothrow_contiguous, the function reads it by the loop
     * @p Loop names. Otherwise it takes one byte at each iteration of a range-based `for` over
     * @p source. The value is the same for every form of the loop.
     *
     * @tparam Loop    Form of the loop over a contiguous source.
     * @tparam Source  Type of the source, as @ref scl::hash::detail::read_only returns it, with no
     *                 reference.
     * @tparam Value   Type of the value.
     * @tparam Step    Type of the function object that takes the value and a byte and returns
     *                 the next value.
     * @param  source  Range of bytes to read.
     * @param  h       Initial value.
     * @param  step    Function object applied to each byte.
     * @return The value after the last byte, or @p h for an empty @p source.
     */
    template <::scl::hash::detail::byte_loop Loop, typename Source, typename Value, typename Step>
    [[nodiscard]]
    constexpr Value fold_bytes(Source & source, Value h, Step const step) noexcept(
        ::scl::hash::detail::concepts::nothrow_iterable<Source> &&
        ::std::is_nothrow_invocable_v<Step const &, Value, ::std::uint8_t>)
    {
        constexpr bool contiguous =
            ::scl::hash::detail::concepts::nothrow_contiguous<::std::remove_reference_t<Source>>;
        if constexpr (contiguous && Loop != ::scl::hash::detail::byte_loop::range)
        {
            auto const * const bytes = ::std::ranges::data(source);
            auto const length = static_cast<::std::size_t>(::std::ranges::size(source));
            ::std::size_t i = 0;
            // NOLINTBEGIN(cppcoreguidelines-pro-bounds-pointer-arithmetic): contiguous range
            if constexpr (Loop == ::scl::hash::detail::byte_loop::grouped)
            {
                for (::std::size_t const head = length % 4; i < head; ++i)
                    h = step(h, ::scl::hash::detail::as_byte(bytes[i]));
                // The bytes left form whole groups, so a test of the position alone is exact.
#ifdef __clang__
                // Clang generates the faster code from a test of the position.
                for (; i < length; i += 4)
#else
                // GCC generates the faster code from a test of the remaining length, and MSVC code
                // no slower beyond the effect of code placement.
                for (; i + 4 <= length; i += 4)
#endif
                {
                    h = step(h, ::scl::hash::detail::as_byte(bytes[i]));
                    h = step(h, ::scl::hash::detail::as_byte(bytes[i + 1]));
                    h = step(h, ::scl::hash::detail::as_byte(bytes[i + 2]));
                    h = step(h, ::scl::hash::detail::as_byte(bytes[i + 3]));
                }
            }
            else
            {
                for (; i < length; ++i)
                    h = step(h, ::scl::hash::detail::as_byte(bytes[i]));
            }
            // NOLINTEND(cppcoreguidelines-pro-bounds-pointer-arithmetic)
            return h;
        }
        else
        {
            for (::std::ranges::range_value_t<Source> const c : source)
                // cppcheck-suppress useStlAlgorithm
                h = step(h, ::scl::hash::detail::as_byte(c));
            return h;
        }
    }
} // namespace scl::hash::detail
