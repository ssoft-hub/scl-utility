// One externally visible wrapper per member and per storage, so that -ffunction-sections puts each
// in a section of its own, and the size of a wrapper can be summed with the functions it calls.

#include "flags/flags_storage.h"

#include <scl/utility/flags.h>

#include <cstddef>
#include <cstdint>

namespace scl::benchmarks
{
    enum class bit : unsigned
    {
    };

    template <::std::size_t Width>
    using shipped = ::scl::flags<bit, Width>;

    template <::std::size_t Width>
    using bytes = word_flags<bit, Width, ::std::uint8_t>;

    template <::std::size_t Width>
    using narrow_words = word_flags<bit, Width, ::std::uint32_t>;

    template <::std::size_t Width>
    using wide_words = word_flags<bit, Width, ::std::uint64_t>;

    template <::std::size_t Width>
    using baseline = baseline_flags<bit, Width, ::scl::detail::flags_word_t<Width>>;

    template <::std::size_t Width>
    using bitsets = bitset_flags<bit, Width>;

    template <typename Set>
    unsigned sum_of(Set const & set)
    {
        unsigned sum = 0;
        for (bit const value : set)
            sum += static_cast<unsigned>(value);
        return sum;
    }

#define SCL_FLAGS_SIZE(storage, width)                                                                 \
    storage<width> construct_##storage##_##width(bit a, bit b, bit c)                                  \
    {                                                                                                  \
        return storage<width>{a, b, c};                                                                \
    }                                                                                                  \
    bool contains_##storage##_##width(storage<width> const & set, bit value)                           \
    {                                                                                                  \
        return set.contains(value);                                                                    \
    }                                                                                                  \
    bool all_of_##storage##_##width(storage<width> const & set, storage<width> const & other)          \
    {                                                                                                  \
        return set.all_of(other);                                                                      \
    }                                                                                                  \
    bool any_##storage##_##width(storage<width> const & set) { return set.any(); }                     \
    ::std::size_t size_##storage##_##width(storage<width> const & set) { return set.size(); }          \
    storage<width> union_##storage##_##width(storage<width> const & set, storage<width> const & other) \
    {                                                                                                  \
        return set | other;                                                                            \
    }                                                                                                  \
    void add_##storage##_##width(storage<width> & set, bit value) { set |= value; }                    \
    unsigned iterate_##storage##_##width(storage<width> const & set) { return sum_of(set); }

    SCL_FLAGS_SIZE(shipped, 8)
    SCL_FLAGS_SIZE(baseline, 8)
    SCL_FLAGS_SIZE(shipped, 32)
    SCL_FLAGS_SIZE(baseline, 32)
    SCL_FLAGS_SIZE(bytes, 8)
    SCL_FLAGS_SIZE(bytes, 32)
    SCL_FLAGS_SIZE(narrow_words, 8)
    SCL_FLAGS_SIZE(narrow_words, 32)
    SCL_FLAGS_SIZE(wide_words, 8)
    SCL_FLAGS_SIZE(wide_words, 32)
    SCL_FLAGS_SIZE(bitsets, 8)
    SCL_FLAGS_SIZE(bitsets, 32)
    SCL_FLAGS_SIZE(shipped, 256)
    SCL_FLAGS_SIZE(baseline, 256)
    SCL_FLAGS_SIZE(bytes, 256)
    SCL_FLAGS_SIZE(narrow_words, 256)
    SCL_FLAGS_SIZE(wide_words, 256)
    SCL_FLAGS_SIZE(bitsets, 256)
} // namespace scl::benchmarks
