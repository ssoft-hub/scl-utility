#pragma once

/**
 * @file jenkins_one_at_a_time.h
 * @brief Jenkins one-at-a-time hash algorithm, 32-bit.
 * @ingroup scl_utility_hash
 */

#include <scl/utility/hash/concepts.h>

#include <cstdint>
#include <ranges>
#include <utility>

#include "detail/base.h"

namespace scl::hash
{
    /**
     * @brief Computes a Jenkins one-at-a-time 32-bit hash over a byte range.
     * @ingroup scl_utility_hash
     *
     * Implements Bob Jenkins' one-at-a-time hash algorithm. Each byte is
     * mixed into the accumulator with bit-shifts and XOR operations, followed
     * by a finalization step that ensures full avalanche:
     * @code
     *   // Per-byte mixing:
     *   h += static_cast<std::uint8_t>(c);
     *   h += h << 10;
     *   h ^= h >> 6;
     *
     *   // Finalization:
     *   h += h << 3;
     *   h ^= h >> 11;
     *   h += h << 15;
     * @endcode
     *
     * @note Jenkins one-at-a-time is a **32-bit** algorithm by definition. It returns
     *       `std::uint32_t`, unlike the 64-bit algorithms in this module.
     *       Use @ref scl::hash::fnv1a or @ref scl::hash::djb2 when a 64-bit
     *       hash value is required.
     *
     * The function is `constexpr`, allowing compile-time hash computation.
     *
     * @tparam Range  Any type satisfying @ref scl::hash::concepts::hashable_range - a range
     *                of trivially copyable non-empty elements one byte wide that is not a
     *                bounded array.
     *                `std::string_view`, `std::string`, `std::span<std::byte>` and a byte
     *                vector are such types.
     * @param  range  Input range to hash.
     * @note   The bytes the range spans are the bytes hashed, and an array is refused.
     *         The caller should name the bytes with a `std::string_view` object - `"text"sv` is
     *         one -
     *         or with a `std::span` object. See @ref scl::hash::concepts::hashable_range for
     *         the reason and for what naming a partly filled buffer takes.
     * @return 32-bit Jenkins one-at-a-time hash value of the input range.
     *
     * @par Compile-time example
     * @code
     * #include <scl/utility/hash/jenkins_one_at_a_time.h>
     *
     * #include <string_view>
     *
     * using namespace std::string_view_literals;
     *
     * constexpr auto h = scl::hash::jenkins_one_at_a_time("hello"sv);
     * static_assert(h != 0);
     * @endcode
     */
    template <::scl::hash::concepts::hashable_range Range>
    [[nodiscard]]
    constexpr ::std::uint32_t jenkins_one_at_a_time(Range && range)
#ifdef SCL_DOXYGEN
        noexcept(see below)
#else
        noexcept(::scl::hash::detail::concepts::nothrow_traversable<Range>)
#endif
    {
        ::std::uint32_t h = 0;

        for (::std::ranges::range_value_t<Range> const c :
            ::scl::hash::detail::read_only(::std::forward<Range>(range)))
        {
            h += ::scl::hash::detail::as_byte(c);
            h += h << 10;
            h ^= h >> 6;
        }

        h += h << 3;
        h ^= h >> 11;
        h += h << 15;

        return h;
    }

    /**
     * @brief Callable wrapper around @ref jenkins_one_at_a_time for use with @ref scl::hash::key.
     * @ingroup scl_utility_hash
     * @note `value_type` deduced as `std::uint32_t` (Jenkins one-at-a-time is 32-bit).
     */
    struct jenkins_one_at_a_time_hasher
    {
        using result_type = ::std::uint32_t;

        template <::scl::hash::concepts::hashable_range Range>
        [[nodiscard]]
        constexpr result_type operator()(Range && range) const
            noexcept(noexcept(::scl::hash::jenkins_one_at_a_time(::std::forward<Range>(range))))
        {
            return ::scl::hash::jenkins_one_at_a_time(::std::forward<Range>(range));
        }
    };

} // namespace scl::hash

// =============================================================================
// Documentation
// =============================================================================

/**
 * @typedef scl::hash::jenkins_one_at_a_time_hasher::result_type
 * @brief Hash value type produced by this hasher — `std::uint32_t`, as Jenkins
 *        one-at-a-time is a 32-bit hash.
 */

/**
 * @fn scl::hash::jenkins_one_at_a_time_hasher::operator()(Range && range) const
 * @brief Hashes @p range with @ref scl::hash::jenkins_one_at_a_time.
 *
 * @tparam Range  Any type satisfying @ref scl::hash::concepts::hashable_range - a range of
 *                trivially copyable non-empty elements one byte wide that is not a bounded
 *                array.
 * @param  range  Input range to hash.
 * @return 32-bit Jenkins one-at-a-time hash value of @p range.
 */
