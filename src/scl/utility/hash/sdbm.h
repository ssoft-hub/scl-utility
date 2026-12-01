#pragma once

/**
 * @file sdbm.h
 * @brief SDBM hash of 64 bits.
 * @ingroup scl_utility_hash
 */

#include <scl/utility/hash/concepts.h>

#include <cstddef>
#include <cstdint>
#include <ranges>
#include <type_traits>
#include <utility>

#include "detail/base.h"

namespace scl::hash
{
    /**
     * @brief Computes the SDBM hash value of 64 bits over a range of bytes.
     * @ingroup scl_utility_hash
     *
     * The function computes `h = byte + (h << 6) + (h << 16) - h` for each byte of @p range. It
     * runs both at run time and in constant evaluation, and throws nothing where traversing
     * @p range throws nothing.
     *
     * An empty range leaves @p h unchanged. Passing the value of a previous call as @p h continues
     * that call, so two ranges hashed one after the other give the value of the two joined.
     *
     * @snippet hash/sdbm/hash_sdbm_example.cpp hash
     * @snippet hash/sdbm/hash_sdbm_example.cpp chain
     *
     * @tparam Range  Type of the range, satisfying the concept
     *                @ref scl::hash::concepts::hashable_range.
     * @param  range  Range of bytes to hash. A bounded array is refused for the reason the concept
     *                @ref scl::hash::concepts::hashable_range gives.
     * @param  h      Initial value, by default `0`.
     * @return The hash value.
     */
    template <::scl::hash::concepts::hashable_range Range>
    [[nodiscard]]
    constexpr ::std::uint64_t sdbm(Range && range, ::std::uint64_t h = 0ull)
#ifdef SCL_DOXYGEN
        noexcept(see below)
#else
        noexcept(::scl::hash::detail::concepts::nothrow_traversable<Range>)
#endif
    {
        auto && source = ::scl::hash::detail::read_only(::std::forward<Range>(range));
        using source_type = ::std::remove_reference_t<decltype(source)>;

        // A step multiplies by 65599 and adds a byte, both modulo 2 to the power 64, so 4 steps
        // give h * 65599^4 plus a sum of the 4 bytes by lower powers, which does not depend on h.
        constexpr ::std::uint64_t p1 = 65599ull;
        constexpr ::std::uint64_t p2 = p1 * p1;
        constexpr ::std::uint64_t p3 = p2 * p1;
        constexpr ::std::uint64_t p4 = p3 * p1;

        if constexpr (::scl::hash::detail::concepts::nothrow_contiguous<source_type>)
        {
            auto const * const bytes = ::std::ranges::data(source);
            auto const length = static_cast<::std::size_t>(::std::ranges::size(source));
            ::std::size_t i = 0;
            // NOLINTBEGIN(cppcoreguidelines-pro-bounds-pointer-arithmetic): contiguous range
#if defined(_MSC_VER) && !defined(__clang__)
            // With MSVC no other measured loop is faster at every length.
            for (; i + 4 <= length; i += 4)
                h = (h * p4) +
                    ((::scl::hash::detail::as_byte(bytes[i]) * p3) +
                        (::scl::hash::detail::as_byte(bytes[i + 1]) * p2) +
                        (::scl::hash::detail::as_byte(bytes[i + 2]) * p1) +
                        ::scl::hash::detail::as_byte(bytes[i + 3]));
            switch (length - i)
            {
            case 3:
                return (h * p3) +
                    ((::scl::hash::detail::as_byte(bytes[i]) * p2) +
                        (::scl::hash::detail::as_byte(bytes[i + 1]) * p1) +
                        ::scl::hash::detail::as_byte(bytes[i + 2]));
            case 2:
                return (h * p2) +
                    ((::scl::hash::detail::as_byte(bytes[i]) * p1) +
                        ::scl::hash::detail::as_byte(bytes[i + 1]));
            case 1:
                return (h * p1) + ::scl::hash::detail::as_byte(bytes[i]);
            default:
                return h;
            }
#else
            // With GCC and Clang no other measured loop is faster at every length.
            for (::std::size_t const head = length % 4; i < head; ++i)
                h = (h * p1) + ::scl::hash::detail::as_byte(bytes[i]);
#ifdef __clang__
            // Clang takes the test of the position, which gives it the faster loop in fold_bytes.
            for (; i < length; i += 4)
#else
            // GCC takes the test of the remaining length, which gives it the faster loop in
            // fold_bytes.
            for (; i + 4 <= length; i += 4)
#endif
                h = (h * p4) +
                    ((::scl::hash::detail::as_byte(bytes[i]) * p3) +
                        (::scl::hash::detail::as_byte(bytes[i + 1]) * p2) +
                        (::scl::hash::detail::as_byte(bytes[i + 2]) * p1) +
                        ::scl::hash::detail::as_byte(bytes[i + 3]));
            return h;
#endif
            // NOLINTEND(cppcoreguidelines-pro-bounds-pointer-arithmetic)
        }
        else
        {
            using element_type = ::std::ranges::range_value_t<Range>;
            auto position = ::std::ranges::begin(source);
            auto last = ::std::ranges::end(source);
            // Only the operator != is required to be noexcept, so the end is tested by it.
            for (;;)
            {
                if (!(position != last))
                    return h;
                ::std::uint64_t sum = ::scl::hash::detail::as_byte<element_type>(*position);
                ++position;
                if (!(position != last))
                    return (h * p1) + sum;
                sum = (sum * p1) + ::scl::hash::detail::as_byte<element_type>(*position);
                ++position;
                if (!(position != last))
                    return (h * p2) + sum;
                sum = (sum * p1) + ::scl::hash::detail::as_byte<element_type>(*position);
                ++position;
                if (!(position != last))
                    return (h * p3) + sum;
                sum = (sum * p1) + ::scl::hash::detail::as_byte<element_type>(*position);
                ++position;
                h = (h * p4) + sum;
            }
        }
    }

    /**
     * @brief Function object that computes @ref scl::hash::sdbm for the class template
     *        @ref scl::hash::key.
     * @ingroup scl_utility_hash
     *
     * @snippet hash/sdbm/hash_sdbm_example.cpp hasher
     */
    struct sdbm_hasher
    {
        using result_type = ::std::uint64_t;

        template <::scl::hash::concepts::hashable_range Range>
        [[nodiscard]]
        constexpr result_type operator()(Range && range) const
            noexcept(noexcept(::scl::hash::sdbm(::std::forward<Range>(range))))
        {
            return ::scl::hash::sdbm(::std::forward<Range>(range));
        }
    };

} // namespace scl::hash

// =============================================================================
// Documentation
// =============================================================================

/**
 * @typedef scl::hash::sdbm_hasher::result_type
 * @brief Type of the hash value, `std::uint64_t`.
 */

/**
 * @fn scl::hash::sdbm_hasher::operator()(Range && range) const
 * @brief Returns @ref scl::hash::sdbm of @p range with the default initial value.
 *
 * The operator throws nothing where @ref scl::hash::sdbm throws nothing for @p range.
 *
 * @snippet hash/sdbm/hash_sdbm_example.cpp hasher
 *
 * @tparam Range  Type of the range, satisfying the concept
 *                @ref scl::hash::concepts::hashable_range.
 * @param  range  Range of bytes to hash.
 * @return The hash value of @p range.
 */
