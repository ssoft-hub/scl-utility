// One externally visible wrapper per function and per variant, so that -ffunction-sections puts
// each in a section of its own, and the size of a wrapper can be summed with the functions it
// calls.

#include "hash/hash_size.h"
#include "hash/hash_variants.h"

#include <scl/utility/hash/byte_view.h>
#include <scl/utility/hash/djb2.h>
#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>
#include <scl/utility/hash/siphash.h>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace scl::benchmarks
{
    ::std::uint64_t fnv1a_shipped(text const s) { return ::scl::hash::fnv1a(s); }
    ::std::uint64_t fnv1a_pointer(text const s)
    {
        return pointer_loop<fnv1a_step>(s.data(), s.size());
    }
    ::std::uint64_t fnv1a_unrolled(text const s)
    {
        return unrolled_loop<fnv1a_step>(s.data(), s.size());
    }
    ::std::uint64_t fnv1a_range(text const s) { return range_loop<fnv1a_step>(s.data(), s.size()); }
    ::std::uint64_t fnv1a_head(text const s) { return head_loop<fnv1a_step>(s.data(), s.size()); }
    ::std::uint64_t fnv1a_head_le(text const s)
    {
        return head_le_loop<fnv1a_step>(s.data(), s.size());
    }
    ::std::uint64_t fnv1a_byte_view_shipped(wide_text const s)
    {
        return ::scl::hash::fnv1a(::scl::hash::byte_view(s));
    }

    ::std::uint64_t djb2_shipped(text const s) { return ::scl::hash::djb2(s); }
    ::std::uint64_t djb2_pointer(text const s)
    {
        return pointer_loop<djb2_step>(s.data(), s.size());
    }
    ::std::uint64_t djb2_unrolled(text const s)
    {
        return unrolled_loop<djb2_step>(s.data(), s.size());
    }
    ::std::uint64_t djb2_range(text const s) { return range_loop<djb2_step>(s.data(), s.size()); }
    ::std::uint64_t djb2_head(text const s) { return head_loop<djb2_step>(s.data(), s.size()); }
    ::std::uint64_t djb2_head_le(text const s)
    {
        return head_le_loop<djb2_step>(s.data(), s.size());
    }

    ::std::uint32_t jenkins_shipped(text const s) { return ::scl::hash::jenkins_one_at_a_time(s); }
    ::std::uint32_t jenkins_pointer(text const s)
    {
        return pointer_loop<jenkins_step>(s.data(), s.size());
    }
    ::std::uint32_t jenkins_unrolled(text const s)
    {
        return unrolled_loop<jenkins_step>(s.data(), s.size());
    }
    ::std::uint32_t jenkins_range(text const s)
    {
        return range_loop<jenkins_step>(s.data(), s.size());
    }
    ::std::uint32_t jenkins_head(text const s)
    {
        return head_loop<jenkins_step>(s.data(), s.size());
    }
    ::std::uint32_t jenkins_head_le(text const s)
    {
        return head_le_loop<jenkins_step>(s.data(), s.size());
    }

    ::std::uint64_t sdbm_shipped(text const s) { return ::scl::hash::sdbm(s); }
    ::std::uint64_t sdbm_released(text const s) { return released_sdbm(s); }
    ::std::uint64_t sdbm_pointer(text const s)
    {
        return pointer_loop<sdbm_step>(s.data(), s.size());
    }
    ::std::uint64_t sdbm_unrolled(text const s)
    {
        return unrolled_loop<sdbm_step>(s.data(), s.size());
    }
    ::std::uint64_t sdbm_powers4(text const s) { return sdbm_powers<4>(s.data(), s.size()); }
    ::std::uint64_t sdbm_powers8(text const s) { return sdbm_powers<8>(s.data(), s.size()); }
    ::std::uint64_t sdbm_blocks4_text(text const s) { return sdbm_blocks<4>(s.data(), s.size()); }
    ::std::uint64_t sdbm_blocks8_text(text const s) { return sdbm_blocks<8>(s.data(), s.size()); }
    ::std::uint64_t sdbm_blocks16_text(text const s) { return sdbm_blocks<16>(s.data(), s.size()); }
    ::std::uint64_t sdbm_blocks32_text(text const s) { return sdbm_blocks<32>(s.data(), s.size()); }
    ::std::uint64_t sdbm_split8_text(text const s) { return sdbm_split<8>(s.data(), s.size()); }
    ::std::uint64_t sdbm_split16_text(text const s) { return sdbm_split<16>(s.data(), s.size()); }
    ::std::uint64_t sdbm_split32_text(text const s) { return sdbm_split<32>(s.data(), s.size()); }
    ::std::uint64_t sdbm_tail_switch_text(text const s)
    {
        return sdbm_tail_switch(s.data(), s.size());
    }
    ::std::uint64_t sdbm_head_text(text const s) { return sdbm_head(s.data(), s.size()); }
    ::std::uint64_t sdbm_short_text(text const s) { return sdbm_short(s.data(), s.size()); }
    ::std::uint64_t sdbm_gathered_text(text const s) { return sdbm_gathered(s); }
    ::std::uint64_t sdbm_byte_view_shipped(wide_text const s)
    {
        return ::scl::hash::sdbm(::scl::hash::byte_view(s));
    }
    ::std::uint64_t sdbm_byte_view_gathered(wide_text const s)
    {
        return sdbm_gathered(::scl::hash::byte_view(s));
    }
    ::std::uint64_t sdbm_byte_view_steps(wide_text const s)
    {
        return sdbm_steps(::scl::hash::byte_view(s));
    }

    ::std::uint64_t siphash_shipped(text const s) { return ::scl::hash::siphash(s); }
    ::std::uint64_t siphash_released(text const s) { return released_siphash(s); }
    ::std::uint64_t siphash_shifts(text const s)
    {
        return siphash_blocks<load_by_shifts>(s.data(), s.size());
    }
    ::std::uint64_t siphash_copy(text const s)
    {
        return siphash_blocks<load_by_copy>(s.data(), s.size());
    }
    ::std::uint64_t siphash_shifts_switch(text const s)
    {
        return siphash_blocks_switch<load_by_shifts>(s.data(), s.size());
    }
    ::std::uint64_t siphash_copy_switch(text const s)
    {
        return siphash_blocks_switch<load_by_copy>(s.data(), s.size());
    }
    ::std::uint64_t siphash_overlap_text(text const s)
    {
        return siphash_overlap(s.data(), s.size());
    }
    ::std::uint64_t siphash_gathered_text(text const s) { return siphash_gathered(s); }
    ::std::uint64_t siphash_byte_view_shipped(wide_text const s)
    {
        return ::scl::hash::siphash(::scl::hash::byte_view(s));
    }
    ::std::uint64_t siphash_byte_view_released(wide_text const s)
    {
        return released_siphash(::scl::hash::byte_view(s));
    }
    ::std::uint64_t siphash_byte_view_gathered(wide_text const s)
    {
        return siphash_gathered(::scl::hash::byte_view(s));
    }

    ::std::uint64_t key_shipped(text const s) { return ::scl::hash::key<>{s}.value; }
} // namespace scl::benchmarks
