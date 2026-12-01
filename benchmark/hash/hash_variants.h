#pragma once

// Variants of the shipped hash functions of the group, each giving the shipped value for any input.

#include <scl/utility/hash/siphash.h>

#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <utility>

namespace scl::benchmarks
{
    struct fnv1a_step
    {
        static constexpr ::std::uint64_t initial = 14695981039346656037ull;

        static constexpr ::std::uint64_t step(::std::uint64_t h, ::std::uint8_t const byte) noexcept
        {
            h ^= byte;
            return h * 1099511628211ull;
        }

        static constexpr ::std::uint64_t finish(::std::uint64_t const h) noexcept { return h; }
    };

    struct djb2_step
    {
        static constexpr ::std::uint64_t initial = 5381ull;

        static constexpr ::std::uint64_t step(::std::uint64_t const h, ::std::uint8_t const byte) noexcept
        {
            return (h * 33ull) ^ byte;
        }

        static constexpr ::std::uint64_t finish(::std::uint64_t const h) noexcept { return h; }
    };

    struct sdbm_step
    {
        static constexpr ::std::uint64_t initial = 0ull;

        static constexpr ::std::uint64_t step(::std::uint64_t const h, ::std::uint8_t const byte) noexcept
        {
            return byte + (h << 6) + (h << 16) - h;
        }

        static constexpr ::std::uint64_t finish(::std::uint64_t const h) noexcept { return h; }
    };

    struct jenkins_step
    {
        static constexpr ::std::uint32_t initial = 0;

        static constexpr ::std::uint32_t step(::std::uint32_t h, ::std::uint8_t const byte) noexcept
        {
            h += byte;
            h += h << 10;
            h ^= h >> 6;
            return h;
        }

        static constexpr ::std::uint32_t finish(::std::uint32_t h) noexcept
        {
            h += h << 3;
            h ^= h >> 11;
            h += h << 15;
            return h;
        }
    };

    template <typename Step>
    constexpr auto pointer_loop(char const * const data, ::std::size_t const size) noexcept
    {
        auto h = Step::initial;
        for (::std::size_t i = 0; i < size; ++i)
            h = Step::step(h, static_cast<::std::uint8_t>(data[i]));
        return Step::finish(h);
    }

    template <typename Step>
    constexpr auto range_loop(char const * const data, ::std::size_t const size) noexcept
    {
        auto h = Step::initial;
        for (char const c : ::std::string_view{data, size})
            h = Step::step(h, static_cast<::std::uint8_t>(c));
        return Step::finish(h);
    }

