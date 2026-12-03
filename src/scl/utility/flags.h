#pragma once

/**
 * @file flags.h
 * @brief The class template ::scl::flags, a set of enumeration values held as one bit per value.
 * @ingroup scl_utility_flags
 */

#include <scl/utility/concepts/type_category.h>
#include <scl/utility/preprocessor/exceptions.h>

#include <array>
#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <numeric>
#include <type_traits>
#include <utility>
#include <version>

#if SCL_HAS_EXCEPTIONS
#include <stdexcept>
#else
#include <cstdlib>
#endif

// With the MSVC library, std::popcount skips its processor check where __AVX__ is defined.
#if defined(__POPCNT__) || (defined(_MSVC_STL_VERSION) && defined(__AVX__)) || \
    defined(__clang__) || defined(__aarch64__) || defined(_M_ARM64) || defined(_M_ARM64EC)
#define SCL_DETAIL_FLAGS_STD_POPCOUNT 1
#define SCL_DETAIL_FLAGS_MSVC_POPCNT 0
#elif defined(_MSC_VER) && (defined(_M_X64) || defined(_M_IX86))
#define SCL_DETAIL_FLAGS_STD_POPCOUNT 0
#define SCL_DETAIL_FLAGS_MSVC_POPCNT 1
#else
#define SCL_DETAIL_FLAGS_STD_POPCOUNT 0
#define SCL_DETAIL_FLAGS_MSVC_POPCNT 0
#endif

#if SCL_DETAIL_FLAGS_MSVC_POPCNT
#include <scl/utility/attribute/inline.h>

#include <intrin.h>

namespace scl::detail
{
    inline bool flags_detect_popcnt() noexcept
    {
        constexpr int features_leaf = 1;
        constexpr ::std::size_t ecx = 2;
        constexpr int popcnt_bit = 23;
        ::std::array<int, 4> registers{};
        __cpuid(registers.data(), features_leaf);
        return ((registers[ecx] >> popcnt_bit) & 1) != 0;
    }

    // False before dynamic initialization, so a call made earlier counts without popcnt.
    inline bool const flags_has_popcnt = flags_detect_popcnt();
} // namespace scl::detail
#endif

#if defined(__cpp_lib_reflection) || defined(SCL_DOXYGEN)
#define SCL_HAS_FLAGS_ALL 1
#else
#define SCL_HAS_FLAGS_ALL 0
#endif

#ifdef __cpp_lib_reflection
#include <algorithm>
#include <meta>
#include <string_view>
#endif

/**
 * @defgroup scl_utility_flags ScL Flags
 * @brief A set of values of an enumeration in place of a bit mask of an integer type.
 */

namespace scl::detail
{
    template <typename Integer>
    inline constexpr bool flags_signed_v = static_cast<Integer>(-1) < Integer{0};

    // The widest set whose word count std::size_t can compute, with words of up to 64 bits.
    inline constexpr ::std::size_t flags_max_bit_count = ::std::numeric_limits<::std::size_t>::max() - 63;

    // 64-bit words pay off only where the target computes in 64 bits.
    template <::std::size_t BitCount>
    using flags_word_t = ::std::conditional_t<
        (BitCount <= 32 || ::std::numeric_limits<::std::size_t>::digits < 64), ::std::uint32_t, ::std::uint64_t>;

    // Not constexpr, so a call reaching it ends constant evaluation with an error.
    [[noreturn]]
    inline void reject_flag_ordinal()
    {
#if SCL_HAS_EXCEPTIONS
        throw ::std::out_of_range("scl::flags: enumerator value out of range");
#else
        ::std::abort();
#endif
    }

#if defined(__cpp_lib_reflection) && defined(__cpp_static_assert) && __cpp_static_assert >= 202306L
    // A width that no set can have: it exceeds flags_max_bit_count.
    inline constexpr ::std::size_t flags_no_width = ::std::numeric_limits<::std::size_t>::max();

    // An enumeration declared without its list of enumerators has none yet, so both checks pass it.
    template <typename Enum>
    consteval bool flags_enumerators_are_non_negative()
    {
        using raw_type = decltype(+::std::declval<::std::underlying_type_t<Enum>>());
        if constexpr (::scl::detail::flags_signed_v<raw_type>)
        {
            if (!::std::meta::is_enumerable_type(^^Enum))
                return true;
            return ::std::ranges::none_of(
                ::std::meta::enumerators_of(^^Enum), [](::std::meta::info const enumerator) {
                return +static_cast<::std::underlying_type_t<Enum>>(::std::meta::extract<Enum>(enumerator)) <
                    raw_type{0};
            });
        }
        else
            return true;
    }

    template <typename Enum>
    consteval ::std::size_t flags_width_of_enumerators()
    {
        if (!::std::meta::is_enumerable_type(^^Enum))
            return 0;
        ::std::size_t width = 0;
        for (::std::meta::info const enumerator : ::std::meta::enumerators_of(^^Enum))
        {
            auto const raw = +static_cast<::std::underlying_type_t<Enum>>(
                ::std::meta::extract<Enum>(enumerator));
            using raw_type = ::std::remove_const_t<decltype(raw)>;
            if constexpr (::scl::detail::flags_signed_v<raw_type>)
            {
                if (raw < raw_type{0})
                    continue;
            }
            if constexpr (sizeof(raw_type) > sizeof(::std::size_t))
            {
                if (raw >= static_cast<raw_type>(::scl::detail::flags_max_bit_count))
                    return ::scl::detail::flags_no_width;
            }
            auto const value = static_cast<::std::size_t>(raw);
            if (value >= ::scl::detail::flags_max_bit_count)
                return ::scl::detail::flags_no_width;
            if (value >= width)
                width = value + 1;
        }
        return width;
    }

