#include "hash/hash_variants.h"

#include <benchmark/benchmark.h>
#include <scl/utility/hash/byte_view.h>
#include <scl/utility/hash/djb2.h>
#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>
#include <scl/utility/hash/siphash.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace
{
    // The calls of one iteration hash a batch of different inputs of one length, so the cost of
    // the loop and of the barriers is shared by the calls of a batch.
    inline constexpr ::std::size_t batch = 8;

    inline constexpr ::std::array<::std::size_t, 8> lengths{3, 6, 8, 15, 32, 64, 255, 1024};

    template <typename Text>
    ::std::array<Text, batch> make_inputs(::std::size_t const length)
    {
        ::std::array<Text, batch> inputs;
        ::std::uint32_t seed = static_cast<::std::uint32_t>(length) * 2654435761u + 1u;
        for (Text & input : inputs)
        {
            input.resize(length);
            for (auto & c : input)
            {
                seed = seed * 1664525u + 1013904223u;
                c = static_cast<typename Text::value_type>(seed >> 24);
            }
        }
        return inputs;
    }

    template <typename Text, typename Call, typename Reference>
    void time_hash(::benchmark::State & state, Call call, Reference reference)
    {
        auto inputs = make_inputs<Text>(static_cast<::std::size_t>(state.range(0)));
        for (Text const & input : inputs)
        {
            if (call(input) != reference(input))
            {
                state.SkipWithError("the variant gives another value");
                return;
            }
        }

        ::std::array<decltype(call(inputs[0])), batch> results{};
        for (auto _ : state)
        {
            ::benchmark::DoNotOptimize(inputs);
            for (::std::size_t i = 0; i < batch; ++i)
                results[i] = call(inputs[i]);
            ::benchmark::DoNotOptimize(results);
        }
        state.SetItemsProcessed(state.iterations() * static_cast<::std::int64_t>(batch));
    }

    void apply_lengths(::benchmark::Benchmark * const b)
    {
        for (::std::size_t const length : lengths)
            b->Arg(static_cast<::std::int64_t>(length));
    }

    using text = ::std::string;

    // --- shipped functions ---

#define SCL_HASH_SHIPPED(name, function)                                               \
    void name(::benchmark::State & state)                                              \
    {                                                                                  \
        auto const f = [](text const & s) { return function(::std::string_view{s}); }; \
        time_hash<text>(state, f, f);                                                  \
    }                                                                                  \
    BENCHMARK(name)->Apply(apply_lengths);

    SCL_HASH_SHIPPED(fnv1a_shipped, ::scl::hash::fnv1a)
    SCL_HASH_SHIPPED(djb2_shipped, ::scl::hash::djb2)
    SCL_HASH_SHIPPED(sdbm_shipped, ::scl::hash::sdbm)
    SCL_HASH_SHIPPED(jenkins_shipped, ::scl::hash::jenkins_one_at_a_time)
    SCL_HASH_SHIPPED(siphash_shipped, ::scl::hash::siphash)

    void key_shipped(::benchmark::State & state)
    {
        auto const f = [](text const & s) { return ::scl::hash::key<>{::std::string_view{s}}.value; };
        auto const r = [](text const & s) { return ::scl::hash::siphash(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(key_shipped)->Apply(apply_lengths);

    // --- byte loops over the pointer ---

#define SCL_HASH_LOOP(name, loop, step, function)                                        \
    void name(::benchmark::State & state)                                                \
    {                                                                                    \
        auto const f = [](text const & s) {                                              \
            return ::scl::benchmarks::loop<::scl::benchmarks::step>(s.data(), s.size()); \
        };                                                                               \
        auto const r = [](text const & s) { return function(::std::string_view{s}); };   \
        time_hash<text>(state, f, r);                                                    \
    }                                                                                    \
    BENCHMARK(name)->Apply(apply_lengths);

    SCL_HASH_LOOP(fnv1a_range, range_loop, fnv1a_step, ::scl::hash::fnv1a)
    SCL_HASH_LOOP(djb2_range, range_loop, djb2_step, ::scl::hash::djb2)
    SCL_HASH_LOOP(jenkins_range, range_loop, jenkins_step, ::scl::hash::jenkins_one_at_a_time)
    SCL_HASH_LOOP(fnv1a_pointer, pointer_loop, fnv1a_step, ::scl::hash::fnv1a)
    SCL_HASH_LOOP(fnv1a_unrolled, unrolled_loop, fnv1a_step, ::scl::hash::fnv1a)
    SCL_HASH_LOOP(djb2_pointer, pointer_loop, djb2_step, ::scl::hash::djb2)
    SCL_HASH_LOOP(djb2_unrolled, unrolled_loop, djb2_step, ::scl::hash::djb2)
    SCL_HASH_LOOP(sdbm_pointer, pointer_loop, sdbm_step, ::scl::hash::sdbm)
    SCL_HASH_LOOP(sdbm_unrolled, unrolled_loop, sdbm_step, ::scl::hash::sdbm)
    SCL_HASH_LOOP(jenkins_pointer, pointer_loop, jenkins_step, ::scl::hash::jenkins_one_at_a_time)
    SCL_HASH_LOOP(jenkins_unrolled, unrolled_loop, jenkins_step, ::scl::hash::jenkins_one_at_a_time)
    SCL_HASH_LOOP(fnv1a_head, head_loop, fnv1a_step, ::scl::hash::fnv1a)
    SCL_HASH_LOOP(fnv1a_head_le, head_le_loop, fnv1a_step, ::scl::hash::fnv1a)
    SCL_HASH_LOOP(djb2_head, head_loop, djb2_step, ::scl::hash::djb2)
    SCL_HASH_LOOP(djb2_head_le, head_le_loop, djb2_step, ::scl::hash::djb2)
    SCL_HASH_LOOP(jenkins_head, head_loop, jenkins_step, ::scl::hash::jenkins_one_at_a_time)
    SCL_HASH_LOOP(jenkins_head_le, head_le_loop, jenkins_step, ::scl::hash::jenkins_one_at_a_time)

    void sdbm_released(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::released_sdbm(::std::string_view{s});
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_released)->Apply(apply_lengths);

    void sdbm_gathered(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_gathered(::std::string_view{s});
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_gathered)->Apply(apply_lengths);

    void sdbm_blocks4(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_blocks<4>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_blocks4)->Apply(apply_lengths);

    void sdbm_blocks8(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_blocks<8>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_blocks8)->Apply(apply_lengths);

    void sdbm_blocks16(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_blocks<16>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_blocks16)->Apply(apply_lengths);

    void sdbm_blocks32(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_blocks<32>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_blocks32)->Apply(apply_lengths);

    void sdbm_split8(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_split<8>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_split8)->Apply(apply_lengths);

    void sdbm_split16(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_split<16>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_split16)->Apply(apply_lengths);

    void sdbm_split32(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_split<32>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_split32)->Apply(apply_lengths);

    void sdbm_powers4(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_powers<4>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_powers4)->Apply(apply_lengths);

    void sdbm_tail_switch(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_tail_switch(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_tail_switch)->Apply(apply_lengths);

    void sdbm_head(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_head(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_head)->Apply(apply_lengths);

    void sdbm_short(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_short(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_short)->Apply(apply_lengths);

    void sdbm_powers8(::benchmark::State & state)
    {
        auto const f = [](text const & s) {
            return ::scl::benchmarks::sdbm_powers<8>(s.data(), s.size());
        };
        auto const r = [](text const & s) { return ::scl::hash::sdbm(::std::string_view{s}); };
        time_hash<text>(state, f, r);
    }
    BENCHMARK(sdbm_powers8)->Apply(apply_lengths);

    // --- SipHash in blocks of eight bytes ---

#define SCL_HASH_SIP(name, expression)                                                             \
    void name(::benchmark::State & state)                                                          \
    {                                                                                              \
        auto const f = [](text const & s) { return expression; };                                  \
        auto const r = [](text const & s) { return ::scl::hash::siphash(::std::string_view{s}); }; \
        time_hash<text>(state, f, r);                                                              \
    }                                                                                              \
    BENCHMARK(name)->Apply(apply_lengths);

    SCL_HASH_SIP(
        siphash_shifts,
        ::scl::benchmarks::siphash_blocks<::scl::benchmarks::load_by_shifts>(s.data(), s.size()))
    SCL_HASH_SIP(
        siphash_copy,
        ::scl::benchmarks::siphash_blocks<::scl::benchmarks::load_by_copy>(s.data(), s.size()))
    SCL_HASH_SIP(
        siphash_shifts_switch,
        ::scl::benchmarks::siphash_blocks_switch<::scl::benchmarks::load_by_shifts>(s.data(), s.size()))
    SCL_HASH_SIP(
        siphash_copy_switch,
        ::scl::benchmarks::siphash_blocks_switch<::scl::benchmarks::load_by_copy>(s.data(), s.size()))
    SCL_HASH_SIP(siphash_overlap, ::scl::benchmarks::siphash_overlap(s.data(), s.size()))
    SCL_HASH_SIP(siphash_released, ::scl::benchmarks::released_siphash(::std::string_view{s}))
    SCL_HASH_SIP(siphash_gathered, ::scl::benchmarks::siphash_gathered(::std::string_view{s}))

    // --- a range that is not contiguous: the bytes of 16-bit code units ---

    using wide_text = ::std::u16string;

    void siphash_byte_view_shipped(::benchmark::State & state)
    {
        auto const f = [](wide_text const & s) {
            return ::scl::hash::siphash(::scl::hash::byte_view(s));
        };
        time_hash<wide_text>(state, f, f);
    }
    BENCHMARK(siphash_byte_view_shipped)->Apply(apply_lengths);

    void siphash_byte_view_released(::benchmark::State & state)
    {
        auto const f = [](wide_text const & s) {
            return ::scl::benchmarks::released_siphash(::scl::hash::byte_view(s));
        };
        auto const r = [](wide_text const & s) {
            return ::scl::hash::siphash(::scl::hash::byte_view(s));
        };
        time_hash<wide_text>(state, f, r);
    }
    BENCHMARK(siphash_byte_view_released)->Apply(apply_lengths);

    void siphash_byte_view_gathered(::benchmark::State & state)
    {
        auto const f = [](wide_text const & s) {
            return ::scl::benchmarks::siphash_gathered(::scl::hash::byte_view(s));
        };
        auto const r = [](wide_text const & s) {
            return ::scl::hash::siphash(::scl::hash::byte_view(s));
        };
        time_hash<wide_text>(state, f, r);
    }
    BENCHMARK(siphash_byte_view_gathered)->Apply(apply_lengths);

    void sdbm_byte_view_shipped(::benchmark::State & state)
    {
        auto const f = [](wide_text const & s) {
            return ::scl::hash::sdbm(::scl::hash::byte_view(s));
        };
        time_hash<wide_text>(state, f, f);
    }
    BENCHMARK(sdbm_byte_view_shipped)->Apply(apply_lengths);

    void sdbm_byte_view_gathered(::benchmark::State & state)
    {
        auto const f = [](wide_text const & s) {
            return ::scl::benchmarks::sdbm_gathered(::scl::hash::byte_view(s));
        };
        auto const r = [](wide_text const & s) {
            return ::scl::hash::sdbm(::scl::hash::byte_view(s));
        };
        time_hash<wide_text>(state, f, r);
    }
    BENCHMARK(sdbm_byte_view_gathered)->Apply(apply_lengths);

    void sdbm_byte_view_steps(::benchmark::State & state)
    {
        auto const f = [](wide_text const & s) {
            return ::scl::benchmarks::sdbm_steps(::scl::hash::byte_view(s));
        };
        auto const r = [](wide_text const & s) {
            return ::scl::hash::sdbm(::scl::hash::byte_view(s));
        };
        time_hash<wide_text>(state, f, r);
    }
    BENCHMARK(sdbm_byte_view_steps)->Apply(apply_lengths);

    void fnv1a_byte_view_shipped(::benchmark::State & state)
    {
        auto const f = [](wide_text const & s) {
            return ::scl::hash::fnv1a(::scl::hash::byte_view(s));
        };
        time_hash<wide_text>(state, f, f);
    }
    BENCHMARK(fnv1a_byte_view_shipped)->Apply(apply_lengths);
} // namespace
