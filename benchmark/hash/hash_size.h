#pragma once

#include <cstdint>
#include <string_view>

namespace scl::benchmarks
{
    using text = ::std::string_view;
    using wide_text = ::std::u16string_view;

    ::std::uint64_t fnv1a_shipped(text s);
    ::std::uint64_t fnv1a_pointer(text s);
    ::std::uint64_t fnv1a_unrolled(text s);
    ::std::uint64_t fnv1a_range(text s);
    ::std::uint64_t fnv1a_head(text s);
    ::std::uint64_t fnv1a_head_le(text s);
    ::std::uint64_t fnv1a_byte_view_shipped(wide_text s);

    ::std::uint64_t djb2_shipped(text s);
    ::std::uint64_t djb2_pointer(text s);
    ::std::uint64_t djb2_unrolled(text s);
    ::std::uint64_t djb2_range(text s);
    ::std::uint64_t djb2_head(text s);
    ::std::uint64_t djb2_head_le(text s);

    ::std::uint32_t jenkins_shipped(text s);
    ::std::uint32_t jenkins_pointer(text s);
    ::std::uint32_t jenkins_unrolled(text s);
    ::std::uint32_t jenkins_range(text s);
    ::std::uint32_t jenkins_head(text s);
    ::std::uint32_t jenkins_head_le(text s);

    ::std::uint64_t sdbm_shipped(text s);
    ::std::uint64_t sdbm_released(text s);
    ::std::uint64_t sdbm_pointer(text s);
    ::std::uint64_t sdbm_unrolled(text s);
    ::std::uint64_t sdbm_powers4(text s);
    ::std::uint64_t sdbm_powers8(text s);
    ::std::uint64_t sdbm_blocks4_text(text s);
    ::std::uint64_t sdbm_blocks8_text(text s);
    ::std::uint64_t sdbm_blocks16_text(text s);
    ::std::uint64_t sdbm_blocks32_text(text s);
    ::std::uint64_t sdbm_split8_text(text s);
    ::std::uint64_t sdbm_split16_text(text s);
    ::std::uint64_t sdbm_split32_text(text s);
    ::std::uint64_t sdbm_tail_switch_text(text s);
    ::std::uint64_t sdbm_head_text(text s);
    ::std::uint64_t sdbm_short_text(text s);
    ::std::uint64_t sdbm_gathered_text(text s);
    ::std::uint64_t sdbm_byte_view_shipped(wide_text s);
    ::std::uint64_t sdbm_byte_view_gathered(wide_text s);
    ::std::uint64_t sdbm_byte_view_steps(wide_text s);

    ::std::uint64_t siphash_shipped(text s);
    ::std::uint64_t siphash_released(text s);
    ::std::uint64_t siphash_shifts(text s);
    ::std::uint64_t siphash_copy(text s);
    ::std::uint64_t siphash_shifts_switch(text s);
    ::std::uint64_t siphash_copy_switch(text s);
    ::std::uint64_t siphash_overlap_text(text s);
    ::std::uint64_t siphash_gathered_text(text s);
    ::std::uint64_t siphash_byte_view_shipped(wide_text s);
    ::std::uint64_t siphash_byte_view_released(wide_text s);
    ::std::uint64_t siphash_byte_view_gathered(wide_text s);

    ::std::uint64_t key_shipped(text s);
} // namespace scl::benchmarks