    struct flags_width_message
    {
        char text[64]{};
        ::std::size_t length = 0;

        [[nodiscard]]
        constexpr char const * data() const noexcept
        {
            return text;
        }

        [[nodiscard]]
        constexpr ::std::size_t size() const noexcept
        {
            return length;
        }
    };

    consteval flags_width_message flags_width_message_for(::std::size_t width)
    {
        flags_width_message message;
        if (width == ::scl::detail::flags_no_width)
        {
            for (char const character :
                ::std::string_view{"scl::flags: an enumerator of Enum exceeds every width"})
                message.text[message.length++] = character;
            return message;
        }
        for (char const character : ::std::string_view{"scl::flags: BitCount must be at least "})
            message.text[message.length++] = character;
        char digits[24]{};
        ::std::size_t count = 0;
        do
        {
            digits[count++] = static_cast<char>('0' + width % 10);
            width /= 10;
        } while (width != 0);
        while (count != 0)
            message.text[message.length++] = digits[--count];
        return message;
    }
#endif

#ifdef __cpp_lib_reflection
    template <typename Flags, typename Enum>
    consteval Flags flags_of_every_enumerator(::std::meta::info const enumeration)
    {
        Flags result;
        if (!::std::meta::is_enumerable_type(enumeration))
            return result;
        for (::std::meta::info const enumerator : ::std::meta::enumerators_of(enumeration))
            result |= ::std::meta::extract<Enum>(enumerator); // cppcheck-suppress useStlAlgorithm
        return result;
    }
#endif
} // namespace scl::detail

namespace scl
{
    template <::scl::concepts::enum_type Enum, ::std::size_t BitCount = 32>
        requires(::std::same_as<Enum, ::std::remove_cv_t<Enum>>)
    class flags
    {
    public:
        class const_iterator;

        using enum_type = Enum;
        using value_type = Enum;
        using size_type = ::std::size_t;
        using difference_type = ::std::ptrdiff_t;
        using iterator = const_iterator;
        using reverse_iterator = ::std::reverse_iterator<const_iterator>;
        using const_reverse_iterator = ::std::reverse_iterator<const_iterator>;

    private:
        static_assert(
            BitCount <= ::scl::detail::flags_max_bit_count,
            "scl::flags: BitCount leaves no room to round up to whole words in std::size_t");

#if defined(__cpp_lib_reflection) && defined(__cpp_static_assert) && __cpp_static_assert >= 202306L
        static_assert(
            ::scl::detail::flags_enumerators_are_non_negative<Enum>(),
            "scl::flags: an enumerator of Enum has a negative value");
        static_assert(
            ::scl::detail::flags_width_of_enumerators<Enum>() <= BitCount,
            ::scl::detail::flags_width_message_for(::scl::detail::flags_width_of_enumerators<Enum>()));
#endif

        using word_type = ::scl::detail::flags_word_t<BitCount>;
        static constexpr ::std::size_t word_bits = ::std::numeric_limits<word_type>::digits;
        static constexpr ::std::size_t word_count = (BitCount + word_bits - 1) / word_bits;
        ::std::array<word_type, word_count> m_words{};

    public:
        [[nodiscard]]
        static constexpr size_type capacity() noexcept
        {
            return BitCount;
        }

#if SCL_HAS_FLAGS_ALL
        [[nodiscard]]
        static constexpr flags all() noexcept
        {
            static_assert(::std::meta::is_enumerable_type(^^Enum), "scl::flags: all() needs the enumerators of Enum");
            return ::scl::detail::flags_of_every_enumerator<flags, Enum>(^^Enum);
        }
#endif

        constexpr flags() noexcept = default;

        template <::std::same_as<Enum>... Values>
        constexpr flags(Values... values)
        {
            (set_bit(ordinal(values)), ...);
        }

        [[nodiscard]]
        constexpr bool operator==(flags const & other) const noexcept
        {
            return m_words == other.m_words;
        }

        [[nodiscard]]
        constexpr bool operator[](Enum value) const
        {
            return has_bit(ordinal(value));
        }

