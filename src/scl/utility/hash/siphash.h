#pragma once

/**
 * @file siphash.h
 * @brief SipHash-2-4, a keyed hash of 64 bits.
 * @ingroup scl_utility_hash
 */

#include <scl/utility/hash/concepts.h>

#include <bit>
#include <cstddef>
#include <cstdint>
#include <ranges>
#include <utility>

#include "detail/base.h"

namespace scl::hash
{
    /**
     * @brief Secret key of 128 bits for @ref scl::hash::siphash.
     * @ingroup scl_utility_hash
     *
     * A key drawn from a random source at run time keeps a caller who does not know it from
     * choosing inputs that collide in a hash table. A fixed key serves identifiers computed at
     * compile time and the case labels of a switch statement.
     *
     * @snippet hash/siphash/hash_siphash_example.cpp random
     */
    struct siphash_key
    {
        ::std::uint64_t k0{};
        ::std::uint64_t k1{};
    };

    namespace detail
    {
        constexpr void sip_round(
            ::std::uint64_t & v0, ::std::uint64_t & v1, ::std::uint64_t & v2, ::std::uint64_t & v3) noexcept
        {
            v0 += v1;
            v1 = ::std::rotl(v1, 13);
            v1 ^= v0;
            v0 = ::std::rotl(v0, 32);
            v2 += v3;
            v3 = ::std::rotl(v3, 16);
            v3 ^= v2;
            v0 += v3;
            v3 = ::std::rotl(v3, 21);
            v3 ^= v0;
            v2 += v1;
            v1 = ::std::rotl(v1, 17);
            v1 ^= v2;
            v2 = ::std::rotl(v2, 32);
        }
    } // namespace detail

    /**
     * @brief Key of the test vectors of SipHash, the bytes `0x00` to `0x0f` in order.
     * @ingroup scl_utility_hash
     *
     * Every caller knows this key, so it gives no protection against inputs chosen to collide.
     */
    inline constexpr siphash_key siphash_default_key{.k0 = 0x0706050403020100ull, .k1 = 0x0f0e0d0c0b0a0908ull};

    /**
     * @brief Computes the SipHash-2-4 hash value of 64 bits over a range of bytes under a key.
     * @ingroup scl_utility_hash
     *
     * The function reads @p range in blocks of 8 bytes, the least significant byte first, and runs
     * 2 rounds of compression per block and 4 rounds of finalisation, as SipHash-2-4 specifies.
     * Inputs that collide cannot be chosen without @p key when the key is drawn at run time and
     * kept secret. The function runs both at run time and in constant evaluation, and throws
     * nothing where traversing @p range throws nothing.
     *
     * @snippet hash/siphash/hash_siphash_example.cpp fixed
     *
     * @tparam Range  Type of the range, satisfying the concept
     *                @ref scl::hash::concepts::hashable_range.
     * @param  range  Range of bytes to hash. A bounded array is refused for the reason the concept
     *                @ref scl::hash::concepts::hashable_range gives.
     * @param  key    Secret key, by default @ref scl::hash::siphash_default_key.
     * @return The hash value.
     */
    template <::scl::hash::concepts::hashable_range Range>
    [[nodiscard]]
    constexpr ::std::uint64_t siphash(
        Range && range, ::scl::hash::siphash_key const key = ::scl::hash::siphash_default_key)
#ifdef SCL_DOXYGEN
        noexcept(see below)
#else
        noexcept(::scl::hash::detail::concepts::nothrow_traversable<Range>)
#endif
    {
        ::std::uint64_t v0 = key.k0 ^ 0x736f6d6570736575ull;
        ::std::uint64_t v1 = key.k1 ^ 0x646f72616e646f6dull;
        ::std::uint64_t v2 = key.k0 ^ 0x6c7967656e657261ull;
        ::std::uint64_t v3 = key.k1 ^ 0x7465646279746573ull;

        ::std::uint64_t m = 0;
        ::std::size_t len = 0;
        int shift = 0;

        for (::std::ranges::range_value_t<Range> const c :
            ::scl::hash::detail::read_only(::std::forward<Range>(range)))
        {
            m |= static_cast<::std::uint64_t>(::scl::hash::detail::as_byte(c)) << shift;
            shift += 8;
            ++len;

            if (shift == 64)
            {
                v3 ^= m;
                ::scl::hash::detail::sip_round(v0, v1, v2, v3);
                ::scl::hash::detail::sip_round(v0, v1, v2, v3);
                v0 ^= m;
                m = 0;
                shift = 0;
            }
        }

        // The last byte of the last block holds the length of the input modulo 256.
        m |= static_cast<::std::uint64_t>(len & 0xffull) << 56;
        v3 ^= m;
        ::scl::hash::detail::sip_round(v0, v1, v2, v3);
        ::scl::hash::detail::sip_round(v0, v1, v2, v3);
        v0 ^= m;

        v2 ^= 0xffull;
        ::scl::hash::detail::sip_round(v0, v1, v2, v3);
        ::scl::hash::detail::sip_round(v0, v1, v2, v3);
        ::scl::hash::detail::sip_round(v0, v1, v2, v3);
        ::scl::hash::detail::sip_round(v0, v1, v2, v3);

        return v0 ^ v1 ^ v2 ^ v3;
    }

    /**
     * @brief Function object that computes @ref scl::hash::siphash under the key @p Key for
     *        the class template @ref scl::hash::key.
     * @ingroup scl_utility_hash
     *
     * The key is a template argument, so hashers with different keys are different types.
     *
     * @snippet hash/siphash/hash_siphash_example.cpp hasher
     *
     * @tparam Key  Secret key, by default @ref scl::hash::siphash_default_key.
     */
    template <::scl::hash::siphash_key Key = ::scl::hash::siphash_default_key>
    struct siphash_hasher
    {
        using result_type = ::std::uint64_t;

        template <::scl::hash::concepts::hashable_range Range>
        [[nodiscard]]
        constexpr result_type operator()(Range && range) const
            noexcept(noexcept(::scl::hash::siphash(::std::forward<Range>(range), Key)))
        {
            return ::scl::hash::siphash(::std::forward<Range>(range), Key);
        }
    };

} // namespace scl::hash

// =============================================================================
// Documentation
// =============================================================================

/**
 * @var scl::hash::siphash_key::k0
 * @brief Low 64 bits of the key.
 */

/**
 * @var scl::hash::siphash_key::k1
 * @brief High 64 bits of the key.
 */

/**
 * @typedef scl::hash::siphash_hasher::result_type
 * @brief Type of the hash value, `std::uint64_t`.
 */

/**
 * @fn scl::hash::siphash_hasher::operator()(Range && range) const
 * @brief Returns @ref scl::hash::siphash of @p range under the key `Key`.
 *
 * The operator throws nothing where @ref scl::hash::siphash throws nothing for @p range.
 *
 * @snippet hash/siphash/hash_siphash_example.cpp hasher
 *
 * @tparam Range  Type of the range, satisfying the concept
 *                @ref scl::hash::concepts::hashable_range.
 * @param  range  Range of bytes to hash.
 * @return The hash value of @p range.
 */
