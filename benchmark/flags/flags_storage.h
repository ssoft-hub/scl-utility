#pragma once

#include <scl/utility/attribute/inline.h>
#include <scl/utility/flags.h>
#include <scl/utility/preprocessor/exceptions.h>

#include <algorithm>
#include <array>
#include <bit>
#include <bitset>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <type_traits>
#include <utility>

#if !SCL_HAS_EXCEPTIONS
#include <cstdlib>
#endif

namespace scl::benchmarks
{
    // Not constexpr, as in scl::flags, so a call reaching it ends constant evaluation.
    [[noreturn]]
    inline void reject_position()
    {
#if SCL_HAS_EXCEPTIONS
        throw ::std::out_of_range("enumerator value out of range");
#else
        ::std::abort();
#endif
    }

    template <typename Enum, ::std::size_t BitCount>
    constexpr ::std::size_t checked_ordinal(Enum const value)
    {
        auto const raw = +static_cast<::std::underlying_type_t<Enum>>(value);
        using raw_type = ::std::remove_const_t<decltype(raw)>;
        if constexpr (::std::is_signed_v<raw_type>)
        {
            if (raw < raw_type{0})
                reject_position();
        }
        if constexpr (sizeof(raw_type) > sizeof(::std::size_t))
        {
            if (raw > static_cast<raw_type>(::std::numeric_limits<::std::size_t>::max()))
                reject_position();
        }
        auto const position = static_cast<::std::size_t>(raw);
        if (position >= BitCount)
            reject_position();
        return position;
    }

    // The algorithms of scl::flags.
    template <typename Enum, ::std::size_t BitCount, typename Word>
    class word_flags
    {
        static constexpr ::std::size_t word_bits = ::std::numeric_limits<Word>::digits;
        static constexpr ::std::size_t word_count = (BitCount + word_bits - 1) / word_bits;

        ::std::array<Word, word_count> m_words{};

    public:
        class const_iterator
        {
            word_flags const * m_owner = nullptr;
            ::std::size_t m_position = 0;

        public:
            using iterator_concept = ::std::bidirectional_iterator_tag;
            using value_type = Enum;
            using difference_type = ::std::ptrdiff_t;

            constexpr const_iterator() noexcept = default;

            constexpr const_iterator(word_flags const * owner, ::std::size_t position) noexcept
                : m_owner{owner}
                , m_position{position}
            {}

            [[nodiscard]]
            constexpr Enum operator*() const noexcept
            {
                return static_cast<Enum>(m_position);
            }

            constexpr const_iterator & operator++() noexcept
            {
                m_position = m_owner->next_set(m_position + 1);
                return *this;
            }

            constexpr const_iterator & operator--() noexcept
            {
                m_position = m_owner->prev_set(m_position);
                return *this;
            }

            [[nodiscard]]
            constexpr bool operator==(const_iterator const & other) const noexcept
            {
                return m_position == other.m_position;
            }
        };

        constexpr word_flags() noexcept = default;

        template <::std::same_as<Enum>... Values>
        constexpr word_flags(Values... values)
        {
            (set_bit(checked_ordinal<Enum, BitCount>(values)), ...);
        }

        [[nodiscard]]
        constexpr bool operator==(word_flags const & other) const noexcept
        {
            return m_words == other.m_words;
        }

        [[nodiscard]]
        constexpr bool operator[](Enum value) const
        {
            return has_bit(checked_ordinal<Enum, BitCount>(value));
        }