        [[nodiscard]]
        constexpr bool contains(Enum value) const
        {
            return has_bit(ordinal(value));
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        constexpr bool all_of(Values... values) const
        {
            if constexpr (word_count == 1)
            {
                auto const mask = static_cast<word_type>(
                    (word_type{0} | ... | (word_type{1} << ordinal(values))));
                return (m_words[0] & mask) == mask;
            }
            else
            {
                bool held = true;
                ((held = has_bit(ordinal(values)) && held), ...);
                return held;
            }
        }

        template <::std::same_as<Enum>... Values>
        [[nodiscard]]
        constexpr bool any_of(Values... values) const
        {
            if constexpr (word_count == 1)
            {
                return (m_words[0] & (word_type{0} | ... | (word_type{1} << ordinal(values)))) != 0;
            }
            else
            {
                bool held = false;
                ((held = has_bit(ordinal(values)) || held), ...);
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
        constexpr bool all_of(flags const & other) const noexcept
        {
            word_type missing = 0;
            for (::std::size_t index = 0; index < word_count; ++index)
                missing = static_cast<word_type>(
                    missing | (other.m_words[index] & static_cast<word_type>(~m_words[index])));
            return missing == 0;
        }

        [[nodiscard]]
        constexpr bool any_of(flags const & other) const noexcept
        {
            word_type common = 0;
            for (::std::size_t index = 0; index < word_count; ++index)
                common = static_cast<word_type>(common | (m_words[index] & other.m_words[index]));
            return common != 0;
        }

        [[nodiscard]]
        constexpr bool none_of(flags const & other) const noexcept
        {
            return !any_of(other);
        }

        [[nodiscard]]
        constexpr bool any() const noexcept
        {
#ifdef __clang__
            // Clang turns this loop, and not a reduction or std::any_of, into a chain of or.
            // cppcheck-suppress useStlAlgorithm
            for (word_type const word : m_words)
                if (word != 0)
                    return true;
            return false;
#else
            if constexpr (word_count <= 8)
                return [this]<::std::size_t... Index>(::std::index_sequence<Index...>) {
                    return (word_type{0} | ... | m_words[Index]) != 0;
                }(::std::make_index_sequence<word_count>{});
            else
                return ::std::accumulate(
                           m_words.begin(), m_words.end(), word_type{0},
                           [](word_type const held, word_type const word) noexcept {
                    return static_cast<word_type>(held | word);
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
        constexpr flags operator|(flags const & other) const noexcept
        {
            flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<word_type>(m_words[index] | other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr flags operator&(flags const & other) const noexcept
        {
            flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<word_type>(m_words[index] & other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr flags operator^(flags const & other) const noexcept
        {
            flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<word_type>(m_words[index] ^ other.m_words[index]);
            return result;
        }

        [[nodiscard]]
        constexpr flags operator-(flags const & other) const noexcept
        {
            flags result = *this;
            return result -= other;
        }

        [[nodiscard]]
        constexpr flags operator|(Enum value) const
        {
            if constexpr (word_count == 1)
            {
                flags result = *this;
                return result |= value;
            }
            else
            {
                return with_mask(value, [](word_type const word, word_type const mask) noexcept {
                    return static_cast<word_type>(word | mask);
                });
            }
        }

        [[nodiscard]]
        constexpr flags operator&(Enum value) const
        {
            if constexpr (word_count == 1)
            {
                flags result = *this;
                return result &= value;
            }
            else
            {
                return with_mask(value, [](word_type const word, word_type const mask) noexcept {
                    return static_cast<word_type>(word & mask);
                });
            }
        }

        [[nodiscard]]
        constexpr flags operator^(Enum value) const
        {
            if constexpr (word_count == 1)
            {
                flags result = *this;
                return result ^= value;
            }
            else
            {
                return with_mask(value, [](word_type const word, word_type const mask) noexcept {
                    return static_cast<word_type>(word ^ mask);
                });
            }
        }

        [[nodiscard]]
        constexpr flags operator-(Enum value) const
        {
            flags result = *this;
            return result -= value;
        }

#if SCL_HAS_FLAGS_ALL
        [[nodiscard]]
        constexpr flags operator~() const noexcept
        {
            return all() - *this;
        }
#endif

        constexpr flags & operator|=(flags const & other) noexcept
        {
            for (::std::size_t index = 0; index < word_count; ++index)
                m_words[index] = static_cast<word_type>(m_words[index] | other.m_words[index]);
            return *this;
        }

        constexpr flags & operator&=(flags const & other) noexcept
        {
            for (::std::size_t index = 0; index < word_count; ++index)
                m_words[index] = static_cast<word_type>(m_words[index] & other.m_words[index]);
            return *this;
        }

        constexpr flags & operator^=(flags const & other) noexcept
        {
            for (::std::size_t index = 0; index < word_count; ++index)
                m_words[index] = static_cast<word_type>(m_words[index] ^ other.m_words[index]);
            return *this;
        }

        constexpr flags & operator|=(Enum value)
        {
            set_bit(ordinal(value));
            return *this;
        }

        constexpr flags & operator&=(Enum value)
        {
            auto const position = ordinal(value);
            auto const target = position / word_bits;
            auto const kept = static_cast<word_type>(
                m_words[target] & (word_type{1} << (position % word_bits)));
            clear();
            m_words[target] = kept;
            return *this;
        }

        constexpr flags & operator^=(Enum value)
        {
            auto const position = ordinal(value);
            m_words[position / word_bits] = static_cast<word_type>(
                m_words[position / word_bits] ^ (word_type{1} << (position % word_bits)));
            return *this;
        }

        constexpr flags & operator-=(flags const & other) noexcept
        {
            // The complement of the whole set first: the form MSVC turns into vector instructions.
            flags inverted = other;
            for (::std::size_t index = 0; index < word_count; ++index)
                inverted.m_words[index] = static_cast<word_type>(~inverted.m_words[index]);
            for (::std::size_t index = 0; index < word_count; ++index)
                m_words[index] = static_cast<word_type>(m_words[index] & inverted.m_words[index]);
            return *this;
        }

        constexpr flags & operator-=(Enum value)
        {
            auto const position = ordinal(value);
            m_words[position / word_bits] = static_cast<word_type>(
                m_words[position / word_bits] &
                static_cast<word_type>(~(word_type{1} << (position % word_bits))));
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
        constexpr size_type size() const noexcept
        {
#if SCL_DETAIL_FLAGS_STD_POPCOUNT
            return ::std::accumulate(
                m_words.begin(), m_words.end(), size_type{0},
                [](size_type const count, word_type const word) noexcept {
                return count + static_cast<size_type>(::std::popcount(word));
            });
#elif SCL_DETAIL_FLAGS_MSVC_POPCNT
            // MSVC's std::popcount checks the processor for each word.
            if (::std::is_constant_evaluated() || !::scl::detail::flags_has_popcnt)
                return count_by_bytes_apart();
            auto const bits = [](word_type const word) noexcept {
#if defined(_M_X64)
                if constexpr (sizeof(word_type) == sizeof(unsigned __int64))
                    return static_cast<size_type>(__popcnt64(word));
                else
#endif
                {
                    static_assert(sizeof(word_type) == sizeof(unsigned int));
                    return static_cast<size_type>(__popcnt(static_cast<unsigned int>(word)));
                }
            };
            if constexpr (word_count <= 8)
            {
                return [this, bits]<::std::size_t... Index>(::std::index_sequence<Index...>) {
                    return (size_type{0} + ... + bits(m_words[Index]));
                }(::std::make_index_sequence<word_count>{});
            }
            else
            {
                size_type count = 0;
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
            return {this, next_set(0)};
        }

        [[nodiscard]]
        constexpr const_iterator end() const noexcept
        {
            return {this, BitCount};
        }

        [[nodiscard]]
        constexpr const_iterator cbegin() const noexcept
        {
            return begin();
        }

        [[nodiscard]]
        constexpr const_iterator cend() const noexcept
        {
            return end();
        }

        [[nodiscard]]
        constexpr reverse_iterator rbegin() const noexcept
        {
            return reverse_iterator{end()};
        }

        [[nodiscard]]
        constexpr reverse_iterator rend() const noexcept
        {
            return reverse_iterator{begin()};
        }

        [[nodiscard]]
        constexpr const_reverse_iterator crbegin() const noexcept
        {
            return rbegin();
        }

        [[nodiscard]]
        constexpr const_reverse_iterator crend() const noexcept
        {
            return rend();
        }

    private:
        [[nodiscard]]
        static constexpr size_type ordinal(Enum value)
        {
            auto const raw = +static_cast<::std::underlying_type_t<Enum>>(value);
            using raw_type = ::std::remove_const_t<decltype(raw)>;
            if constexpr (::scl::detail::flags_signed_v<raw_type>)
            {
                if (raw < raw_type{0})
                    ::scl::detail::reject_flag_ordinal();
            }
            if constexpr (sizeof(raw_type) > sizeof(size_type))
            {
                if (raw > static_cast<raw_type>(::std::numeric_limits<size_type>::max()))
                    ::scl::detail::reject_flag_ordinal();
            }
            auto const position = static_cast<size_type>(raw);
            if (position >= BitCount)
                ::scl::detail::reject_flag_ordinal();
            return position;
        }

        constexpr void set_bit(::std::size_t position) noexcept
        {
            m_words[position / word_bits] = static_cast<word_type>(
                m_words[position / word_bits] | (word_type{1} << (position % word_bits)));
        }

        [[nodiscard]]
        constexpr size_type count_by_bytes() const noexcept
        {
            constexpr ::std::size_t words_per_sum = ::std::numeric_limits<::std::uint8_t>::max() /
                ::std::numeric_limits<::std::uint8_t>::digits;
            constexpr auto ones = static_cast<word_type>(~word_type{0});
            constexpr auto pairs = static_cast<word_type>(ones / 3);
            constexpr auto nibbles = static_cast<word_type>(ones / 15 * 3);
            constexpr auto bytes = static_cast<word_type>(ones / 255 * 15);
            constexpr auto halves = static_cast<word_type>(ones / 65535 * 255);
            constexpr auto lanes = static_cast<word_type>(ones / 65535);
            size_type count = 0;
            for (::std::size_t first = 0; first < word_count; first += words_per_sum)
            {
                word_type sum = 0;
                for (::std::size_t index = first; index < word_count && index < first + words_per_sum; ++index)
                {
                    auto word = m_words[index];
                    word = static_cast<word_type>(word - ((word >> 1) & pairs));
                    word = static_cast<word_type>((word & nibbles) + ((word >> 2) & nibbles));
                    sum = static_cast<word_type>(sum + ((word + (word >> 4)) & bytes));
                }
                sum = static_cast<word_type>((sum & halves) + ((sum >> 8) & halves));
                count += static_cast<size_type>(static_cast<word_type>(sum * lanes) >> (word_bits - 16));
            }
            return count;
        }

#if SCL_DETAIL_FLAGS_MSVC_POPCNT
        // Not inlined, so a loop calling size() does not carry the software count in its body.
        [[nodiscard]]
        SCL_NOINLINE
        constexpr size_type count_by_bytes_apart() const noexcept
        {
            return count_by_bytes();
        }
#endif

        template <typename Combine>
        [[nodiscard]]
        constexpr flags with_mask(Enum value, Combine combine) const
        {
            auto const position = ordinal(value);
            auto const target = position / word_bits;
            auto const bit = static_cast<word_type>(word_type{1} << (position % word_bits));
            flags result;
            for (::std::size_t index = 0; index < word_count; ++index)
                result.m_words[index] = static_cast<word_type>(
                    combine(m_words[index], index == target ? bit : word_type{0}));
            return result;
        }

        [[nodiscard]]
        constexpr bool has_bit(::std::size_t position) const noexcept
        {
            return (m_words[position / word_bits] & (word_type{1} << (position % word_bits))) != 0;
        }

        // No bit at BitCount or above is ever set, so a scan over whole words reports no position
        // outside the set.
        [[nodiscard]]
        constexpr ::std::size_t next_set(::std::size_t from) const noexcept
        {
            if (from >= BitCount)
                return BitCount;
            auto index = from / word_bits;
            auto const rest = static_cast<word_type>(m_words[index] >> (from % word_bits));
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
                auto const below = static_cast<word_type>(
                    m_words[index] & static_cast<word_type>((word_type{2} << (position % word_bits)) - 1u));
                if (below != 0)
                    return (index * word_bits) + word_bits - 1 -
                        static_cast<::std::size_t>(::std::countl_zero(below));
                before = index * word_bits;
            }
            return before - 1;
        }
    };

    template <::scl::concepts::enum_type Enum, ::std::size_t BitCount>
        requires(::std::same_as<Enum, ::std::remove_cv_t<Enum>>)
    class flags<Enum, BitCount>::const_iterator
    {
    public:
        using iterator_concept = ::std::bidirectional_iterator_tag;
        using iterator_category = ::std::bidirectional_iterator_tag;
        using value_type = Enum;
        using reference = Enum;
        using pointer = void;
        using difference_type = ::std::ptrdiff_t;

    private:
        flags const * m_owner = nullptr;
        ::std::size_t m_position = 0;

    public:
        constexpr const_iterator() noexcept = default;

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

        constexpr const_iterator operator++(int) noexcept
        {
            auto copy = *this;
            ++*this;
            return copy;
        }

        constexpr const_iterator & operator--() noexcept
        {
            m_position = m_owner->prev_set(m_position);
            return *this;
        }

        constexpr const_iterator operator--(int) noexcept
        {
            auto copy = *this;
            --*this;
            return copy;
        }

        [[nodiscard]]
        constexpr bool operator==(const_iterator const & other) const noexcept
        {
            return m_position == other.m_position;
        }

    private:
        constexpr const_iterator(flags const * owner, ::std::size_t position) noexcept
            : m_owner{owner}
            , m_position{position}
        {}

        friend class flags;
    };
} // namespace scl

// =============================================================================
// Documentation
// =============================================================================

/**
 * @class scl::flags
 * @ingroup scl_utility_flags
 * @brief Set of values of an enumeration, held as one bit per value.
 *
 * A set holds the values of the enumeration `Enum` put into it. The underlying value of
 * an enumerator numbers its bit: the enumerator of value `0` takes the first bit, the enumerator of
 * value `1` takes the second, and so on, so the enumerators need no values written as powers of
 * two. The set can hold `BitCount` values, and every member is `constexpr`, so a set is built,
 * combined and iterated both at run time and in constant evaluation.
 *
 * The value of an enumerator is in range when it is not negative and is less than `BitCount`,
 * and the contract requires every enumerator of `Enum` to have a value in range. Where the compiler
 * and the standard library support the static reflection of C++26 and the compiler supports
 * the message of `static_assert` computed in constant evaluation, the requirement is checked where
 * the class template is first instantiated with that enumeration and that width, and the message
 * of the error gives the cause: a negative value, the width the enumerators need, or a value that
 * no set can be wide enough to hold. Only the enumerators declared before that point are checked,
 * so the enumerators of an enumeration declared there as `enum class E : int;` and defined later
 * are not checked. Unless both features are supported, the requirement is not checked.
 * The check adds no data member and no step at run time, so the layout of the set is the same with
 * and without it. A value without an enumerator, such as the result of a cast, is accepted when it
 * is in range.
 *
 * Every member function and every operator that receives a value out of range rejects it instead of
 * answering as if the set did not hold it, and the member functions `all_of`, `any_of` and
 * `none_of` check every given value, even where an earlier value already decides the answer. In
 * constant evaluation, a call that receives a value out of range is not a constant expression, so
 * a program that makes such a call where a constant expression is required, for example in the
 * initializer of a `constexpr` variable, does not compile.
 * At run time the call throws `std::out_of_range`, and it ends the program through `std::abort()`
 * where @ref SCL_HAS_EXCEPTIONS is `0`. The exceptions the members below list describe the build
 * with exceptions. A `constexpr` set of all the values, such as the one the example below declares,
 * makes the build fail as soon as an enumerator beyond the width is added to it, even where
 * the requirement is not checked.
 *
 * A set is written `scl::flags<Enum>{A, B}` for a scoped and for an unscoped enumeration alike.
 * `Enum` cannot be deduced from the arguments, so the type has to be spelled out. The expression
 * `A | B` builds no set, since it yields an integer over an unscoped enumeration, and no
 * constructor takes an integer, while over a scoped enumeration the expression does not compile.
 * `A | B` yields one value of the enumeration where the program declares an operator `|` that
 * returns the enumeration, and the set then holds that one value rather than `A` and `B`. A single
 * value converts to a set implicitly, so a function that takes a set accepts one value as well.
 *
 * Union, intersection, symmetric difference and difference yield only values that one of their
 * operands holds. The static member function `all()` returns the set of the values of every
 * enumerator of `Enum`, and the operator `~` returns the complement of a set within it. Both are
 * declared only if the macro ::SCL_HAS_FLAGS_ALL expands to `1`, since the enumerators cannot be
 * listed without static reflection. Without them, the difference of a set of all the values
 * the caller names and the set at hand gives the complement. A complement over the width would
 * yield values without enumerators where an enumeration declares fewer enumerators than `BitCount`
 * or leaves gaps between their values, so the set has no such complement.
 *
 * A set is a bidirectional range of the values it holds, and iteration yields them as `Enum` in
 * ascending order of their values, so the set works with the views and the algorithms of
 * `<ranges>`.
 *
 * @snippet flags/common/flags_common_example.cpp declare
 * @snippet flags/common/flags_common_example.cpp universe
 * @snippet flags/common/flags_common_example.cpp membership
 * @snippet flags/common/flags_common_example.cpp algebra
 *
 * @tparam Enum     Enumeration without the qualifiers `const` and `volatile` whose values the set
 *                  holds; every enumerator must have a value from `0` to `BitCount - 1`.
 * @tparam BitCount Width of the set, the number of values it can hold, 32 by default; a set whose
 *                  width is within 62 of the greatest value of `std::size_t` does not compile.
 */

/**
 * @typedef scl::flags::enum_type
 * @brief The enumeration whose values the set holds, `Enum`.
 */

/**
 * @typedef scl::flags::value_type
 * @brief The type iteration yields, `Enum`.
 */

/**
 * @typedef scl::flags::size_type
 * @brief The unsigned integer type of a count of values and of the width, `std::size_t`.
 */

/**
 * @typedef scl::flags::difference_type
 * @brief The signed integer type of a distance between two iterators, `std::ptrdiff_t`.
 */

/**
 * @typedef scl::flags::iterator
 * @brief The iterator over the values the set holds, the same type as `const_iterator`.
 *
 * Dereferencing an iterator returns a value rather than a reference into the set, so no iterator
 * writes into a set.
 */

/**
 * @typedef scl::flags::reverse_iterator
 * @brief The iterator over the values the set holds in descending order of their values.
 */

/**
 * @typedef scl::flags::const_reverse_iterator
 * @brief The same type as `reverse_iterator`.
 */

/**
 * @fn scl::flags::capacity()
 * @brief Returns the width of the set, `BitCount`.
 *
 * The width bounds the values a set can hold. It differs from `size()`, which counts the values
 * the set holds, and from the number of enumerators the enumeration declares.
 *
 * @return `BitCount`.
 */

/**
 * @fn scl::flags::all()
 * @brief Returns the set of the values of every enumerator of `Enum`.
 *
 * The function is declared only if the macro ::SCL_HAS_FLAGS_ALL expands to `1`. Enumerators of
 * equal value share one bit, and a value without an enumerator is not in the result. A program
 * should define `Enum` with its list of enumerators before the first call. When the translation
 * unit holds only a declaration of `Enum` without that list, the call does not compile.
 *
 * @return The set of the values of every enumerator of `Enum`.
 */

/**
 * @fn scl::flags::flags()
 * @brief Constructs an empty set.
 *
 * An empty braced list, `scl::flags<Enum>{}`, invokes this constructor as well.
 */

/**
 * @fn scl::flags::flags(Values... values)
 * @brief Constructs a set that holds the given values.
 *
 * Each argument has the type `Enum` exactly, so an integer or a value of another enumeration does
 * not compile. The constructor is not `explicit`, so a single value converts to a set implicitly.
 *
 * @tparam Values Types of the values, each of them `Enum`.
 * @param  values Values the set holds.
 * @throws std::out_of_range If a value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::operator==(flags const & other) const
 * @brief Tells whether two sets hold the same values.
 *
 * The operator `!=` is its negation. A value on either side converts to a set that holds only
 * that value, so `set == value` is true when the set holds that value and no other.
 *
 * @param other Set to compare with.
 * @return `true` if both sets hold the same values.
 */

/**
 * @fn scl::flags::operator[](Enum value) const
 * @brief Tells whether the set holds a value.
 * @param value Value to look for.
 * @return `true` if the set holds @p value.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::contains(Enum value) const
 * @brief Tells whether the set holds a value, as `operator[]` does.
 * @param value Value to look for.
 * @return `true` if the set holds @p value.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::all_of(Values... values) const
 * @brief Tells whether the set holds every given value.
 * @tparam Values Types of the values, each of them `Enum`.
 * @param  values Values to look for.
 * @return `true` if the set holds each of @p values; `true` for no values.
 * @throws std::out_of_range If a value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::any_of(Values... values) const
 * @brief Tells whether the set holds at least one given value.
 * @tparam Values Types of the values, each of them `Enum`.
 * @param  values Values to look for.
 * @return `true` if the set holds one of @p values or more; `false` for no values.
 * @throws std::out_of_range If a value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::none_of(Values... values) const
 * @brief Tells whether the set holds none of the given values.
 * @tparam Values Types of the values, each of them `Enum`.
 * @param  values Values to look for.
 * @return `true` if the set holds no value of @p values; `true` for no values.
 * @throws std::out_of_range If a value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::all_of(flags const & other) const
 * @brief Tells whether the set holds every value of another set.
 * @param other Set whose values to look for.
 * @return `true` if @p other is a subset of this set.
 */

/**
 * @fn scl::flags::any_of(flags const & other) const
 * @brief Tells whether the set and another set hold a common value.
 * @param other Set whose values to look for.
 * @return `true` if the intersection of the two sets is not empty.
 */

/**
 * @fn scl::flags::none_of(flags const & other) const
 * @brief Tells whether the set and another set hold no common value.
 * @param other Set whose values to look for.
 * @return `true` if the intersection of the two sets is empty.
 */

/**
 * @fn scl::flags::any() const
 * @brief Tells whether the set holds a value.
 * @return `true` if the set is not empty.
 */

/**
 * @fn scl::flags::none() const
 * @brief Tells whether the set holds no value.
 * @return `true` if the set is empty.
 */

/**
 * @fn scl::flags::empty() const
 * @brief Tells whether the set holds no value, as `none()` does.
 * @return `true` if the set is empty.
 */

/**
 * @fn scl::flags::operator bool() const
 * @brief Converts the set to `true` if it holds a value.
 *
 * The conversion is `explicit`, so a set converts to `bool` in a condition, as in `if (set)`, and
 * through `static_cast<bool>(set)`, but not implicitly, as in `bool held = set;`.
 *
 * @return The result of `any()`.
 */

/**
 * @fn scl::flags::operator|(flags const & other) const
 * @brief Returns the union of the two sets.
 * @param other Second operand.
 * @return A set that holds each value either set holds.
 */

/**
 * @fn scl::flags::operator&(flags const & other) const
 * @brief Returns the intersection of the two sets.
 * @param other Second operand.
 * @return A set that holds each value both sets hold.
 */

/**
 * @fn scl::flags::operator^(flags const & other) const
 * @brief Returns the symmetric difference of the two sets.
 * @param other Second operand.
 * @return A set that holds each value exactly one of the sets holds.
 */

/**
 * @fn scl::flags::operator-(flags const & other) const
 * @brief Returns the difference of the two sets.
 * @param other Set whose values to remove.
 * @return A set that holds each value this set holds and @p other does not.
 */

/**
 * @fn scl::flags::operator|(Enum value) const
 * @brief Returns the union of the set and a set of one value.
 * @param value Value to add.
 * @return A copy of the set that holds @p value as well.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::operator&(Enum value) const
 * @brief Returns the intersection of the set and a set of one value.
 * @param value Value to keep.
 * @return A set that holds @p value if this set holds it, and an empty set otherwise.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::operator^(Enum value) const
 * @brief Returns the symmetric difference of the set and a set of one value.
 * @param value Value to add if the set does not hold it, and to remove if it does.
 * @return A copy of the set with @p value toggled.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::operator-(Enum value) const
 * @brief Returns the difference of the set and a set of one value.
 * @param value Value to remove.
 * @return A copy of the set without @p value.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::operator~() const
 * @brief Returns the complement of the set within the values of the enumerators of `Enum`.
 *
 * The operator is declared only if the macro ::SCL_HAS_FLAGS_ALL expands to `1`. The result is
 * `all() - *this`, so it holds no value without an enumerator.
 *
 * @return The values of the enumerators of `Enum` that the set does not hold.
 */

/**
 * @fn scl::flags::operator|=(flags const & other)
 * @brief Adds the values of another set to this one.
 * @param other Set whose values to add.
 * @return This set.
 */

/**
 * @fn scl::flags::operator&=(flags const & other)
 * @brief Keeps in this set only the values another set holds as well.
 * @param other Set whose values to keep.
 * @return This set.
 */

/**
 * @fn scl::flags::operator^=(flags const & other)
 * @brief Toggles in this set each value another set holds.
 * @param other Set whose values to toggle.
 * @return This set.
 */

/**
 * @fn scl::flags::operator-=(flags const & other)
 * @brief Removes from this set the values another set holds.
 * @param other Set whose values to remove.
 * @return This set.
 */

/**
 * @fn scl::flags::operator|=(Enum value)
 * @brief Adds a value to the set.
 * @param value Value to add.
 * @return This set.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::operator&=(Enum value)
 * @brief Keeps only @p value in the set, or empties the set if it does not hold @p value.
 * @param value Value to keep.
 * @return This set.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::operator^=(Enum value)
 * @brief Adds a value the set does not hold, or removes one it holds.
 * @param value Value to toggle.
 * @return This set.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::operator-=(Enum value)
 * @brief Removes a value from the set.
 * @param value Value to remove.
 * @return This set.
 * @throws std::out_of_range If @p value is out of range; in constant evaluation the call is not
 *                           a constant expression.
 */

/**
 * @fn scl::flags::clear()
 * @brief Removes every value from the set.
 */

/**
 * @fn scl::flags::size() const
 * @brief Returns the number of values the set holds.
 *
 * The number differs from `capacity()`, which is the width of the set.
 *
 * @return The number of values the set holds.
 */

/**
 * @fn scl::flags::begin() const
 * @brief Returns an iterator to the least value the set holds.
 * @return An iterator to the first value, or `end()` for an empty set.
 */

/**
 * @fn scl::flags::end() const
 * @brief Returns the iterator past the greatest value the set holds.
 * @return An iterator past the last value.
 */

/**
 * @fn scl::flags::cbegin() const
 * @brief Returns an iterator to the least value the set holds, as `begin()` does.
 * @return The result of `begin()`.
 */

/**
 * @fn scl::flags::cend() const
 * @brief Returns the iterator past the greatest value the set holds, as `end()` does.
 * @return The result of `end()`.
 */

/**
 * @fn scl::flags::rbegin() const
 * @brief Returns a reverse iterator to the greatest value the set holds.
 * @return A reverse iterator to the last value, or `rend()` for an empty set.
 */

/**
 * @fn scl::flags::rend() const
 * @brief Returns the reverse iterator past the least value the set holds.
 * @return A reverse iterator past the first value.
 */

/**
 * @fn scl::flags::crbegin() const
 * @brief Returns a reverse iterator to the greatest value the set holds, as `rbegin()` does.
 * @return The result of `rbegin()`.
 */

/**
 * @fn scl::flags::crend() const
 * @brief Returns the reverse iterator past the least value the set holds, as `rend()` does.
 * @return The result of `rend()`.
 */

/**
 * @class scl::flags::const_iterator
 * @brief Bidirectional iterator over the values a set holds, in ascending order of the values.
 *
 * The iterator keeps a pointer to the set and the value at which it stands, and dereferencing it
 * returns that value as `Enum`. Moving it forward or back searches the set for the next or
 * the previous value the set holds. A change of the set invalidates every iterator into it, since
 * an iterator may then stand at a value the set no longer holds; the end of the lifetime of the set
 * does as well, since the iterator keeps a pointer to the set.
 *
 * Dereferencing returns a value, not a reference. The iterator satisfies the concept
 * `std::bidirectional_iterator`, and its member `iterator_category` names the bidirectional
 * category as well, so a function that reads the category, such as `std::prev`, steps
 * the iterator back correctly. The member `iterator_category` refers to the requirements
 * the standard sets on a bidirectional iterator apart from the concepts, and those requirements
 * ask dereferencing to return a reference, so an algorithm that keeps a reference or a pointer to
 * `*it` should not be given this iterator.
 *
 * @snippet flags/common/flags_common_example.cpp iteration
 */

/**
 * @typedef scl::flags::const_iterator::iterator_concept
 * @brief The tag of the concept the iterator satisfies, `std::bidirectional_iterator_tag`.
 */

/**
 * @typedef scl::flags::const_iterator::iterator_category
 * @brief The tag of the category the algorithms read, `std::bidirectional_iterator_tag`.
 */

/**
 * @typedef scl::flags::const_iterator::value_type
 * @brief The type of a value the iterator yields, `Enum`.
 */

/**
 * @typedef scl::flags::const_iterator::reference
 * @brief The type dereferencing returns, `Enum` by value.
 */

/**
 * @typedef scl::flags::const_iterator::pointer
 * @brief No pointer type, `void`, since dereferencing returns a value.
 */

/**
 * @typedef scl::flags::const_iterator::difference_type
 * @brief The signed integer type of a distance between two iterators, `std::ptrdiff_t`.
 */

/**
 * @fn scl::flags::const_iterator::const_iterator()
 * @brief Constructs an iterator that belongs to no set.
 *
 * Such an iterator may only be compared with another default-constructed iterator, copied,
 * assigned and destroyed.
 */

/**
 * @fn scl::flags::const_iterator::operator*() const
 * @brief Returns the value at which the iterator stands.
 * @return The value, of the type `Enum`.
 */

/**
 * @fn scl::flags::const_iterator::operator++()
 * @brief Moves the iterator to the next value the set holds.
 * @return This iterator.
 */

/**
 * @fn scl::flags::const_iterator::operator++(int)
 * @brief Moves the iterator to the next value the set holds, and returns its old position.
 * @return The iterator as it stood before the move.
 */

/**
 * @fn scl::flags::const_iterator::operator--()
 * @brief Moves the iterator to the previous value the set holds.
 * @return This iterator.
 */

/**
 * @fn scl::flags::const_iterator::operator--(int)
 * @brief Moves the iterator to the previous value the set holds, and returns its old position.
 * @return The iterator as it stood before the move.
 */

/**
 * @fn scl::flags::const_iterator::operator==(const_iterator const & other) const
 * @brief Tells whether two iterators stand at the same value.
 *
 * The operator `!=` is its negation.
 *
 * @param other Iterator to compare with.
 * @return `true` if both iterators stand at the same value.
 */

/**
 * @def SCL_HAS_FLAGS_ALL
 * @brief Whether ::scl::flags declares the static member function `all()` and the operator `~`.
 * @ingroup scl_utility_flags
 *
 * The macro expands to `1` if the compiler and the standard library support the static reflection
 * of C++26 (the macro `__cpp_lib_reflection` is defined), since only reflection lists
 * the enumerators of an enumeration. Otherwise the macro expands to `0`, and neither
 * ::scl::flags::all() nor ::scl::flags::operator~() is declared. The macro is always defined, so
 * a program tests it with `#if`.
 */

/**
 * @internal
 * @def SCL_DETAIL_FLAGS_STD_POPCOUNT
 * @ingroup scl_utility_flags
 * @brief Whether the member function size() counts the bits of each word by std::popcount.
 */

/**
 * @internal
 * @def SCL_DETAIL_FLAGS_MSVC_POPCNT
 * @ingroup scl_utility_flags
 * @brief Whether, with MSVC, size() counts the bits of words by popcnt after a processor check.
 */
