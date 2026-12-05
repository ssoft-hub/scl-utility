#pragma once

/**
 * @file jenkins_one_at_a_time.h
 * @brief Jenkins one-at-a-time hash of 32 bits.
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
     * @brief Computes the Jenkins one-at-a-time hash value of 32 bits over a range of bytes.
     * @ingroup scl_utility_hash
     *
     * The function computes `h += byte`, `h += h << 10` and `h ^= h >> 6` for each byte of
     * @p range, starting from `0`. A final step computes `h += h << 3`, `h ^= h >> 11` and
     * `h += h << 15`, and the function takes no initial value, so a value of several ranges is
     * computed over the ranges joined. It runs both at run time and in constant evaluation, and
     * throws nothing where traversing @p range throws nothing.
     *
     * @snippet hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp hash
     *
     * @tparam Range  Type of the range, satisfying the concept
     *                @ref scl::hash::concepts::hashable_range.
     * @param  range  Range of bytes to hash. A bounded array is refused for the reason the concept
     *                @ref scl::hash::concepts::hashable_range gives.
     * @return The hash value.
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
        auto && source = ::scl::hash::detail::read_only(::std::forward<Range>(range));
#if defined(__GNUC__) && !defined(__clang__)
        // With GCC no other measured loop is faster at every length.
        constexpr auto loop = ::scl::hash::detail::byte_loop::grouped;
#else
        // With Clang and MSVC no other measured loop is faster at every length.
        constexpr auto loop = ::scl::hash::detail::byte_loop::range;
#endif
        ::std::uint32_t h = ::scl::hash::detail::fold_bytes<loop>(
            source, ::std::uint32_t{0}, [](::std::uint32_t value, ::std::uint8_t const byte) noexcept {
            value += byte;
            value += value << 10;
            value ^= value >> 6;
            return value;
        });

        h += h << 3;
        h ^= h >> 11;
        h += h << 15;

        return h;
    }

    /**
     * @brief Function object that computes @ref scl::hash::jenkins_one_at_a_time for the class
     *        template @ref scl::hash::key.
     * @ingroup scl_utility_hash
     *
     * @snippet hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp hasher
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
 * @brief Type of the hash value, `std::uint32_t`.
 */

/**
 * @fn scl::hash::jenkins_one_at_a_time_hasher::operator()(Range && range) const
 * @brief Returns @ref scl::hash::jenkins_one_at_a_time of @p range.
 *
 * The operator throws nothing where @ref scl::hash::jenkins_one_at_a_time throws nothing for
 * @p range.
 *
 * @snippet hash/jenkins_one_at_a_time/hash_jenkins_one_at_a_time_example.cpp hasher
 *
 * @tparam Range  Type of the range, satisfying the concept
 *                @ref scl::hash::concepts::hashable_range.
 * @param  range  Range of bytes to hash.
 * @return The hash value of @p range.
 */