        [[nodiscard]]
        constexpr bool contains(Enum value) const
        {
            return has_bit(checked_ordinal<Enum, BitCount>(value));
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        constexpr bool all_of(Values... values) const
        {
            if constexpr (word_count == 1)
            {
                auto const mask = static_cast<Word>(
                    (Word{0} | ... | (Word{1} << checked_ordinal<Enum, BitCount>(values))));
                return (m_words[0] & mask) == mask;
            }
            else
            {
                bool held = true;
                ((held = has_bit(checked_ordinal<Enum, BitCount>(values)) && held), ...);
                return held;
            }
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        constexpr bool any_of(Values... values) const
        {
            if constexpr (word_count == 1)
            {
                return (m_words[0] & (Word{0} | ... | (Word{1} << checked_ordinal<Enum, BitCount>(values)))) != 0;
            }
            else
            {
                bool held = false;
                ((held = has_bit(checked_ordinal<Enum, BitCount>(values)) || held), ...);
                return held;
            }
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        constexpr bool none_of(Values... values) const
        {
            return !any_of(values...);
        }

        [[nodiscard]]
        constexpr bool all_of(word_flags const & other) const noexcept
        {
            Word missing = 0;
            for (::std::size_t index = 0; index < word_count; ++index)
                missing = static_cast<Word>(
                    missing | (other.m_words[index] & static_cast<Word>(~m_words[index])));
            return missing == 0;
        }

        [[nodiscard]]
        constexpr bool any_of(word_flags const & other) const noexcept
        {
            Word common = 0;
            for (::std::size_t index = 0; index < word_count; ++index)
                common = static_cast<Word>(common | (m_words[index] & other.m_words[index]));
            return common != 0;
        }

        [[nodiscard]]
        constexpr bool none_of(word_flags const & other) const noexcept
        {
            return !any_of(other);
        }

        [[nodiscard]]
        constexpr bool any() const noexcept
        {
#ifdef __clang__
            // Clang turns this loop, and not a reduction or std::any_of, into a chain of or.
            // cppcheck-suppress useStlAlgorithm
            for (Word const word : m_words)
                if (word != 0)
                    return true;
            return false;
#else
            if constexpr (word_count <= 8)
                return [this]<::std::size_t... Index>(::std::index_sequence<Index...>) {
                    return (Word{0} | ... | m_words[Index]) != 0;
                }(::std::make_index_sequence<word_count>{});
            else
                return ::std::accumulate(m_words.begin(), m_words.end(), Word{0}, [](Word const held, Word const word) noexcept {
                    return static_cast<Word>(held | word);
                }) != 0;
#endif
        }

        [[nodiscard]]
        constexpr bool none() const noexcept
        {
            return !any();
        }

        [[nodiscard]]
        constexpr bool empty() const noexcept
        {
            return none();
        }

        [[nodiscard]]
        constexpr explicit operator bool() const noexcept
        {
            return any();
        }

        [[nodiscard]]
        constexpr word_flags operator|(word_flags const & other) const noexcept
        {
            word_flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<Word>(m_words[index] | other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr word_flags operator&(word_flags const & other) const noexcept
        {
            word_flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<Word>(m_words[index] & other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr word_flags operator^(word_flags const & other) const noexcept
        {
            word_flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<Word>(m_words[index] ^ other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr word_flags operator-(word_flags const & other) const noexcept
        {
            word_flags result = *this;
            return result -= other;
        }

        [[nodiscard]]
        constexpr word_flags operator|(Enum value) const
        {
            if constexpr (word_count == 1)
            {
                word_flags result = *this;
                return result |= value;
            }
            else
            {
                return with_mask(value, [](Word const word, Word const mask) noexcept {
                    return static_cast<Word>(word | mask);
                });
            }
        }

        [[nodiscard]]
        constexpr word_flags operator&(Enum value) const
        {
            if constexpr (word_count == 1)
            {
                word_flags result = *this;
                return result &= value;
            }
            else
            {
                return with_mask(value, [](Word const word, Word const mask) noexcept {
                    return static_cast<Word>(word & mask);
                });
            }
        }

        [[nodiscard]]
        constexpr word_flags operator^(Enum value) const
        {
            if constexpr (word_count == 1)
            {
                word_flags result = *this;
                return result ^= value;
            }
            else
            {
                return with_mask(value, [](Word const word, Word const mask) noexcept {
                    return static_cast<Word>(word ^ mask);
                });
            }
        }

        [[nodiscard]]
        constexpr word_flags operator-(Enum value) const
        {
            word_flags result = *this;
            return result -= value;
        }

        constexpr word_flags & operator|=(word_flags const & other) noexcept
        {
            for (::std::size_t index = 0; index < word_count; ++index)
                m_words[index] = static_cast<Word>(m_words[index] | other.m_words[index]);
            return *this;
        }

        constexpr word_flags & operator&=(word_flags const & other) noexcept
        {
            for (::std::size_t index = 0; index < word_count; ++index)
                m_words[index] = static_cast<Word>(m_words[index] & other.m_words[index]);
            return *this;
        }

        constexpr word_flags & operator^=(word_flags const & other) noexcept
        {
            for (::std::size_t index = 0; index < word_count; ++index)
                m_words[index] = static_cast<Word>(m_words[index] ^ other.m_words[index]);
            return *this;
        }

        constexpr word_flags & operator-=(word_flags const & other) noexcept
        {
            word_flags inverted = other;
            for (::std::size_t index = 0; index < word_count; ++index)
                inverted.m_words[index] = static_cast<Word>(~inverted.m_words[index]);
            for (::std::size_t index = 0; index < word_count; ++index)
                m_words[index] = static_cast<Word>(m_words[index] & inverted.m_words[index]);
            return *this;
        }

        constexpr word_flags & operator|=(Enum value)
        {
            set_bit(checked_ordinal<Enum, BitCount>(value));
            return *this;
        }

        constexpr word_flags & operator&=(Enum value)
        {
            auto const position = checked_ordinal<Enum, BitCount>(value);
            auto const target = position / word_bits;
            auto const kept = static_cast<Word>(m_words[target] & (Word{1} << (position % word_bits)));
            clear();
            m_words[target] = kept;
            return *this;
        }

        constexpr word_flags & operator^=(Enum value)
        {
            auto const position = checked_ordinal<Enum, BitCount>(value);
            m_words[position / word_bits] = static_cast<Word>(
                m_words[position / word_bits] ^ (Word{1} << (position % word_bits)));
            return *this;
        }

        constexpr word_flags & operator-=(Enum value)
        {
            auto const position = checked_ordinal<Enum, BitCount>(value);
            m_words[position / word_bits] = static_cast<Word>(
                m_words[position / word_bits] & static_cast<Word>(~(Word{1} << (position % word_bits))));
            return *this;
        }

        constexpr void clear() noexcept
        {
            // The form each compiler turns into vector stores.
#ifdef _MSC_VER
            m_words = {};
#else
            m_words.fill(0);
#endif
        }

        [[nodiscard]]
        constexpr ::std::size_t size() const noexcept
        {
#if SCL_DETAIL_FLAGS_STD_POPCOUNT
            return ::std::accumulate(
                m_words.begin(), m_words.end(), ::std::size_t{0},
                [](::std::size_t const count, Word const word) noexcept {
                return count + static_cast<::std::size_t>(::std::popcount(word));
            });
#elif SCL_DETAIL_FLAGS_MSVC_POPCNT
            if (::std::is_constant_evaluated() || !::scl::detail::flags_has_popcnt)
                return count_by_bytes_apart();
            auto const bits = [](Word const word) noexcept {
                if constexpr (sizeof(Word) == sizeof(unsigned __int64))
#if defined(_M_X64)
                    return static_cast<::std::size_t>(__popcnt64(word));
#else
                    return static_cast<::std::size_t>(
                        __popcnt(static_cast<unsigned int>(word)) +
                        __popcnt(static_cast<unsigned int>(word >> 32)));
#endif
                else
                    return static_cast<::std::size_t>(__popcnt(static_cast<unsigned int>(word)));
            };
            if constexpr (word_count <= 8)
            {
                return [this, bits]<::std::size_t... Index>(::std::index_sequence<Index...>) {
                    return (::std::size_t{0} + ... + bits(m_words[Index]));
                }(::std::make_index_sequence<word_count>{});
            }
            else
            {
                ::std::size_t count = 0;
                ::std::size_t index = 0;
                // On some processors popcnt waits for the last write of its destination register.
                for (; index + 4 <= word_count; index += 4)
                {
                    auto const first = bits(m_words[index]);
                    auto const second = bits(m_words[index + 1]);
                    auto const third = bits(m_words[index + 2]);
                    auto const fourth = bits(m_words[index + 3]);
                    count += (first + second) + (third + fourth);
                }
                for (; index < word_count; ++index)
                    count += bits(m_words[index]);
                return count;
            }
#else
            return count_by_bytes();
#endif
        }

        [[nodiscard]]
        constexpr const_iterator begin() const noexcept
        {
            return const_iterator{this, next_set(0)};
        }

        [[nodiscard]]
        constexpr const_iterator end() const noexcept
        {
            return const_iterator{this, BitCount};
        }

        [[nodiscard]]
        constexpr ::std::size_t next_set(::std::size_t from) const noexcept
        {
            if (from >= BitCount)
                return BitCount;
            auto index = from / word_bits;
            auto const rest = static_cast<Word>(m_words[index] >> (from % word_bits));
            if (rest != 0)
                return from + static_cast<::std::size_t>(::std::countr_zero(rest));
            while (++index < word_count)
                if (m_words[index] != 0)
                    return (index * word_bits) +
                        static_cast<::std::size_t>(::std::countr_zero(m_words[index]));
            return BitCount;
        }

        [[nodiscard]]
        constexpr ::std::size_t prev_set(::std::size_t before) const noexcept
        {
            while (before > 0)
            {
                auto const position = before - 1;
                auto const index = position / word_bits;
                // At the top bit of a word the mask comes out as all ones.
                auto const below = static_cast<Word>(
                    m_words[index] & static_cast<Word>((Word{2} << (position % word_bits)) - 1u));
                if (below != 0)
                    return (index * word_bits) + word_bits - 1 -
                        static_cast<::std::size_t>(::std::countl_zero(below));
                before = index * word_bits;
            }
            return before - 1;
        }

    private:
        [[nodiscard]]
        constexpr ::std::size_t count_by_bytes() const noexcept
        {
            if constexpr (word_bits < 16)
            {
                ::std::size_t count = 0;
                for (Word const word : m_words)
                    count += static_cast<::std::size_t>(::std::popcount(word));
                return count;
            }
            else
            {
                constexpr ::std::size_t words_per_sum = ::std::numeric_limits<::std::uint8_t>::max() /
                    ::std::numeric_limits<::std::uint8_t>::digits;
                constexpr auto ones = static_cast<Word>(~Word{0});
                constexpr auto pairs = static_cast<Word>(ones / 3);
                constexpr auto nibbles = static_cast<Word>(ones / 15 * 3);
                constexpr auto bytes = static_cast<Word>(ones / 255 * 15);
                constexpr auto halves = static_cast<Word>(ones / 65535 * 255);
                constexpr auto lanes = static_cast<Word>(ones / 65535);
                ::std::size_t count = 0;
                for (::std::size_t first = 0; first < word_count; first += words_per_sum)
                {
                    Word sum = 0;
                    for (::std::size_t index = first;
                        index < word_count && index < first + words_per_sum; ++index)
                    {
                        auto word = m_words[index];
                        word = static_cast<Word>(word - ((word >> 1) & pairs));
                        word = static_cast<Word>((word & nibbles) + ((word >> 2) & nibbles));
                        sum = static_cast<Word>(sum + ((word + (word >> 4)) & bytes));
                    }
                    sum = static_cast<Word>((sum & halves) + ((sum >> 8) & halves));
                    count += static_cast<::std::size_t>(static_cast<Word>(sum * lanes) >> (word_bits - 16));
                }
                return count;
            }
        }

#if SCL_DETAIL_FLAGS_MSVC_POPCNT
        [[nodiscard]]
        SCL_NOINLINE
        constexpr ::std::size_t count_by_bytes_apart() const noexcept
        {
            return count_by_bytes();
        }
#endif

        template <typename Combine>
        [[nodiscard]]
        constexpr word_flags with_mask(Enum value, Combine combine) const
        {
            auto const position = checked_ordinal<Enum, BitCount>(value);
            auto const target = position / word_bits;
            auto const bit = static_cast<Word>(Word{1} << (position % word_bits));
            word_flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<Word>(
                    combine(m_words[index], index == target ? bit : Word{0}));
            return result;
        }

        constexpr void set_bit(::std::size_t position) noexcept
        {
            m_words[position / word_bits] = static_cast<Word>(
                m_words[position / word_bits] | (Word{1} << (position % word_bits)));
        }

        [[nodiscard]]
        constexpr bool has_bit(::std::size_t position) const noexcept
        {
            return (m_words[position / word_bits] & (Word{1} << (position % word_bits))) != 0;
        }
    };

    // A baseline over words, with early exits, that scl::flags is measured against.
    template <typename Enum, ::std::size_t BitCount, typename Word>
    class baseline_flags
    {
        static constexpr ::std::size_t word_bits = ::std::numeric_limits<Word>::digits;
        static constexpr ::std::size_t word_count = (BitCount + word_bits - 1) / word_bits;

        ::std::array<Word, word_count> m_words{};

    public:
        class const_iterator
        {
            baseline_flags const * m_owner = nullptr;
            ::std::size_t m_position = 0;

        public:
            using iterator_concept = ::std::bidirectional_iterator_tag;
            using value_type = Enum;
            using difference_type = ::std::ptrdiff_t;

            constexpr const_iterator() noexcept = default;

            constexpr const_iterator(baseline_flags const * owner, ::std::size_t position) noexcept
                : m_owner{owner}
                , m_position{position}
            {}

            [[nodiscard]]
            constexpr Enum operator*() const noexcept
            {
                return static_cast<Enum>(m_position);
            }

            constexpr const_iterator & operator++() noexcept
            {
                m_position = m_owner->next_set(m_position + 1);
                return *this;
            }

            constexpr const_iterator & operator--() noexcept
            {
                m_position = m_owner->prev_set(m_position);
                return *this;
            }

            [[nodiscard]]
            constexpr bool operator==(const_iterator const & other) const noexcept
            {
                return m_position == other.m_position;
            }
        };

        constexpr baseline_flags() noexcept = default;

        template <::std::same_as<Enum>... Values>
        constexpr baseline_flags(Values... values)
        {
            (set_bit(checked_ordinal<Enum, BitCount>(values)), ...);
        }

        [[nodiscard]]
        constexpr bool operator==(baseline_flags const & other) const noexcept
        {
            return m_words == other.m_words;
        }

        [[nodiscard]]
        constexpr bool operator[](Enum value) const
        {
            return has_bit(checked_ordinal<Enum, BitCount>(value));
        }

        [[nodiscard]]
        constexpr bool contains(Enum value) const
        {
            return has_bit(checked_ordinal<Enum, BitCount>(value));
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        constexpr bool all_of(Values... values) const
        {
            return all_of(baseline_flags{values...});
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        constexpr bool any_of(Values... values) const
        {
            return any_of(baseline_flags{values...});
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        constexpr bool none_of(Values... values) const
        {
            return none_of(baseline_flags{values...});
        }

        [[nodiscard]]
        constexpr bool all_of(baseline_flags const & other) const noexcept
        {
            for (::std::size_t index = 0; index < word_count; ++index)
                if ((m_words[index] & other.m_words[index]) != other.m_words[index])
                    return false;
            return true;
        }

        [[nodiscard]]
        constexpr bool any_of(baseline_flags const & other) const noexcept
        {
            for (::std::size_t index = 0; index < word_count; ++index)
                if ((m_words[index] & other.m_words[index]) != 0)
                    return true;
            return false;
        }

        [[nodiscard]]
        constexpr bool none_of(baseline_flags const & other) const noexcept
        {
            return !any_of(other);
        }

        [[nodiscard]]
        constexpr bool any() const noexcept
        {
            return ::std::ranges::any_of(m_words, [](Word const word) { return word != 0; });
        }

        [[nodiscard]]
        constexpr bool none() const noexcept
        {
            return !any();
        }

        [[nodiscard]]
        constexpr bool empty() const noexcept
        {
            return none();
        }

        [[nodiscard]]
        constexpr explicit operator bool() const noexcept
        {
            return any();
        }

        [[nodiscard]]
        constexpr baseline_flags operator|(baseline_flags const & other) const noexcept
        {
            baseline_flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<Word>(m_words[index] | other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr baseline_flags operator&(baseline_flags const & other) const noexcept
        {
            baseline_flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<Word>(m_words[index] & other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr baseline_flags operator^(baseline_flags const & other) const noexcept
        {
            baseline_flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<Word>(m_words[index] ^ other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr baseline_flags operator-(baseline_flags const & other) const noexcept
        {
            baseline_flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<Word>(
                    m_words[index] & static_cast<Word>(~other.m_words[index]));
            return result;
        }

        [[nodiscard]]
        constexpr baseline_flags operator|(Enum value) const
        {
            baseline_flags result = *this;
            return result |= value;
        }

        [[nodiscard]]
        constexpr baseline_flags operator&(Enum value) const
        {
            baseline_flags result = *this;
            return result &= value;
        }

        [[nodiscard]]
        constexpr baseline_flags operator^(Enum value) const
        {
            baseline_flags result = *this;
            return result ^= value;
        }

        [[nodiscard]]
        constexpr baseline_flags operator-(Enum value) const
        {
            baseline_flags result = *this;
            return result -= value;
        }

        constexpr baseline_flags & operator|=(baseline_flags const & other) noexcept
        {
            return *this = *this | other;
        }

        constexpr baseline_flags & operator&=(baseline_flags const & other) noexcept
        {
            return *this = *this & other;
        }

        constexpr baseline_flags & operator^=(baseline_flags const & other) noexcept
        {
            return *this = *this ^ other;
        }

        constexpr baseline_flags & operator-=(baseline_flags const & other) noexcept
        {
            return *this = *this - other;
        }

        constexpr baseline_flags & operator|=(Enum value)
        {
            set_bit(checked_ordinal<Enum, BitCount>(value));
            return *this;
        }

        constexpr baseline_flags & operator&=(Enum value)
        {
            auto const position = checked_ordinal<Enum, BitCount>(value);
            bool const held = has_bit(position);
            m_words = {};
            if (held)
                set_bit(position);
            return *this;
        }

        constexpr baseline_flags & operator^=(Enum value)
        {
            auto const position = checked_ordinal<Enum, BitCount>(value);
            m_words[position / word_bits] = static_cast<Word>(
                m_words[position / word_bits] ^ (Word{1} << (position % word_bits)));
            return *this;
        }

        constexpr baseline_flags & operator-=(Enum value)
        {
            auto const position = checked_ordinal<Enum, BitCount>(value);
            m_words[position / word_bits] = static_cast<Word>(
                m_words[position / word_bits] & static_cast<Word>(~(Word{1} << (position % word_bits))));
            return *this;
        }

        constexpr void clear() noexcept { m_words = {}; }

        [[nodiscard]]
        constexpr ::std::size_t size() const noexcept
        {
            return ::std::accumulate(
                m_words.begin(), m_words.end(), ::std::size_t{0}, [](::std::size_t count, Word word) {
                return count + static_cast<::std::size_t>(::std::popcount(word));
            });
        }

        [[nodiscard]]
        constexpr const_iterator begin() const noexcept
        {
            return const_iterator{this, next_set(0)};
        }

        [[nodiscard]]
        constexpr const_iterator end() const noexcept
        {
            return const_iterator{this, BitCount};
        }

        [[nodiscard]]
        constexpr ::std::size_t next_set(::std::size_t from) const noexcept
        {
            if (from >= BitCount)
                return BitCount;
            auto index = from / word_bits;
            auto const rest = static_cast<Word>(m_words[index] >> (from % word_bits));
            if (rest != 0)
                return from + static_cast<::std::size_t>(::std::countr_zero(rest));
            while (++index < word_count)
                if (m_words[index] != 0)
                    return (index * word_bits) +
                        static_cast<::std::size_t>(::std::countr_zero(m_words[index]));
            return BitCount;
        }

        [[nodiscard]]
        constexpr ::std::size_t prev_set(::std::size_t before) const noexcept
        {
            while (before > 0)
            {
                auto const position = before - 1;
                auto const index = position / word_bits;
                auto const shift = word_bits - 1 - (position % word_bits);
                auto const below = static_cast<Word>(static_cast<Word>(m_words[index] << shift) >> shift);
                if (below != 0)
                    return (index * word_bits) + word_bits - 1 -
                        static_cast<::std::size_t>(::std::countl_zero(below));
                before = index * word_bits;
            }
            return before - 1;
        }

    private:
        constexpr void set_bit(::std::size_t position) noexcept
        {
            m_words[position / word_bits] = static_cast<Word>(
                m_words[position / word_bits] | (Word{1} << (position % word_bits)));
        }

        [[nodiscard]]
        constexpr bool has_bit(::std::size_t position) const noexcept
        {
            return ((m_words[position / word_bits] >> (position % word_bits)) & 1u) != 0;
        }
    };

    template <typename Enum, ::std::size_t BitCount>
    class bitset_flags
    {
        ::std::bitset<BitCount> m_bits;

    public:
        class const_iterator
        {
            bitset_flags const * m_owner = nullptr;
            ::std::size_t m_position = 0;

        public:
            using iterator_concept = ::std::bidirectional_iterator_tag;
            using value_type = Enum;
            using difference_type = ::std::ptrdiff_t;

            const_iterator() noexcept = default;

            const_iterator(bitset_flags const * owner, ::std::size_t position) noexcept
                : m_owner{owner}
                , m_position{position}
            {}

            [[nodiscard]]
            Enum operator*() const noexcept
            {
                return static_cast<Enum>(m_position);
            }

            const_iterator & operator++() noexcept
            {
                m_position = m_owner->next_set(m_position + 1);
                return *this;
            }

            const_iterator & operator--() noexcept
            {
                m_position = m_owner->prev_set(m_position);
                return *this;
            }

            [[nodiscard]]
            bool operator==(const_iterator const & other) const noexcept
            {
                return m_position == other.m_position;
            }
        };

        bitset_flags() noexcept = default;

        template <::std::same_as<Enum>... Values>
        bitset_flags(Values... values)
        {
            (m_bits.set(checked_ordinal<Enum, BitCount>(values)), ...);
        }

        [[nodiscard]]
        bool operator==(bitset_flags const & other) const noexcept
        {
            return m_bits == other.m_bits;
        }

        [[nodiscard]]
        bool operator[](Enum value) const
        {
            return m_bits[checked_ordinal<Enum, BitCount>(value)];
        }

        [[nodiscard]]
        bool contains(Enum value) const
        {
            return m_bits[checked_ordinal<Enum, BitCount>(value)];
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        bool all_of(Values... values) const
        {
            return all_of(bitset_flags{values...});
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        bool any_of(Values... values) const
        {
            return any_of(bitset_flags{values...});
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        bool none_of(Values... values) const
        {
            return none_of(bitset_flags{values...});
        }

        [[nodiscard]]
        bool all_of(bitset_flags const & other) const noexcept
        {
            return (m_bits & other.m_bits) == other.m_bits;
        }

        [[nodiscard]]
        bool any_of(bitset_flags const & other) const noexcept
        {
            return (m_bits & other.m_bits).any();
        }

        [[nodiscard]]
        bool none_of(bitset_flags const & other) const noexcept
        {
            return !any_of(other);
        }

        [[nodiscard]]
        bool any() const noexcept
        {
            return m_bits.any();
        }

        [[nodiscard]]
        bool none() const noexcept
        {
            return m_bits.none();
        }

        [[nodiscard]]
        bool empty() const noexcept
        {
            return none();
        }

        [[nodiscard]]
        explicit operator bool() const noexcept
        {
            return any();
        }

        [[nodiscard]]
        bitset_flags operator|(bitset_flags const & other) const noexcept
        {
            bitset_flags result;
            result.m_bits = m_bits | other.m_bits;
            return result;
        }

        [[nodiscard]]
        bitset_flags operator&(bitset_flags const & other) const noexcept
        {
            bitset_flags result;
            result.m_bits = m_bits & other.m_bits;
            return result;
        }

        [[nodiscard]]
        bitset_flags operator^(bitset_flags const & other) const noexcept
        {
            bitset_flags result;
            result.m_bits = m_bits ^ other.m_bits;
            return result;
        }

        [[nodiscard]]
        bitset_flags operator-(bitset_flags const & other) const noexcept
        {
            bitset_flags result;
            result.m_bits = m_bits & ~other.m_bits;
            return result;
        }

        [[nodiscard]]
        bitset_flags operator|(Enum value) const
        {
            bitset_flags result = *this;
            return result |= value;
        }

        [[nodiscard]]
        bitset_flags operator&(Enum value) const
        {
            bitset_flags result = *this;
            return result &= value;
        }

        [[nodiscard]]
        bitset_flags operator^(Enum value) const
        {
            bitset_flags result = *this;
            return result ^= value;
        }

        [[nodiscard]]
        bitset_flags operator-(Enum value) const
        {
            bitset_flags result = *this;
            return result -= value;
        }

        bitset_flags & operator|=(bitset_flags const & other) noexcept
        {
            m_bits |= other.m_bits;
            return *this;
        }

        bitset_flags & operator&=(bitset_flags const & other) noexcept
        {
            m_bits &= other.m_bits;
            return *this;
        }

        bitset_flags & operator^=(bitset_flags const & other) noexcept
        {
            m_bits ^= other.m_bits;
            return *this;
        }

        bitset_flags & operator-=(bitset_flags const & other) noexcept
        {
            m_bits &= ~other.m_bits;
            return *this;
        }

        bitset_flags & operator|=(Enum value)
        {
            m_bits.set(checked_ordinal<Enum, BitCount>(value));
            return *this;
        }

        bitset_flags & operator&=(Enum value)
        {
            auto const position = checked_ordinal<Enum, BitCount>(value);
            bool const held = m_bits[position];
            m_bits.reset();
            if (held)
                m_bits.set(position);
            return *this;
        }

        bitset_flags & operator^=(Enum value)
        {
            m_bits.flip(checked_ordinal<Enum, BitCount>(value));
            return *this;
        }

        bitset_flags & operator-=(Enum value)
        {
            m_bits.reset(checked_ordinal<Enum, BitCount>(value));
            return *this;
        }

        void clear() noexcept { m_bits.reset(); }

        [[nodiscard]]
        ::std::size_t size() const noexcept
        {
            return m_bits.count();
        }

        [[nodiscard]]
        const_iterator begin() const noexcept
        {
            return const_iterator{this, next_set(0)};
        }

        [[nodiscard]]
        const_iterator end() const noexcept
        {
            return const_iterator{this, BitCount};
        }

        // std::bitset finds no next set bit, so the bits are tested one by one.
        [[nodiscard]]
        ::std::size_t next_set(::std::size_t from) const noexcept
        {
            while (from < BitCount && !m_bits[from])
                ++from;
            return from;
        }

        [[nodiscard]]
        ::std::size_t prev_set(::std::size_t before) const noexcept
        {
            while (before > 0 && !m_bits[before - 1])
                --before;
            return before - 1;
        }
    };
} // namespace scl::benchmarks
