# Flags Benchmarks

- Suite: `benchmark/flags/`
- Configure: the directory `project/cmake/benchmark` of the module added to the build tree after
  `project/cmake`; the timing target needs the variable `BENCHMARK_FOUND` and the target
  `benchmark::benchmark_main`
- Timing target: `utility_flags_gbench`
- Size target: `utility_flags_size`

## Scope

The time of one call of the member functions and operators of the class template `scl::flags` is
given on this page, together with how that time compares with the same calls of the class template
`std::bitset` and with other storage variants of the bits of a set. The width of a set, the greatest
number of values it can hold, is given by the template parameter `BitCount`.

On average the calls of the class template `scl::flags` are faster than the same calls of the class
template `std::bitset` in each of the five measured configurations of compiler and system, and
the geometric mean of the ratio of the times lies between 0.65 and 0.82. In some cases a call of
the class template `scl::flags` is slower than the same call of the class template `std::bitset`,
and for each such case the section [Comparison with `std::bitset`](#comparison-with-stdbitset)
shows, from the code the compiler generates, that the difference comes not from the algorithms of
the class template `scl::flags` but from the layout of the class template `std::bitset` in
the library, from the vectorization of the batch of calls, or from the placement of the code.

The bits of a set are kept in an array of unsigned integers, and the integer width was chosen by
comparing the storage variants:

- Where the width of a set is at most 32, the bits are kept in one 32-bit integer, since with
  a 64-bit integer the calls take 3-7% longer on average than with a 32-bit one, and the size of
  the set doubles.
- Where the width of a set exceeds 32 and the type `std::size_t` has 64 bits, the bits are kept in
  an array of 64-bit integers, 64 bits to each integer. For example, at the width 64 the bits are
  kept in one integer, and at the width 100 in two. This storage was chosen since with 32-bit
  integers the calls take 1.2-1.9 times as long on average as with 64-bit ones.
- Where the width of a set exceeds 32 and the type `std::size_t` has 32 bits, as on the Cortex-M4
  processor, the bits are kept in an array of 32-bit integers, 32 bits to each integer. For example,
  at the width 100 the bits are kept in four integers. This storage was chosen since on such
  a platform a bitwise operation on a 64-bit integer takes two 32-bit instructions, and a search for
  a set bit takes a call to a function of the library libgcc.

The size of the code built for the Cortex-M4 processor was measured as well, for each storage
variant except `baseline`. The size and the alignment of a set for each width are given on the page
of the class template `scl::flags`, in the section [Template
parameters](flags.md#template-parameters).

## Method

### Storage variants

The storage variants differ in what holds the bits of a set and in the algorithms run over them:

| Variant | Storage of the bits and algorithms |
|---|---|
| `shipped` | the class template `scl::flags` as shipped |
| `baseline` | integers of the same width as in the variant `shipped`, with direct algorithms that leave a loop early |
| `bytes` | 8-bit integers, that is, bytes, with the algorithms of the class template `scl::flags` |
| `narrow_words` | 32-bit integers at every width, with the algorithms of the class template `scl::flags` |
| `wide_words` | 64-bit integers at every width, with the algorithms of the class template `scl::flags` |
| `bitsets` | an object of the type `std::bitset<Width>`, where the template argument `Width` is the width of the set |

The variants `bytes`, `narrow_words` and `wide_words` run the algorithm of the class template
`scl::flags`, so a difference in time between them and the variant `shipped` comes from the integer
width. The one exception is the bit count of the variant `bytes` with GCC, which counts
the bits of each byte by the function `std::popcount`. The variant `baseline`, in turn, keeps
the integer width of the variant `shipped` and runs direct algorithms. For example, its member
function `any_of` walks the integers and returns `true` at the first integer where the sets
intersect, and its member function `all_of` taking values first builds a set of those values.
A difference between the variants `baseline` and `shipped` therefore comes from the algorithms
alone. The variant `bitsets` calls the member functions of the class template `std::bitset`.

### Cases

A case is one timed call. Each case is run at the widths 8, 32, 64 and 256. The set `set` of each
case holds the values `a`, `b` and `c`, which are the second, the middle and the last of the values
the width admits. The value `c` is kept in the last integer of the set, so a search for the bits
that are set visits every integer of the set. The notation `{b, c}` stands for the set of the values
`b` and `c`.

| Case | Call |
|---|---|
| `construct` | the constructor building `{a, b, c}` |
| `subscript` | `set[c]` |
| `contains` | `set.contains(c)` |
| `all_of_values` | `set.all_of(a, c)` |
| `any_of_values` | `{c}.any_of(a, c)` |
| `none_of_values` | `{c}.none_of(a, b)` |
| `all_of_set` | `set.all_of({b, c})` |
| `any_of_set` | `{b, c}.any_of({c})` |
| `none_of_set` | `{c}.none_of({a})` |
| `any`, `none`, `empty`, `to_bool` | `any()`, `none()`, `empty()` and `static_cast<bool>` on `{c}`, so every integer of the set is visited |
| `size` | `set.size()`, and in the variant `bitsets` a call to the member function `count()` |
| `equal` | `set == {a, b, c}`, so every integer of the set is compared |
| `union_of_sets`, `intersection_of_sets`, `symmetric_difference_of_sets`, `difference_of_sets` | `set \| {b, c}`, `set & {b, c}`, `set ^ {b, c}` and `set - {b, c}` |
| `union_with_value`, `intersection_with_value`, `symmetric_difference_with_value`, `difference_with_value` | `set \| c`, `set & c`, `set ^ c` and `set - c` |
| `add_set`, `keep_set`, `toggle_set`, `remove_set` | `set \|= {b, c}`, `set &= {b, c}`, `set ^= {b, c}` and `set -= {c}` |
| `add_value`, `keep_value`, `toggle_value`, `remove_value` | `set \|= c`, `set &= c`, `set ^= c` and `set -= c` |
| `clear` | `set.clear()` |
| `iterate` | a range-based `for` over the set `set` |
| `iterate_backward` | a walk over the set `set` from `end()` back to `begin()` |

The member functions `all()` and `operator~` are not timed, since they need the static reflection of
C++26 while the suite is built as C++20. The member function `capacity()` is not timed either, since
it returns a constant. The member functions `cbegin()`, `rbegin()` and the other functions that
return iterators are not timed, since they only call the member functions `begin()` and `end()`.

### Batch of calls

One call lasts from a fraction of a nanosecond to a few nanoseconds, so each iteration of the timing
loop runs a batch of 16 calls over 16 independent sets of arguments. The function
`benchmark::DoNotOptimize`, which keeps the compiler from discarding the calls, is called before
the batch and after it, and the cost of these calls and of the loop itself is shared by the 16 calls
of the batch. The time of one call is the time of an iteration divided by 16.

Where a call changes the set, as in the case `add_set`, the set `set` is copied afresh from
an unchanged source set before each call. No call therefore waits for the result of the previous
one, and each call changes the set in the same initial state. The copy is made in every storage
variant and is included in the time of the call.

The calls of a batch do not depend on each other, so a compiler may unroll the batch or run several
calls with one vector instruction. Not every compiler does so, nor for every storage variant, and
such differences are examined in the section [Comparison with
`std::bitset`](#comparison-with-stdbitset).

### Rounds and floor

The six storage variants are built into one program and measured in one process, so the machine
heating up during the measurement affects every variant alike. The program built by each compiler is
measured in four rounds run one after another, and in each round it is run twice.

The times of two runs of one program differ only by noise. The relative difference in time between
the two runs of a round is the null channel, and the null floor of a compiler is the 90th percentile
of the null channel over all the cases and all the rounds of that compiler. A variant counts as
faster or slower than the variant `shipped` only where its time differs in the same direction in all
four rounds, and by more than the null floor. Otherwise the times of the two variants count as
equal.

| Compiler | Median of the null channel | Null floor (90th percentile) | Largest value of the null channel |
|---|---|---|---|
| GCC 13.1 | +0.17% | 2.48% | 22.5% |
| Clang 22.1 | +0.09% | 2.36% | 9.5% |
| MSVC 19.44 | +0.10% | 2.25% | 19.7% |
| GCC 16.0.1, Linux | -0.15% | 4.35% | 18.2% |
| Clang 22.1, Linux | -0.57% | 6.35% | 84.7% |

The largest value of the null channel comes from a single outlier that occurs in fewer than four
rounds, so it does not change the conclusions.

The cases `difference_of_sets` and `remove_set` were measured by a separate program built from
the final code, also in four rounds of two runs. The other cases were measured by a program that
differs only in the code of the operators `-` and `-=` with a set, so their instructions match
the final ones, while the addresses of their code may differ, which shows with MSVC alone.

In both runs of a round the same program is executed, so the code of each variant lies at the same
addresses in both runs, and the null channel does not include the effect of code placement. That
effect shows on the variant `narrow_words` at the widths 8 and 32: it runs the same instructions
over the same 32-bit integers as the variant `shipped`, but its code lies at other addresses. With
GCC and Clang the times of these two variants are equal in every case but the case `iterate` at
the width 8 with Clang 22.1 on Windows. With MSVC they differ in 19 cases out of 68, in both
directions and by up to 39%, for example in the case `intersection_of_sets` at the width 8. With
MSVC a difference of up to 39% in a single case may therefore come from the placement of the code
rather than from the instructions, so with MSVC the counts faster and slower, like the geometric
mean, include such differences.

### Settings

Each case runs 15 repetitions of at least 0.05 seconds each, and the value of the case is the median
of the repetitions. The repetitions were kept short since the program holds 816 measurements,
34 cases for each of the six variants at each of the four widths. Even within 0.05 seconds the batch
of calls is repeated at least 15 thousand times.

On Windows the process is bound to one logical processor and run at high priority. On Linux, run in
WSL 2 on the same machine, the process is bound to one logical processor by the command `taskset`
and run at normal priority. The processor of the machine is an Intel Core i7-10875H.

| System | Compiler | Library | Compiler options |
|---|---|---|---|
| Windows | GCC 13.1 (MinGW) | libstdc++ | `-O3`, `-std=gnu++20` |
| Windows | Clang 22.1 | MSVC | `-O3`, `-std=gnu++20` |
| Windows | MSVC 19.44 | MSVC | `/O2 /Ob2`, `/std:c++20` |
| Linux | GCC 16.0.1 | libstdc++ | `-O3`, `-std=gnu++20` |
| Linux | Clang 22.1 | libstdc++ | `-O3`, `-std=gnu++20` |

## Cost per call

The tables give the median time of one call in the variant `shipped`, in nanoseconds. The time was
measured on platforms where the type `std::size_t` has 64 bits, so at the widths 8 and 32 the bits
are kept in one 32-bit integer, at the width 64 in one 64-bit integer, and at the width 256 in four
64-bit integers.

### Width 8

| Case | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| `add_set` | 0.46 | 0.23 | 0.44 | 0.46 | 0.23 |
| `add_value` | 0.59 | 0.46 | 1.08 | 0.60 | 0.46 |
| `all_of_set` | 0.50 | 0.44 | 0.57 | 0.51 | 0.45 |
| `all_of_values` | 0.82 | 0.83 | 1.07 | 0.83 | 0.84 |
| `any` | 0.33 | 0.22 | 0.29 | 0.33 | 0.22 |
| `any_of_set` | 0.50 | 0.44 | 0.58 | 0.51 | 0.45 |
| `any_of_values` | 0.81 | 0.81 | 0.97 | 0.83 | 0.83 |
| `clear` | 0.06 | 0.06 | 0.17 | 0.06 | 0.06 |
| `construct` | 1.04 | 0.93 | 2.33 | 1.05 | 0.93 |
| `contains` | 0.55 | 0.35 | 0.83 | 0.55 | 0.36 |
| `difference_of_sets` | 0.34 | 0.23 | 0.56 | 0.34 | 0.24 |
| `difference_with_value` | 0.58 | 0.29 | 1.11 | 0.54 | 0.30 |
| `empty` | 0.33 | 0.21 | 0.29 | 0.33 | 0.22 |
| `equal` | 0.23 | 0.50 | 0.36 | 0.50 | 0.50 |
| `intersection_of_sets` | 0.34 | 0.23 | 0.44 | 0.35 | 0.23 |
| `intersection_with_value` | 0.53 | 0.48 | 1.30 | 0.48 | 0.49 |
| `iterate` | 4.16 | 2.64 | 5.56 | 2.65 | 2.66 |
| `iterate_backward` | 5.55 | 5.02 | 6.21 | 6.27 | 5.03 |
| `keep_set` | 0.46 | 0.23 | 0.44 | 0.46 | 0.23 |
| `keep_value` | 0.59 | 0.58 | 1.43 | 0.60 | 0.59 |
| `none` | 0.33 | 0.22 | 0.29 | 0.33 | 0.21 |
| `none_of_set` | 0.50 | 0.46 | 0.58 | 0.50 | 0.46 |
| `none_of_values` | 0.81 | 0.81 | 0.97 | 0.83 | 0.83 |
| `remove_set` | 0.45 | 0.23 | 0.60 | 0.46 | 0.23 |
| `remove_value` | 0.70 | 0.46 | 1.08 | 0.65 | 0.47 |
| `size` | 0.53 | 1.18 | 0.92 | 0.64 | 1.19 |
| `subscript` | 0.55 | 0.35 | 0.84 | 0.56 | 0.36 |
| `symmetric_difference_of_sets` | 0.34 | 0.23 | 0.53 | 0.34 | 0.23 |
| `symmetric_difference_with_value` | 0.29 | 0.29 | 1.11 | 0.30 | 0.30 |
| `to_bool` | 0.33 | 0.22 | 0.29 | 0.33 | 0.22 |
| `toggle_set` | 0.46 | 0.23 | 0.43 | 0.47 | 0.23 |
| `toggle_value` | 0.58 | 0.46 | 1.08 | 0.60 | 0.47 |
| `union_of_sets` | 0.34 | 0.23 | 0.61 | 0.35 | 0.23 |
| `union_with_value` | 0.30 | 0.29 | 1.11 | 0.33 | 0.30 |

### Width 32

| Case | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| `add_set` | 0.46 | 0.23 | 0.43 | 0.46 | 0.23 |
| `add_value` | 0.59 | 0.46 | 1.08 | 0.60 | 0.47 |
| `all_of_set` | 0.50 | 0.45 | 0.58 | 0.51 | 0.45 |
| `all_of_values` | 0.82 | 0.83 | 1.07 | 0.84 | 0.85 |
| `any` | 0.33 | 0.22 | 0.29 | 0.33 | 0.22 |
| `any_of_set` | 0.50 | 0.44 | 0.58 | 0.50 | 0.45 |
| `any_of_values` | 0.81 | 0.82 | 0.97 | 0.84 | 0.82 |
| `clear` | 0.06 | 0.06 | 0.17 | 0.06 | 0.06 |
| `construct` | 1.05 | 0.92 | 2.64 | 1.18 | 0.94 |
| `contains` | 0.54 | 0.35 | 0.84 | 0.55 | 0.36 |
| `difference_of_sets` | 0.34 | 0.23 | 0.55 | 0.34 | 0.23 |
| `difference_with_value` | 0.58 | 0.29 | 1.12 | 0.54 | 0.30 |
| `empty` | 0.33 | 0.22 | 0.29 | 0.33 | 0.22 |
| `equal` | 0.23 | 0.50 | 0.36 | 0.51 | 0.50 |
| `intersection_of_sets` | 0.34 | 0.23 | 0.60 | 0.35 | 0.23 |
| `intersection_with_value` | 0.52 | 0.48 | 1.31 | 0.49 | 0.49 |
| `iterate` | 4.09 | 2.49 | 4.87 | 2.53 | 2.55 |
| `iterate_backward` | 5.53 | 5.06 | 6.21 | 6.26 | 5.06 |
| `keep_set` | 0.46 | 0.23 | 0.43 | 0.47 | 0.23 |
| `keep_value` | 0.58 | 0.58 | 1.42 | 0.60 | 0.59 |
| `none` | 0.33 | 0.21 | 0.29 | 0.33 | 0.22 |
| `none_of_set` | 0.50 | 0.46 | 0.53 | 0.50 | 0.46 |
| `none_of_values` | 0.81 | 0.82 | 0.97 | 0.82 | 0.83 |
| `remove_set` | 0.45 | 0.23 | 0.53 | 0.46 | 0.23 |
| `remove_value` | 0.70 | 0.46 | 1.08 | 0.65 | 0.46 |
| `size` | 0.53 | 1.17 | 0.94 | 0.63 | 1.20 |
| `subscript` | 0.55 | 0.35 | 0.84 | 0.55 | 0.36 |
| `symmetric_difference_of_sets` | 0.34 | 0.23 | 0.44 | 0.35 | 0.23 |
| `symmetric_difference_with_value` | 0.30 | 0.29 | 1.11 | 0.34 | 0.30 |
| `to_bool` | 0.33 | 0.21 | 0.29 | 0.33 | 0.21 |
| `toggle_set` | 0.46 | 0.23 | 0.44 | 0.47 | 0.23 |
| `toggle_value` | 0.58 | 0.46 | 1.08 | 0.60 | 0.46 |
| `union_of_sets` | 0.35 | 0.23 | 0.44 | 0.35 | 0.23 |
| `union_with_value` | 0.30 | 0.29 | 1.11 | 0.29 | 0.30 |

### Width 64

| Case | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| `add_set` | 0.51 | 0.26 | 0.58 | 0.51 | 0.26 |
| `add_value` | 0.59 | 0.46 | 1.09 | 0.63 | 0.46 |
| `all_of_set` | 0.56 | 0.41 | 0.55 | 0.56 | 0.41 |
| `all_of_values` | 0.82 | 0.83 | 1.07 | 0.88 | 0.84 |
| `any` | 0.45 | 0.29 | 0.29 | 0.45 | 0.30 |
| `any_of_set` | 0.56 | 0.35 | 0.53 | 0.56 | 0.35 |
| `any_of_values` | 0.81 | 0.81 | 0.98 | 0.82 | 0.83 |
| `clear` | 0.11 | 0.11 | 0.29 | 0.11 | 0.11 |
| `construct` | 1.04 | 0.92 | 2.40 | 1.05 | 0.93 |
| `contains` | 0.55 | 0.35 | 0.83 | 0.55 | 0.36 |
| `difference_of_sets` | 0.25 | 0.25 | 0.55 | 0.25 | 0.25 |
| `difference_with_value` | 0.58 | 0.29 | 1.11 | 0.54 | 0.30 |
| `empty` | 0.44 | 0.29 | 0.29 | 0.45 | 0.30 |
| `equal` | 0.23 | 0.45 | 0.36 | 0.56 | 0.45 |
| `intersection_of_sets` | 0.26 | 0.26 | 0.43 | 0.26 | 0.26 |
| `intersection_with_value` | 0.52 | 0.48 | 1.32 | 0.51 | 0.49 |
| `iterate` | 4.56 | 2.55 | 5.68 | 2.83 | 2.68 |
| `iterate_backward` | 5.61 | 5.08 | 6.20 | 6.42 | 5.02 |
| `keep_set` | 0.51 | 0.26 | 0.58 | 0.51 | 0.26 |
| `keep_value` | 0.59 | 0.58 | 1.42 | 0.62 | 0.59 |
| `none` | 0.44 | 0.29 | 0.29 | 0.44 | 0.29 |
| `none_of_set` | 0.23 | 0.44 | 0.54 | 0.56 | 0.45 |
| `none_of_values` | 0.81 | 0.82 | 0.97 | 0.83 | 0.83 |
| `remove_set` | 0.50 | 0.25 | 0.55 | 0.50 | 0.26 |
| `remove_value` | 0.70 | 0.46 | 1.08 | 0.69 | 0.46 |
| `size` | 0.80 | 0.63 | 0.69 | 0.81 | 0.64 |
| `subscript` | 0.55 | 0.35 | 0.84 | 0.55 | 0.36 |
| `symmetric_difference_of_sets` | 0.26 | 0.26 | 0.61 | 0.26 | 0.26 |
| `symmetric_difference_with_value` | 0.29 | 0.29 | 1.11 | 0.30 | 0.30 |
| `to_bool` | 0.44 | 0.29 | 0.29 | 0.44 | 0.29 |
| `toggle_set` | 0.51 | 0.26 | 0.58 | 0.51 | 0.26 |
| `toggle_value` | 0.59 | 0.46 | 1.09 | 0.62 | 0.47 |
| `union_of_sets` | 0.26 | 0.26 | 0.53 | 0.26 | 0.26 |
| `union_with_value` | 0.29 | 0.29 | 1.16 | 0.31 | 0.30 |

### Width 256

| Case | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| `add_set` | 8.87 | 1.23 | 2.06 | 0.73 | 1.24 |
| `add_value` | 1.27 | 0.93 | 1.09 | 0.95 | 0.94 |
| `all_of_set` | 1.17 | 0.70 | 1.30 | 1.25 | 0.71 |
| `all_of_values` | 1.35 | 1.11 | 1.53 | 1.29 | 1.14 |
| `any` | 0.54 | 0.46 | 0.48 | 0.56 | 0.47 |
| `any_of_set` | 1.06 | 0.70 | 1.07 | 1.26 | 0.71 |
| `any_of_values` | 1.07 | 1.40 | 1.42 | 1.29 | 1.66 |
| `clear` | 0.45 | 0.27 | 0.51 | 0.46 | 0.36 |
| `construct` | 3.08 | 5.76 | 5.60 | 5.54 | 5.75 |
| `contains` | 0.71 | 0.48 | 0.83 | 0.69 | 0.49 |
| `difference_of_sets` | 0.63 | 0.62 | 0.85 | 0.73 | 0.62 |
| `difference_with_value` | 4.82 | 4.32 | 4.40 | 4.61 | 4.38 |
| `empty` | 0.53 | 0.46 | 0.48 | 0.56 | 0.47 |
| `equal` | 1.29 | 3.08 | 3.18 | 1.00 | 0.78 |
| `intersection_of_sets` | 0.64 | 0.64 | 0.89 | 0.64 | 0.64 |
| `intersection_with_value` | 1.51 | 1.75 | 1.92 | 1.43 | 1.77 |
| `iterate` | 4.32 | 4.87 | 8.75 | 4.64 | 4.98 |
| `iterate_backward` | 8.73 | 7.09 | 11.19 | 8.20 | 7.16 |
| `keep_set` | 8.86 | 1.23 | 2.04 | 0.73 | 1.25 |
| `keep_value` | 1.73 | 1.16 | 1.44 | 1.18 | 1.17 |
| `none` | 0.54 | 0.46 | 0.48 | 0.56 | 0.46 |
| `none_of_set` | 1.05 | 0.70 | 1.07 | 1.26 | 0.72 |
| `none_of_values` | 1.35 | 1.40 | 1.54 | 1.53 | 1.42 |
| `remove_set` | 8.67 | 1.20 | 1.72 | 0.71 | 1.21 |
| `remove_value` | 1.31 | 0.93 | 1.08 | 1.02 | 0.94 |
| `size` | 4.07 | 2.29 | 1.58 | 2.64 | 2.32 |
| `subscript` | 0.71 | 0.48 | 0.83 | 0.69 | 0.49 |
| `symmetric_difference_of_sets` | 0.64 | 0.64 | 0.89 | 0.64 | 0.64 |
| `symmetric_difference_with_value` | 1.44 | 1.74 | 1.92 | 1.94 | 1.78 |
| `to_bool` | 0.54 | 0.46 | 0.48 | 0.56 | 0.46 |
| `toggle_set` | 8.88 | 1.23 | 2.06 | 0.74 | 1.25 |
| `toggle_value` | 1.27 | 0.93 | 1.09 | 0.96 | 0.94 |
| `union_of_sets` | 0.64 | 0.64 | 0.89 | 0.64 | 0.65 |
| `union_with_value` | 1.44 | 1.75 | 1.93 | 1.71 | 1.77 |

At the width 256 the cases `add_set`, `keep_set`, `toggle_set` and `remove_set` take about 9 ns with
GCC 13.1, against 0.7 to 2.1 ns with the other compilers. With GCC 13.1 these cases take as long in
every storage variant, the variant `bitsets` included, so the time comes not from the algorithm but
from the way GCC 13.1 copies the set in the timing loop. The copy is written to memory by two 8-byte
instructions and then read by one 16-byte vector instruction. Such a read cannot take its data from
two stores that have not completed yet, and the processor waits until the stores reach the cache.

At the widths 8 and 32 the case `size` is faster with GCC than with Clang and MSVC, since, in
the code GCC generates, the bits of four sets of the batch are counted by the same vector
instructions, while, in the code Clang and MSVC generate, the batch runs in a loop over one set at
a time. At the width 256 the case `size` takes longer with GCC than with Clang 22.1 and MSVC.
The programs are built without the option `-mpopcnt`, so with GCC the bits are counted in software,
byte by byte, as described in the section [Algorithms](#algorithms), with MSVC by the instruction
`popcnt` after the processor is checked at the start of the program, and with Clang by the function
`std::popcount`, and at the width 256 the code Clang generates puts the integers of two sets of
the batch into one vector register. With the option `-mpopcnt` or `-march=x86-64-v2` the bits of
each integer are counted by one instruction with GCC as well.

## Algorithms

The algorithms of the class template `scl::flags` were chosen from the code GCC, Clang and
MSVC generate for them, and checked against the variant `baseline`. Where two compilers generate
the fastest code from different forms of one algorithm, each compiler gets its own form.

- **Predicates over sets.** The member functions `all_of`, `any_of` and `none_of` taking a set do
  not leave the loop early. For example, the member function `all_of` combines by OR the missing
  bits of every integer and compares the result with zero once, after the loop. Leaving the loop at
  the first integer that decides the answer adds a conditional branch for each integer, while
  without an early exit the compilers turn the loop into a short chain of `or` instructions or into
  vector code.
- **The member function `any()`.** With GCC and MSVC every integer of the set is combined by OR in
  one expression where the set takes at most eight integers, and in a loop where it takes more.
  Clang turns a loop with an early exit into a chain of `or` instructions by itself, but turns one
  OR expression over four integers into vector code that runs longer at the width 256 than the chain
  of `or` instructions. With Clang the member function `any()` therefore leaves the loop at
  the first nonzero integer.
- **Predicates over values.** Where the set takes one integer, the member functions `all_of`,
  `any_of` and `none_of` taking values build one mask of all the values and compare it with
  the integer once. Where the set takes several integers, the bit of each value is tested
  separately, with no set built of the values.
- **The member function `size()`.** The way the set bits are counted depends on the compiler and
  the platform:
  - where the macro `__POPCNT__` is defined (for example, with the option `-mpopcnt`), with MSVC
    where the macro `__AVX__` is defined, with Clang, and on ARM64, the bits of each integer are
    counted by the function `std::popcount`;
  - with MSVC on x86 and x64 where the macro `__AVX__` is not defined, that is, without the option
    `/arch:AVX` or an option of a later instruction set, the presence of the instruction `popcnt` is
    checked once at the start of the program, rather than before counting each integer as
    the function `std::popcount` of the MSVC library does. Where the set takes at most eight
    integers, the bits of all its integers are counted with no loop, and otherwise in a loop over
    four integers at a time, so the instructions `popcnt` write to different registers. Where
    the instruction is missing, a software count moved to a separate function is called;
  - in the other configurations, for example with GCC on x86 where the macro `__POPCNT__` is not
    defined, and on the Cortex-M4, the bits are counted in software, byte by byte, with no call to
    the function `__popcountdi2` of the library libgcc. One pass sums the bytes of up to
    31 integers, since each byte then holds the count of its set bits, at most 8, and a sum of
    31 such counts, at most 248, still fits in a byte.
- **The member function `clear()`.** Where the macro `_MSC_VER` is defined, that is, with MSVC and
  with Clang for the MSVC target, an empty array is assigned to the integers, and elsewhere
  the array is filled with zeros by the member function `fill`. MSVC turns the assignment into
  vector stores, while with the member function `fill` the case `clear` at the width 256 takes
  9 times as long as with the assignment. With GCC, conversely, the case `clear` with the member
  function `fill` takes half the time it takes with the assignment of an empty array in the variant
  `baseline`, for example 0.45 ns against 0.90 ns with GCC 13.1 at the width 256. The exception is
  GCC 16.0.1 at the width 256, which turns both forms into vector stores. With Clang on Linux both
  forms take the same time.
- **Operators with a value.** Where the set takes several integers, the operators `|`, `&` and `^`
  with a value walk all the integers once and combine each integer with a mask that holds the bit of
  the value only in the integer of that value. The operator `-` with a value copies the set and
  clears the bit of the value, since MSVC does not inline the single-pass form into the calling code
  even with the attribute `__forceinline`.
- **The operator `&=` with a value.** The bit of the value is saved, the set is cleared, and the bit
  is written back, with no conditional branch.
- **The operators `-` and `-=` with a set.** The complement of the whole second set is built first,
  and then it is combined by AND with the first set. MSVC turns this form into vector code, while it
  turns only half of the single-pass form into vector code at the width 256. The operator `-` copies
  the set and calls the operator `-=`.
- **Backward walk.** In the search for the previous set bit the mask of the lower bits is built by
  one shift by a variable amount, `(2 << n) - 1`, rather than by two. The case `iterate_backward` is
  therefore faster than in the variant `baseline`, by 10-17% at the widths 8, 32 and 64 in every
  configuration, and by 13-23% at the width 256 in every configuration but GCC 13.1.

Compared with the variant `baseline` the calls in the variant `shipped` are faster, as the table
shows. The number in the table is the geometric mean of the ratio of the time in the variant
`shipped` to the time in the variant `baseline` over 136 cases, that is, over the 34 cases at each
of the four widths. A number below 1 means the calls in the variant `shipped` are faster than in
the variant `baseline`. The counts faster, equal and slower give the number of cases that run faster
in the variant `shipped` than in the variant `baseline`, in the same time, and slower, by the rule
of the section [Rounds and floor](#rounds-and-floor).

| Compiler | Mean | Faster | Equal | Slower |
|---|---|---|---|---|
| GCC 13.1 | 0.88 | 30 | 103 | 3 |
| Clang 22.1 | 0.93 | 25 | 108 | 3 |
| MSVC 19.44 | 0.74 | 78 | 44 | 14 |
| GCC 16.0.1, Linux | 0.90 | 29 | 102 | 5 |
| Clang 22.1, Linux | 0.93 | 25 | 110 | 1 |

A few cases run slower than in the variant `baseline`. With GCC 13.1 and GCC 16.0.1 at
the width 256 the cases `any_of_set` and `none_of_set` take 15-36% longer than in the variant
`baseline`, since GCC unrolls the batch of 16 calls into 247-259 instructions with no conditional
branch, while the loop of the variant `baseline` with an early exit takes 30-31 instructions.
The data of the batch do not change during the measurement, so the branches of that loop are always
predicted right, and the measurement does not show the cost of a misprediction. With Clang 22.1 on
both systems the case `all_of_set` at the width 8, and on Windows at the width 32 as well, takes
longer than in the variant `baseline` because of the vectorization of the batch, as in
the comparison with the variant `bitsets`. The other cases, including 14 with MSVC, come from code
placement and register allocation. For example, the operators `|`, `&` and `^` over sets run
the same instructions in the variants `shipped` and `baseline`, yet with MSVC the case
`union_of_sets` at the width 8 takes 39% longer in the variant `shipped` than in the variant
`baseline`. The case `iterate_backward` at the width 256 takes 17% longer with GCC 13.1 than in
the variant `baseline`, although the loop of the batch takes 81 instructions in both variants, and
23% less than in the variant `baseline` with GCC 16.0.1.

## Attributes

The attributes of inlining and of branch likelihood were measured on the final algorithms by
the same batched measurement. A program with an attribute was compared with the program without it
with GCC 13.1, Clang 22.1 and MSVC 19.44, over these variants:

- the macro `SCL_FORCE_INLINE` on every public member function;
- the macro `SCL_FORCE_INLINE` on the private helper functions that compute the ordinal of a value,
  test, set and search bits, and build the mask of a value;
- the macro `SCL_FORCE_INLINE` only on the search for bits during a walk, on building the mask of
  a value and on the operators with a value;
- the macro `SCL_UNLIKELY` on the check for a value out of range;
- the macro `SCL_COLD` on the function that rejects a value out of range.

No variant made the calls faster than without the attribute with any compiler by a difference that
recurred in every round and exceeded the null floor. None of these attributes is therefore applied.

The attribute `SCL_NOINLINE` is applied to the software bit count with MSVC, from the code
the compiler generates. Where the software count is inlined into the member function `size()`,
the body of a loop calling the member function `size()` contains the software count as well,
although on a processor with the instruction `popcnt` that count never runs. Moved to a separate
function, it does not grow the body of such a loop.

## Comparison with `std::bitset`

The table gives for each compiler the geometric mean of the ratio of the time in the variant
`shipped` to the time in the variant `bitsets` over 136 cases, that is, over the 34 cases at each of
the four widths. A number below 1 means the calls of the class template `scl::flags` are faster than
the calls of the class template `std::bitset`. The counts faster, equal and slower give the number
of cases that run faster in the variant `shipped` than in the variant `bitsets`, in the same time,
and slower, by the rule of the section [Rounds and floor](#rounds-and-floor).

| Compiler | Mean | Faster | Equal | Slower |
|---|---|---|---|---|
| GCC 13.1 | 0.65 | 71 | 60 | 5 |
| Clang 22.1 | 0.82 | 28 | 103 | 5 |
| MSVC 19.44 | 0.68 | 74 | 41 | 21 |
| GCC 16.0.1, Linux | 0.77 | 61 | 61 | 14 |
| Clang 22.1, Linux | 0.81 | 43 | 81 | 12 |

The calls of the class template `scl::flags` are faster than the calls of the class template
`std::bitset` by the widest margin in a walk over the set. The class template `std::bitset` has no
member function that searches for the next set bit, so a walk tests the bits one by one, and from
the width 32 on the cases `iterate` and `iterate_backward` take 3.5-45 times as long in the variant
`bitsets` as in the variant `shipped`. Besides, most member functions of the class template
`std::bitset` are `constexpr` only from C++23 on, while every operation of the class template
`scl::flags` can run at compile time from C++20 on.

The cases where a call of the class template `scl::flags` is slower than a call of the class
template `std::bitset` were examined in the code the compilers generate. In none of them does
the difference come from an algorithm of the class template `scl::flags`, and the cases fall into
three kinds.

### Layout of `std::bitset` in the library

In these cases GCC treats a set that is copied and then changed differently depending on
the integers that hold its bits. For the variant `shipped` the code GCC generates writes the copy to
memory and then changes the integer in memory, so it writes the integer twice. For the variant
`bitsets` the code GCC generates computes the result in a register and writes it once, since
the library libstdc++ clears the excess upper bits after the complement of a set, and on MinGW
an object of the type `std::bitset<64>` keeps its bits in two 32-bit integers, and the code
GCC generates combines them with one vector instruction.

| Compiler | Cases | Ratio of times |
|---|---|---|
| GCC 13.1 | `remove_set` at the width 8, `add_set`, `keep_set`, `toggle_set` and `remove_set` at the width 64 | 1.55-1.73 |
| GCC 16.0.1, Linux | `remove_set` at the widths 8 and 32 | 1.54-1.98 |

The case `iterate_backward` at the width 8 with Clang 22.1 on Linux, where it takes 1.13-1.15 times
as long as in the variant `bitsets`, belongs to the same kind. On Windows and on Linux
Clang 22.1 generates the same code for the variant `shipped`, and the times match, 5.02 and 5.03 ns.
The time of the variant `bitsets` differs, 4.45 ns with the library libstdc++ and 5.02 ns with
the MSVC library.

### Vectorization of the batch

In these cases the code the compiler generates runs several calls of the batch with one vector
instruction, or the compiler unrolls the batch differently than for the variant `shipped`. For
example, in the case `size` on Linux the code Clang generates counts the bits of two sets of
the variant `bitsets` with the same vector instructions, while it runs the batch of the variant
`shipped` in a loop over one set at a time. Objects of the types `std::bitset<8>` and
`std::bitset<32>` take 8 bytes in the library libstdc++ on Linux, while a set of the class template
`scl::flags` of the same width takes 4 bytes, and the code GCC 16.0.1 generates gathers 8-byte sets
of the batch into vector registers with fewer instructions than 4-byte ones. For example, in
the case `union_of_sets` at the width 32 the loop of the batch takes 56 instructions in the variant
`bitsets` and 72 in the variant `shipped`. Clang 22.1 generates the same code for the variant
`shipped` on Windows and on Linux, and the times match, for example 1.18 and 1.19 ns in the case
`size` at the width 8, while the time of the variant `bitsets` is shorter with the library
libstdc++, 0.64 ns, than with the MSVC library, 1.48 ns. In the case `equal` MSVC unrolls the batch
of the variant `bitsets` in full and folds the batch of the variant `shipped` into a loop, although
each call runs the same comparison instructions in both variants.

| Compiler | Cases | Ratio of times |
|---|---|---|
| Clang 22.1 | `all_of_set` at the widths 8 and 32 | 1.08-1.11 |
| MSVC 19.44 | `equal` at every width | 1.03-1.21 |
| GCC 16.0.1, Linux | `union_of_sets`, `intersection_of_sets`, `symmetric_difference_of_sets` and `difference_of_sets` at the widths 8 and 32 | 1.31-1.38 |
| Clang 22.1, Linux | `all_of_set`, `any_of_set`, `equal` and `size` at the widths 8 and 32 | 1.07-1.90 |

A program that calls a member function once, rather than in a batch of 16 independent calls, has no
vectorization of the batch, and runs only the instructions of one call. For example, in the case
`all_of_set` at the width 8 with Clang 22.1 on Linux the loop of the batch takes 93 instructions in
the variant `shipped` and 115 in the variant `bitsets`.

### Code placement and register allocation

In these cases the variants `shipped` and `bitsets` run the same instructions, or instructions that
differ only in the choice of registers and in one move, or the variant `shipped` runs fewer
instructions than the variant `bitsets`. For example, with MSVC in the cases `union_of_sets` at
the widths 8 and 64 and `intersection_of_sets` at the width 32 the loop of the batch matches
instruction for instruction in both variants. The time still differs, since the code lies at
different addresses, and, as the section [Rounds and floor](#rounds-and-floor) shows, with
MSVC the time differs between the variants `shipped` and `narrow_words` as well, which run the same
instructions.

| Compiler | Cases | Ratio of times |
|---|---|---|
| Clang 22.1 | `add_value`, `toggle_value` and `remove_value` at the width 256 | 1.10-1.14 |
| MSVC 19.44 | `add_value` at the widths 8 and 64, `keep_value` at the widths 8, 32 and 64, `remove_value` at the widths 8 and 32, `union_of_sets` at the widths 8 and 64, `construct` and `intersection_of_sets` at the width 32, `add_set`, `keep_set`, `symmetric_difference_of_sets`, `union_with_value` and `size` at the width 64, `size` at the width 256 | 1.03-1.41 |
| GCC 16.0.1, Linux | `union_with_value` at the width 8, `construct` and `symmetric_difference_with_value` at the width 32, `difference_of_sets` at the width 256 | 1.07-1.15 |
| Clang 22.1, Linux | `add_value`, `toggle_value` and `remove_value` at the width 256 | 1.09-1.22 |

## Choice of the integer width

The tables of this section give, for each width of the set and each compiler, how many times as long
the calls take under a given storage as under the chosen one. The number is the geometric mean of
the ratio of times over the 34 cases. For example, the number 2.00 means that the calls take twice
as long on average as under the chosen storage, and a number below 1 means that the calls are faster
than under the chosen storage. At the widths 8 and 32 the storage in 32-bit integers was chosen, and
at the widths 64 and 256 the storage in 64-bit integers, so the column of the chosen storage holds
1.00. The parentheses give how many cases run slower and how many faster under a given storage than
under the chosen one, by the rule of the section [Rounds and floor](#rounds-and-floor).

At the width 8:

| Compiler | Bytes | 32-bit integers | 64-bit integers | `std::bitset` |
|---|---|---|---|---|
| GCC 13.1 | 1.36 (19 / 0) | 1.00 | 1.03 (13 / 5) | 1.10 (8 / 1) |
| Clang 22.1 | 1.13 (16 / 4) | 1.00 | 1.05 (13 / 4) | 1.04 (6 / 1) |
| MSVC 19.44 | 0.99 (5 / 9) | 1.00 | 1.04 (7 / 5) | 1.23 (19 / 5) |
| GCC 16.0.1, Linux | 0.96 (7 / 13) | 1.00 | 1.07 (18 / 5) | 1.13 (19 / 6) |
| Clang 22.1, Linux | 1.13 (15 / 4) | 1.00 | 1.05 (11 / 4) | 1.08 (13 / 5) |

At the width 32:

| Compiler | Bytes | 32-bit integers | 64-bit integers | `std::bitset` |
|---|---|---|---|---|
| GCC 13.1 | 2.35 (29 / 3) | 1.00 | 1.03 (13 / 5) | 1.18 (8 / 0) |
| Clang 22.1 | 2.82 (28 / 3) | 1.00 | 1.05 (14 / 4) | 1.12 (5 / 1) |
| MSVC 19.44 | 2.35 (29 / 0) | 1.00 | 1.04 (9 / 3) | 1.30 (18 / 5) |
| GCC 16.0.1, Linux | 1.77 (29 / 4) | 1.00 | 1.07 (16 / 5) | 1.18 (19 / 7) |
| Clang 22.1, Linux | 2.79 (28 / 1) | 1.00 | 1.05 (12 / 4) | 1.16 (14 / 3) |

At the width 64:

| Compiler | Bytes | 32-bit integers | 64-bit integers | `std::bitset` |
|---|---|---|---|---|
| GCC 13.1 | 2.66 (30 / 2) | 1.41 (27 / 5) | 1.00 | 2.18 (30 / 4) |
| Clang 22.1 | 3.40 (29 / 2) | 1.94 (31 / 0) | 1.00 | 1.18 (5 / 0) |
| MSVC 19.44 | 3.10 (30 / 0) | 1.76 (25 / 0) | 1.00 | 1.33 (16 / 9) |
| GCC 16.0.1, Linux | 2.10 (29 / 0) | 1.39 (27 / 4) | 1.00 | 1.19 (7 / 0) |
| Clang 22.1, Linux | 3.34 (28 / 2) | 1.90 (30 / 0) | 1.00 | 1.17 (4 / 0) |

At the width 256:

| Compiler | Bytes | 32-bit integers | 64-bit integers | `std::bitset` |
|---|---|---|---|---|
| GCC 13.1 | 2.02 (30 / 1) | 1.36 (20 / 0) | 1.00 | 1.98 (25 / 0) |
| Clang 22.1 | 2.05 (23 / 4) | 1.23 (12 / 6) | 1.00 | 1.59 (12 / 3) |
| MSVC 19.44 | 2.92 (27 / 4) | 1.72 (20 / 1) | 1.00 | 2.24 (21 / 2) |
| GCC 16.0.1, Linux | 1.67 (21 / 0) | 1.33 (17 / 0) | 1.00 | 1.74 (18 / 1) |
| Clang 22.1, Linux | 1.97 (20 / 0) | 1.20 (11 / 2) | 1.00 | 1.57 (12 / 3) |

### Bytes

With bytes the calls take on average 1.8-2.8 times as long as under the chosen storage at
the width 32, 2.1-3.4 times as long at the width 64 and 1.7-2.9 times as long at the width 256. From
the width 32 on, 20 to 30 cases out of 34 run slower than under the chosen storage with each
compiler, since a scan of the set visits four times as many bytes as 32-bit integers, and eight
times as many as 64-bit ones. At the width 8, where the set takes one byte, the calls with bytes
take 13-36% longer on average than with 32-bit integers with GCC 13.1 and with Clang 22.1 on both
systems. With MSVC and GCC 16.0.1 at the width 8 the calls with bytes are 1-4% faster on average
than with 32-bit integers, 9 to 13 cases run faster and 5 to 7 slower. Since in three configurations
out of five the storage in bytes is markedly slower than the chosen storage at the width 8, and from
the width 32 on it is slower than the chosen storage everywhere, the bits are not kept in bytes.

### 32-bit integers at a width of at most 32

At the widths 8 and 32 the calls with 64-bit integers take 3-7% longer on average than with 32-bit
ones, with 7 to 18 cases running slower with each compiler and 3 to 5 faster. Besides, the size of
the set doubles to 8 bytes from 4, and on the Cortex-M4 the code of every case is larger than with
32-bit integers, as the section [Code size](#code-size) shows. At a width of at most 32 the bits are
therefore kept in one 32-bit integer.

### 64-bit integers at a width above 32

At the widths 64 and 256, on a platform where the type `std::size_t` has 64 bits, the calls with
32-bit integers take 1.2-1.9 times as long on average as with 64-bit ones. With each compiler 11 to
31 cases run slower than with 64-bit integers, and at most 6 faster. On a platform where the type
`std::size_t` has 64 bits the bits are therefore kept in 64-bit integers at a width above 32.

On a platform where the type `std::size_t` has 32 bits, the Cortex-M4 for example, a bitwise
operation on a 64-bit integer takes a pair of 32-bit instructions, and a search for the lowest set
bit takes a call to the function `__ctzdi2` of the library libgcc. On such a platform the bits of
a set of any width are therefore kept in 32-bit integers.

## Code size

The tables give how many bytes the functions of the file `flags_size.cpp` take in the section
`.text`. The code is built by the compiler `arm-none-eabi-g++` 13.2.1 for the Cortex-M4 with
the options `-Os` and `-mcpu=cortex-m4 -mthumb -ffunction-sections -fdata-sections`, without RTTI
and without exceptions. Each call runs in its own wrapper function. The size cases are listed in
the table, where the parameters `set` and `other` of the wrapper are sets of one type and
the parameter `value` is a value of the enumeration:

| Case | Call |
|---|---|
| `construct` | the constructor building a set of three values |
| `contains` | `set.contains(value)` |
| `all_of` | `set.all_of(other)` |
| `any` | `set.any()` |
| `size` | `set.size()` |
| `union` | `set \| other` |
| `add` | `set \|= value` |
| `iterate` | the sum of the values of the set `set` in a range-based `for` |

The functions a wrapper calls directly or through other functions are found from the output of
the command `objdump -dr`. The size of a case is the sum of the sizes of the wrapper and of those
functions, and the size of each function is taken from the output of the command `nm -S`. A helper
function is therefore counted together with the member function calling it. The functions
`__popcountsi2`, `__popcountdi2` and `__ctzdi2` of the library libgcc, and the functions `memset`
and `abort`, are not counted. On the Cortex-M4 the type `std::size_t` has 32 bits, so in the variant
`shipped` the bits are kept in 32-bit integers at every width, and in code size the variant
`shipped` matches the variant `narrow_words`.

### Width 8

| Case | `shipped` | `bytes` | `narrow_words` | `wide_words` | `bitsets` |
|---|---|---|---|---|---|
| `construct` | 80 | 78 | 80 | 112 | 110 |
| `contains` | 28 | 20 | 28 | 44 | 26 |
| `all_of` | 22 | 14 | 22 | 28 | 14 |
| `any` | 10 | 10 | 10 | 14 | 10 |
| `size` | 54 | 10 | 54 | 112 | 10 |
| `union` | 8 | 8 | 8 | 20 | 8 |
| `add` | 40 | 34 | 40 | 68 | 68 |
| `iterate` | 50 | 50 | 50 | 84 | 60 |

### Width 32

| Case | `shipped` | `bytes` | `narrow_words` | `wide_words` | `bitsets` |
|---|---|---|---|---|---|
| `construct` | 80 | 74 | 80 | 112 | 110 |
| `contains` | 28 | 26 | 28 | 44 | 26 |
| `all_of` | 22 | 38 | 22 | 28 | 14 |
| `any` | 10 | 22 | 10 | 14 | 10 |
| `size` | 54 | 28 | 54 | 112 | 10 |
| `union` | 8 | 72 | 8 | 20 | 8 |
| `add` | 40 | 34 | 40 | 68 | 68 |
| `iterate` | 50 | 90 | 50 | 84 | 60 |

### Width 256

| Case | `shipped` | `bytes` | `narrow_words` | `wide_words` | `bitsets` |
|---|---|---|---|---|---|
| `construct` | 86 | 80 | 86 | 114 | 128 |
| `contains` | 36 | 26 | 36 | 54 | 40 |
| `all_of` | 44 | 38 | 44 | 56 | 74 |
| `any` | 38 | 26 | 38 | 40 | 22 |
| `size` | 74 | 30 | 74 | 138 | 28 |
| `union` | 44 | 48 | 44 | 62 | 68 |
| `add` | 40 | 34 | 40 | 68 | 80 |
| `iterate` | 98 | 94 | 98 | 130 | 84 |

In the variant `wide_words` the code of every case is 2-64 bytes larger than in the variant
`shipped`, and a call to the function `__ctzdi2` of the library libgcc takes the place of the few
instructions that search for the lowest set bit. In the variant `bytes` the code of the case `size`
is smaller than in the variant `shipped`, since it counts the bits of each byte by a call to
the function `__popcountsi2`, whose size is not counted. The code of the other cases at
the widths 8 and 256 differs from the code of the variant `shipped` by at most 12 bytes, and at
the width 32 the code of the cases `all_of`, `any`, `union` and `iterate` is 12-64 bytes larger than
in the variant `shipped`, since a loop handles four bytes in place of one 32-bit integer.

In the variant `bitsets` the code of the cases `construct` and `add` is 28-42 bytes larger at every
width than in the variant `shipped`. The code of the case `size` is smaller in the variant `bitsets`
than in the variant `shipped`, since it calls the function `__popcountsi2`, whose size is not
counted, while in the variant `shipped` the bits are counted by the code of the class template
itself, byte by byte, as described in the section [Algorithms](#algorithms). At the widths 8 and
32 the code of the cases `contains` and `all_of` in the variant `shipped` is 2-8 bytes larger than
in the variant `bitsets`, since GCC with the option `-Os` does not inline the member function into
the function of the case, and the call of the member function takes 8 bytes, while the member
function itself is no longer than the code of the variant `bitsets`. At the width 256 the code of
these cases is 4-30 bytes smaller in the variant `shipped` than in the variant `bitsets`. The time
of the calls on the Cortex-M4 was not measured.

---

Previous: [Set of enumeration values](flags.md) | [Back to the group](index.md) |
[Back to the main page](../Main.md)
