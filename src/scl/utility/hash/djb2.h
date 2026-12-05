#pragma once

/**
 * @file djb2.h
 * @brief djb2a hash of 64 bits, the variant of the djb2 hash with an exclusive or.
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
     * @brief Computes the djb2a hash value of 64 bits over a range of bytes.
     * @ingroup scl_utility_hash
     *
     * The function computes `h = (h * 33) ^ byte` for each byte of @p range. It runs both at run
     * time and in constant evaluation, and throws nothing where traversing @p range throws nothing.
     *
     * An empty range leaves @p h unchanged. Passing the value of a previous call as @p h continues
     * that call, so two ranges hashed one after the other give the value of the two joined.
     *
     * @snippet hash/djb2/hash_djb2_example.cpp hash
     * @snippet hash/djb2/hash_djb2_example.cpp chain
     *
     * @tparam Range  Type of the range, satisfying the concept
     *                @ref scl::hash::concepts::hashable_range.
     * @param  range  Range of bytes to hash. A bounded array is refused for the reason the concept
     *                @ref scl::hash::concepts::hashable_range gives.
     * @param  h      Initial value, by default `5381`.
     * @return The hash value.
     */
    template <::scl::hash::concepts::hashable_range Range>
    [[nodiscard]]
    constexpr ::std::uint64_t djb2(Range && range, ::std::uint64_t h = 5381ull)
#ifdef SCL_DOXYGEN
        noexcept(see below)
#else
        noexcept(::scl::hash::detail::concepts::nothrow_traversable<Range>)
#endif
    {
        for (::std::ranges::range_value_t<Range> const c :
            ::scl::hash::detail::read_only(::std::forward<Range>(range)))
            // cppcheck-suppress useStlAlgorithm
            h = (h * 33ull) ^ ::scl::hash::detail::as_byte(c);
        return h;
    }

    /**
     * @brief Function object that computes @ref scl::hash::djb2 for the class template
     *        @ref scl::hash::key.
     * @ingroup scl_utility_hash
     *
     * @snippet hash/djb2/hash_djb2_example.cpp hasher
     */
    struct djb2_hasher
    {
        using result_type = ::std::uint64_t;

        template <::scl::hash::concepts::hashable_range Range>
        [[nodiscard]]
        constexpr result_type operator()(Range && range) const
            noexcept(noexcept(::scl::hash::djb2(::std::forward<Range>(range))))
        {
            return ::scl::hash::djb2(::std::forward<Range>(range));
        }
    };

} // namespace scl::hash

// =============================================================================
// Documentation
// =============================================================================

/**
 * @typedef scl::hash::djb2_hasher::result_type
 * @brief Type of the hash value, `std::uint64_t`.
 */

/**
 * @fn scl::hash::djb2_hasher::operator()(Range && range) const
 * @brief Returns @ref scl::hash::djb2 of @p range with the default initial value.
 *
 * The operator throws nothing where @ref scl::hash::djb2 throws nothing for @p range.
 *
 * @snippet hash/djb2/hash_djb2_example.cpp hasher
 *
 * @tparam Range  Type of the range, satisfying the concept
 *                @ref scl::hash::concepts::hashable_range.
 * @param  range  Range of bytes to hash.
 * @return The hash value of @p range.
 */
