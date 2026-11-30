#include "flags/flags_storage.h"

#include <benchmark/benchmark.h>
#include <scl/utility/flags.h>

#include <array>
#include <cstddef>
#include <cstdint>

namespace
{
    enum class bit : unsigned
    {
    };

    template <::std::size_t Width>
    using shipped = ::scl::flags<bit, Width>;

    template <::std::size_t Width>
    using bytes = ::scl::benchmarks::word_flags<bit, Width, ::std::uint8_t>;

    template <::std::size_t Width>
    using narrow_words = ::scl::benchmarks::word_flags<bit, Width, ::std::uint32_t>;

    template <::std::size_t Width>
    using wide_words = ::scl::benchmarks::word_flags<bit, Width, ::std::uint64_t>;

    template <::std::size_t Width>
    using baseline = ::scl::benchmarks::baseline_flags<bit, Width, ::scl::detail::flags_word_t<Width>>;

    template <::std::size_t Width>
    using bitsets = ::scl::benchmarks::bitset_flags<bit, Width>;

    template <typename Set>
    struct width_of;

    template <::std::size_t Width>
    struct width_of<shipped<Width>>
    {
        static constexpr ::std::size_t value = Width;
    };

    template <typename Enum, ::std::size_t Width, typename Word>
    struct width_of<::scl::benchmarks::word_flags<Enum, Width, Word>>
    {
        static constexpr ::std::size_t value = Width;
    };

    template <typename Enum, ::std::size_t Width, typename Word>
    struct width_of<::scl::benchmarks::baseline_flags<Enum, Width, Word>>
    {
        static constexpr ::std::size_t value = Width;
    };

    template <::std::size_t Width>
    struct width_of<bitsets<Width>>
    {
        static constexpr ::std::size_t value = Width;
    };

    // The second bit, the middle one and the last one, so that a scan of a wide set crosses
    // every word.
    template <typename Set>
    ::std::array<bit, 3> spread()
    {
        constexpr ::std::size_t width = width_of<Set>::value;
        return {bit{1}, bit{width / 2}, bit{width - 1}};
    }

    template <typename Set>
    struct operands
    {
        ::std::array<bit, 3> values = spread<Set>();
        Set held{values[0], values[1], values[2]};
        Set same{values[0], values[1], values[2]};
        Set tail{values[1], values[2]};
        Set first{values[0]};
        Set last{values[2]};
        bit value = values[2];
    };

    // A call runs on a batch of operand sets in each iteration, so the cost of the loop and of the
    // barriers that keep the compiler from removing the work is shared by the calls of a batch.
    inline constexpr ::std::size_t batch = 16;

    template <typename Set, typename Call>
    void time_query(::benchmark::State & state, Call call)
    {
        ::std::array<operands<Set>, batch> data;
        ::std::array<decltype(call(data[0])), batch> results{};
        for (auto _ : state)
        {
            ::benchmark::DoNotOptimize(data);
            for (::std::size_t index = 0; index < batch; ++index)
                results[index] = call(data[index]);
            ::benchmark::DoNotOptimize(results);
        }
    }

    // Each call changes a fresh copy, so no call waits for the result of another.
    template <typename Set, typename Call>
    void time_update(::benchmark::State & state, Call call)
    {
        ::std::array<operands<Set>, batch> data;
        ::std::array<Set, batch> held;
        for (auto _ : state)
        {
            ::benchmark::DoNotOptimize(data);
            for (::std::size_t index = 0; index < batch; ++index)
            {
                held[index] = data[index].held;
                call(held[index], data[index]);
            }
            ::benchmark::DoNotOptimize(held);
        }
    }