    template <typename Step>
    constexpr auto unrolled_loop(char const * const data, ::std::size_t const size) noexcept
    {
        auto h = Step::initial;
        ::std::size_t i = 0;
        for (; i + 4 <= size; i += 4)
        {
            h = Step::step(h, static_cast<::std::uint8_t>(data[i]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 1]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 2]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 3]));
        }
        for (; i < size; ++i)
            h = Step::step(h, static_cast<::std::uint8_t>(data[i]));
        return Step::finish(h);
    }

    // The first 0 to 3 bytes one at a time, then groups of four bytes with no tail, the loop of
    // groups testing the position.
    template <typename Step>
    constexpr auto head_loop(char const * const data, ::std::size_t const size) noexcept
    {
        auto h = Step::initial;
        ::std::size_t i = 0;
        for (::std::size_t const head = size % 4; i < head; ++i)
            h = Step::step(h, static_cast<::std::uint8_t>(data[i]));
        for (; i < size; i += 4)
        {
            h = Step::step(h, static_cast<::std::uint8_t>(data[i]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 1]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 2]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 3]));
        }
        return Step::finish(h);
    }

    // The same, the loop of groups testing the remaining length.
    template <typename Step>
    constexpr auto head_le_loop(char const * const data, ::std::size_t const size) noexcept
    {
        auto h = Step::initial;
        ::std::size_t i = 0;
        for (::std::size_t const head = size % 4; i < head; ++i)
            h = Step::step(h, static_cast<::std::uint8_t>(data[i]));
        for (; i + 4 <= size; i += 4)
        {
            h = Step::step(h, static_cast<::std::uint8_t>(data[i]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 1]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 2]));
            h = Step::step(h, static_cast<::std::uint8_t>(data[i + 3]));
        }
        return Step::finish(h);
    }

    struct sip_state
    {
        ::std::uint64_t v0;
        ::std::uint64_t v1;
        ::std::uint64_t v2;
        ::std::uint64_t v3;

        constexpr explicit sip_state(::scl::hash::siphash_key const key) noexcept
            : v0{key.k0 ^ 0x736f6d6570736575ull}
            , v1{key.k1 ^ 0x646f72616e646f6dull}
            , v2{key.k0 ^ 0x6c7967656e657261ull}
            , v3{key.k1 ^ 0x7465646279746573ull}
        {}

        constexpr void compress(::std::uint64_t const m) noexcept
        {
            v3 ^= m;
            ::scl::hash::detail::sip_round(v0, v1, v2, v3);
            ::scl::hash::detail::sip_round(v0, v1, v2, v3);
            v0 ^= m;
        }

        constexpr ::std::uint64_t finish(::std::uint64_t const last) noexcept
        {
            compress(last);
            v2 ^= 0xffull;
            ::scl::hash::detail::sip_round(v0, v1, v2, v3);
            ::scl::hash::detail::sip_round(v0, v1, v2, v3);
            ::scl::hash::detail::sip_round(v0, v1, v2, v3);
            ::scl::hash::detail::sip_round(v0, v1, v2, v3);
            return v0 ^ v1 ^ v2 ^ v3;
        }
    };

    // The word of eight bytes is assembled by shifts, so it is little-endian on every platform.
    constexpr ::std::uint64_t load_by_shifts(char const * const p) noexcept
    {
        ::std::uint64_t m = 0;
        for (int i = 0; i < 8; ++i)
            m |= static_cast<::std::uint64_t>(static_cast<::std::uint8_t>(p[i])) << (8 * i);
        return m;
    }

    constexpr ::std::uint64_t load_by_copy(char const * const p) noexcept
    {
        if (::std::is_constant_evaluated() || ::std::endian::native != ::std::endian::little)
            return load_by_shifts(p);
        ::std::uint64_t m;
        ::std::memcpy(&m, p, sizeof(m));
        return m;
    }

    template <::std::uint64_t (*Load)(char const *) noexcept>
    constexpr ::std::uint64_t siphash_blocks(
        char const * const data, ::std::size_t const size,
        ::scl::hash::siphash_key const key = ::scl::hash::siphash_default_key) noexcept
    {
        sip_state state{key};
        ::std::size_t const whole = size - size % 8;
        for (::std::size_t i = 0; i < whole; i += 8)
            state.compress(Load(data + i));

        ::std::uint64_t m = ::std::uint64_t{size & 0xffU} << 56;
        for (::std::size_t i = whole; i < size; ++i)
            m |= static_cast<::std::uint64_t>(static_cast<::std::uint8_t>(data[i])) << (8 * (i - whole));
        return state.finish(m);
    }

    // The tail taken by a switch, as the reference implementation of SipHash does.
    template <::std::uint64_t (*Load)(char const *) noexcept>
    constexpr ::std::uint64_t siphash_blocks_switch(
        char const * const data, ::std::size_t const size,
        ::scl::hash::siphash_key const key = ::scl::hash::siphash_default_key) noexcept
    {
        sip_state state{key};
        ::std::size_t const whole = size - size % 8;
        for (::std::size_t i = 0; i < whole; i += 8)
            state.compress(Load(data + i));

        char const * const tail = data + whole;
        ::std::uint64_t m = ::std::uint64_t{size & 0xffU} << 56;
        auto byte = [tail](int const i) noexcept {
            return static_cast<::std::uint64_t>(static_cast<::std::uint8_t>(tail[i])) << (8 * i);
        };
        switch (size % 8)
        {
        case 7:
            m |= byte(6);
            [[fallthrough]];
        case 6:
            m |= byte(5);
            [[fallthrough]];
        case 5:
            m |= byte(4);
            [[fallthrough]];
        case 4:
            m |= byte(3);
            [[fallthrough]];
        case 3:
            m |= byte(2);
            [[fallthrough]];
        case 2:
            m |= byte(1);
            [[fallthrough]];
        case 1:
            m |= byte(0);
            break;
        default:
            break;
        }
        return state.finish(m);
    }

    // A range that is not contiguous: eight bytes gathered in an inner loop with no test of the
    // block end at each byte.
    template <typename Range>
    constexpr ::std::uint64_t siphash_gathered(
        Range && range, ::scl::hash::siphash_key const key = ::scl::hash::siphash_default_key)
    {
        sip_state state{key};
        auto position = ::std::ranges::begin(range);
        auto const last = ::std::ranges::end(range);
        ::std::size_t length = 0;
        for (;;)
        {
            ::std::uint64_t m = 0;
            int shift = 0;
            for (; shift < 64 && position != last; shift += 8, ++position)
                m |= static_cast<::std::uint64_t>(::scl::hash::detail::as_byte(*position)) << shift;
            length += static_cast<::std::size_t>(shift / 8);
            if (shift < 64)
                return state.finish(m | (::std::uint64_t{length & 0xffU} << 56));
            state.compress(m);
        }
    }

    // SDBM is linear modulo 2^64, so N bytes fold into h * 65599^N plus a sum independent of h.
    template <::std::size_t N>
    constexpr ::std::uint64_t sdbm_powers(char const * const data, ::std::size_t const size) noexcept
    {
        constexpr auto power = [](::std::size_t k) {
            ::std::uint64_t p = 1;
            while (k-- > 0)
                p *= 65599ull;
            return p;
        };
        constexpr ::std::uint64_t whole = power(N);
        ::std::uint64_t h = 0;
        ::std::size_t i = 0;
        for (; i + N <= size; i += N)
        {
            ::std::uint64_t sum = 0;
            [&sum, &data, &i, &power]<::std::size_t... J>(::std::index_sequence<J...>) {
                ((sum += static_cast<::std::uint64_t>(static_cast<::std::uint8_t>(data[i + J])) *
                         power(N - 1 - J)),
                    ...);
            }(::std::make_index_sequence<N>{});
            h = h * whole + sum;
        }
        for (; i < size; ++i)
            h = static_cast<::std::uint8_t>(data[i]) + (h << 6) + (h << 16) - h;
        return h;
    }

    // Blocks copied by std::memcpy, and the tail of an input of at least eight bytes taken from
    // the last eight bytes by one load and a shift.
    constexpr ::std::uint64_t siphash_overlap(
        char const * const data, ::std::size_t const size,
        ::scl::hash::siphash_key const key = ::scl::hash::siphash_default_key) noexcept
    {
        sip_state state{key};
        ::std::size_t const whole = size - size % 8;
        for (::std::size_t i = 0; i < whole; i += 8)
            state.compress(load_by_copy(data + i));

        ::std::uint64_t m = ::std::uint64_t{size & 0xffU} << 56;
        ::std::size_t const rest = size % 8;
        if (rest != 0)
        {
            if (size >= 8)
                m |= load_by_copy(data + size - 8) >> (64 - 8 * rest);
            else
                for (::std::size_t i = 0; i < rest; ++i)
                    m |= static_cast<::std::uint64_t>(static_cast<::std::uint8_t>(data[i])) << (8 * i);
        }
        return state.finish(m);
    }

    // The function scl::hash::siphash as in version 0.1.4, one byte at a time.
    template <typename Range>
    constexpr ::std::uint64_t released_siphash(
        Range && range, ::scl::hash::siphash_key const key = ::scl::hash::siphash_default_key)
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

        m |= ::std::uint64_t{len & 0xffU} << 56;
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

    // The function scl::hash::sdbm as in version 0.1.4, one byte at a time.
    template <typename Range>
    constexpr ::std::uint64_t released_sdbm(Range && range, ::std::uint64_t h = 0ull)
    {
        for (::std::ranges::range_value_t<Range> const c :
            ::scl::hash::detail::read_only(::std::forward<Range>(range)))
            h = ::scl::hash::detail::as_byte(c) + (h << 6) + (h << 16) - h;
        return h;
    }

    // SDBM over any range, four bytes summed by Horner's scheme into a sum that does not depend on
    // h, and h multiplied by the power of the multiplier once per four bytes.
    template <typename Range>
    constexpr ::std::uint64_t sdbm_gathered(Range && range, ::std::uint64_t h = 0ull)
    {
        constexpr ::std::uint64_t powers[5]{1ull, 65599ull, 65599ull * 65599ull,
            65599ull * 65599ull * 65599ull, 65599ull * 65599ull * 65599ull * 65599ull};
        auto position = ::std::ranges::begin(range);
        auto last = ::std::ranges::end(range);
        for (;;)
        {
            ::std::uint64_t sum = 0;
            int n = 0;
            for (; n < 4 && position != last; ++n)
            {
                sum = sum * 65599ull + ::scl::hash::detail::as_byte(*position);
                ++position;
            }
            h = h * powers[n] + sum;
            if (n < 4)
                return h;
        }
    }

    // The same, the four steps written out, each followed by its test of the end of the range.
    template <typename Range>
    constexpr ::std::uint64_t sdbm_steps(Range && range, ::std::uint64_t h = 0ull)
    {
        constexpr ::std::uint64_t p1 = 65599ull;
        constexpr ::std::uint64_t p2 = p1 * p1;
        constexpr ::std::uint64_t p3 = p2 * p1;
        constexpr ::std::uint64_t p4 = p3 * p1;
        auto position = ::std::ranges::begin(range);
        auto last = ::std::ranges::end(range);
        for (;;)
        {
            if (position == last)
                return h;
            ::std::uint64_t sum = ::scl::hash::detail::as_byte(*position);
            ++position;
            if (position == last)
                return h * p1 + sum;
            sum = sum * p1 + ::scl::hash::detail::as_byte(*position);
            ++position;
            if (position == last)
                return h * p2 + sum;
            sum = sum * p1 + ::scl::hash::detail::as_byte(*position);
            ++position;
            if (position == last)
                return h * p3 + sum;
            sum = sum * p1 + ::scl::hash::detail::as_byte(*position);
            ++position;
            h = h * p4 + sum;
        }
    }

    // A block of K bytes folds into h * 65599^K plus the dot product of its bytes with the powers
    // 65599^(K-1) .. 65599^0.
    template <::std::size_t K>
    struct sdbm_powers_table
    {
        static constexpr ::std::array<::std::uint64_t, K + 1> make() noexcept
        {
            ::std::array<::std::uint64_t, K + 1> powers{};
            ::std::uint64_t q = 1;
            for (::std::size_t j = K; j-- > 0;)
            {
                powers[j] = q;
                q *= 65599ull;
            }
            powers[K] = q;
            return powers;
        }
        // p[j] = 65599^(K-1-j) for j < K, and p[K] = 65599^K.
        static constexpr ::std::array<::std::uint64_t, K + 1> p = make();
    };

    template <::std::size_t K>
    constexpr ::std::uint64_t sdbm_blocks(char const * const data, ::std::size_t const size) noexcept
    {
        constexpr auto const & p = sdbm_powers_table<K>::p;
        ::std::uint64_t h = 0;
        ::std::size_t i = 0;
        for (; i + K <= size; i += K)
        {
            ::std::uint64_t sum = 0;
            for (::std::size_t j = 0; j < K; ++j)
                sum += static_cast<::std::uint64_t>(static_cast<::std::uint8_t>(data[i + j])) * p[j];
            h = h * p[K] + sum;
        }
        for (; i < size; ++i)
            h = static_cast<::std::uint8_t>(data[i]) + (h << 6) + (h << 16) - h;
        return h;
    }

    // Each power of the blocks is split into its 32-bit halves, so each product multiplies two
    // unsigned 32-bit integers into 64 bits.
    template <::std::size_t K>
    struct sdbm_split_table
    {
        static constexpr ::std::array<::std::uint32_t, K> make_low() noexcept
        {
            ::std::array<::std::uint32_t, K> values{};
            for (::std::size_t j = 0; j < K; ++j)
                values[j] = static_cast<::std::uint32_t>(sdbm_powers_table<K>::p[j]);
            return values;
        }
        static constexpr ::std::array<::std::uint32_t, K> make_high() noexcept
        {
            ::std::array<::std::uint32_t, K> values{};
            for (::std::size_t j = 0; j < K; ++j)
                values[j] = static_cast<::std::uint32_t>(sdbm_powers_table<K>::p[j] >> 32);
            return values;
        }
        static constexpr ::std::array<::std::uint32_t, K> low = make_low();
        static constexpr ::std::array<::std::uint32_t, K> high = make_high();
    };

    template <::std::size_t K>
    constexpr ::std::uint64_t sdbm_split(char const * const data, ::std::size_t const size) noexcept
    {
        constexpr auto const & low = sdbm_split_table<K>::low;
        constexpr auto const & high = sdbm_split_table<K>::high;
        constexpr ::std::uint64_t whole = sdbm_powers_table<K>::p[K];
        ::std::uint64_t h = 0;
        ::std::size_t i = 0;
        for (; i + K <= size; i += K)
        {
            ::std::uint64_t sum_low = 0;
            ::std::uint64_t sum_high = 0;
            for (::std::size_t j = 0; j < K; ++j)
            {
                ::std::uint32_t const b = static_cast<::std::uint8_t>(data[i + j]);
                sum_low += static_cast<::std::uint64_t>(b) * low[j];
                sum_high += static_cast<::std::uint64_t>(b) * high[j];
            }
            h = h * whole + (sum_low + (sum_high << 32));
        }
        for (; i < size; ++i)
            h = static_cast<::std::uint8_t>(data[i]) + (h << 6) + (h << 16) - h;
        return h;
    }

    inline constexpr ::std::uint64_t sdbm_p1 = 65599ull;
    inline constexpr ::std::uint64_t sdbm_p2 = sdbm_p1 * sdbm_p1;
    inline constexpr ::std::uint64_t sdbm_p3 = sdbm_p2 * sdbm_p1;
    inline constexpr ::std::uint64_t sdbm_p4 = sdbm_p3 * sdbm_p1;

    constexpr ::std::uint64_t sdbm_byte(char const c) noexcept
    {
        return static_cast<::std::uint8_t>(c);
    }

    // Groups of four bytes, and the last one to three bytes folded in one step by the power of
    // their count, with no loop over the tail.
    constexpr ::std::uint64_t sdbm_tail_switch(char const * const data, ::std::size_t const size) noexcept
    {
        ::std::uint64_t h = 0;
        ::std::size_t i = 0;
        for (; i + 4 <= size; i += 4)
            h = h * sdbm_p4 +
                (sdbm_byte(data[i]) * sdbm_p3 + sdbm_byte(data[i + 1]) * sdbm_p2 +
                    sdbm_byte(data[i + 2]) * sdbm_p1 + sdbm_byte(data[i + 3]));
        switch (size - i)
        {
        case 3:
            return h * sdbm_p3 +
                (sdbm_byte(data[i]) * sdbm_p2 + sdbm_byte(data[i + 1]) * sdbm_p1 + sdbm_byte(data[i + 2]));
        case 2:
            return h * sdbm_p2 + (sdbm_byte(data[i]) * sdbm_p1 + sdbm_byte(data[i + 1]));
        case 1:
            return h * sdbm_p1 + sdbm_byte(data[i]);
        default:
            return h;
        }
    }

    // The first one to three bytes folded first, so the groups of four end the input with no tail.
    constexpr ::std::uint64_t sdbm_head(char const * const data, ::std::size_t const size) noexcept
    {
        ::std::uint64_t h = 0;
        ::std::size_t i = 0;
        for (::std::size_t const head = size % 4; i < head; ++i)
            h = h * sdbm_p1 + sdbm_byte(data[i]);
        for (; i < size; i += 4)
            h = h * sdbm_p4 +
                (sdbm_byte(data[i]) * sdbm_p3 + sdbm_byte(data[i + 1]) * sdbm_p2 +
                    sdbm_byte(data[i + 2]) * sdbm_p1 + sdbm_byte(data[i + 3]));
        return h;
    }

    // One byte at a time below eight bytes, and groups of four from eight bytes on.
    constexpr ::std::uint64_t sdbm_short(char const * const data, ::std::size_t const size) noexcept
    {
        ::std::uint64_t h = 0;
        ::std::size_t i = 0;
        if (size >= 8)
            for (; i + 4 <= size; i += 4)
                h = h * sdbm_p4 +
                    (sdbm_byte(data[i]) * sdbm_p3 + sdbm_byte(data[i + 1]) * sdbm_p2 +
                        sdbm_byte(data[i + 2]) * sdbm_p1 + sdbm_byte(data[i + 3]));
        for (; i < size; ++i)
            h = sdbm_byte(data[i]) + (h << 6) + (h << 16) - h;
        return h;
    }
} // namespace scl::benchmarks