    template <typename Set>
    void construct(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) {
            return Set{data.values[0], data.values[1], data.values[2]};
        });
    }

    template <typename Set>
    void subscript(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held[data.value]; });
    }

    template <typename Set>
    void contains(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held.contains(data.value); });
    }

    template <typename Set>
    void all_of_values(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) {
            return data.held.all_of(data.values[0], data.values[2]);
        });
    }

    template <typename Set>
    void any_of_values(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) {
            return data.last.any_of(data.values[0], data.values[2]);
        });
    }

    template <typename Set>
    void none_of_values(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) {
            return data.last.none_of(data.values[0], data.values[1]);
        });
    }

    template <typename Set>
    void all_of_set(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held.all_of(data.tail); });
    }

    template <typename Set>
    void any_of_set(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.tail.any_of(data.last); });
    }

    template <typename Set>
    void none_of_set(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.last.none_of(data.first); });
    }

    // The only value is the last bit, so a scan from the first word reaches the end.
    template <typename Set>
    void any(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.last.any(); });
    }

    template <typename Set>
    void none(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.last.none(); });
    }

    template <typename Set>
    void empty(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.last.empty(); });
    }

    template <typename Set>
    void to_bool(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return static_cast<bool>(data.last); });
    }

    template <typename Set>
    void size(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held.size(); });
    }

    template <typename Set>
    void equal(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held == data.same; });
    }

    template <typename Set>
    void union_of_sets(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held | data.tail; });
    }

    template <typename Set>
    void intersection_of_sets(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held & data.tail; });
    }

    template <typename Set>
    void symmetric_difference_of_sets(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held ^ data.tail; });
    }

    template <typename Set>
    void difference_of_sets(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held - data.tail; });
    }

    template <typename Set>
    void union_with_value(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held | data.value; });
    }

    template <typename Set>
    void intersection_with_value(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held & data.value; });
    }

    template <typename Set>
    void symmetric_difference_with_value(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held ^ data.value; });
    }

    template <typename Set>
    void difference_with_value(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) { return data.held - data.value; });
    }

    template <typename Set>
    void add_set(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const & data) { held |= data.tail; });
    }

    template <typename Set>
    void keep_set(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const & data) { held &= data.tail; });
    }

    template <typename Set>
    void toggle_set(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const & data) { held ^= data.tail; });
    }

    template <typename Set>
    void remove_set(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const & data) { held -= data.last; });
    }

    template <typename Set>
    void add_value(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const & data) { held |= data.value; });
    }

    template <typename Set>
    void keep_value(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const & data) { held &= data.value; });
    }

    template <typename Set>
    void toggle_value(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const & data) { held ^= data.value; });
    }

    template <typename Set>
    void remove_value(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const & data) { held -= data.value; });
    }

    template <typename Set>
    void clear(::benchmark::State & state)
    {
        time_update<Set>(state, [](auto & held, auto const &) { held.clear(); });
    }

    template <typename Set>
    void iterate(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) {
            unsigned sum = 0;
            for (bit const value : data.held)
                sum += static_cast<unsigned>(value);
            return sum;
        });
    }

    template <typename Set>
    void iterate_backward(::benchmark::State & state)
    {
        time_query<Set>(state, [](auto & data) {
            unsigned sum = 0;
            for (auto it = data.held.end(); it != data.held.begin();)
                sum += static_cast<unsigned>(*--it);
            return sum;
        });
    }

#define SCL_FLAGS_BENCHMARK_STORAGE(case_, storage) \
    BENCHMARK_TEMPLATE(case_, storage<8>);          \
    BENCHMARK_TEMPLATE(case_, storage<32>);         \
    BENCHMARK_TEMPLATE(case_, storage<64>);         \
    BENCHMARK_TEMPLATE(case_, storage<256>)

#define SCL_FLAGS_BENCHMARK(case_)                    \
    SCL_FLAGS_BENCHMARK_STORAGE(case_, shipped);      \
    SCL_FLAGS_BENCHMARK_STORAGE(case_, baseline);     \
    SCL_FLAGS_BENCHMARK_STORAGE(case_, bytes);        \
    SCL_FLAGS_BENCHMARK_STORAGE(case_, narrow_words); \
    SCL_FLAGS_BENCHMARK_STORAGE(case_, wide_words);   \
    SCL_FLAGS_BENCHMARK_STORAGE(case_, bitsets)

    SCL_FLAGS_BENCHMARK(construct);
    SCL_FLAGS_BENCHMARK(subscript);
    SCL_FLAGS_BENCHMARK(contains);
    SCL_FLAGS_BENCHMARK(all_of_values);
    SCL_FLAGS_BENCHMARK(any_of_values);
    SCL_FLAGS_BENCHMARK(none_of_values);
    SCL_FLAGS_BENCHMARK(all_of_set);
    SCL_FLAGS_BENCHMARK(any_of_set);
    SCL_FLAGS_BENCHMARK(none_of_set);
    SCL_FLAGS_BENCHMARK(any);
    SCL_FLAGS_BENCHMARK(none);
    SCL_FLAGS_BENCHMARK(empty);
    SCL_FLAGS_BENCHMARK(to_bool);
    SCL_FLAGS_BENCHMARK(size);
    SCL_FLAGS_BENCHMARK(equal);
    SCL_FLAGS_BENCHMARK(union_of_sets);
    SCL_FLAGS_BENCHMARK(intersection_of_sets);
    SCL_FLAGS_BENCHMARK(symmetric_difference_of_sets);
    SCL_FLAGS_BENCHMARK(difference_of_sets);
    SCL_FLAGS_BENCHMARK(union_with_value);
    SCL_FLAGS_BENCHMARK(intersection_with_value);
    SCL_FLAGS_BENCHMARK(symmetric_difference_with_value);
    SCL_FLAGS_BENCHMARK(difference_with_value);
    SCL_FLAGS_BENCHMARK(add_set);
    SCL_FLAGS_BENCHMARK(keep_set);
    SCL_FLAGS_BENCHMARK(toggle_set);
    SCL_FLAGS_BENCHMARK(remove_set);
    SCL_FLAGS_BENCHMARK(add_value);
    SCL_FLAGS_BENCHMARK(keep_value);
    SCL_FLAGS_BENCHMARK(toggle_value);
    SCL_FLAGS_BENCHMARK(remove_value);
    SCL_FLAGS_BENCHMARK(clear);
    SCL_FLAGS_BENCHMARK(iterate);
    SCL_FLAGS_BENCHMARK(iterate_backward);
} // namespace
