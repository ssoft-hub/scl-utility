# Hash Benchmarks

- Suite: `benchmark/hash/`
- Configure: `cmake --preset <preset> -DSCL_BUILD_BENCHMARKS=ON`
- Timing target: `utility_hash_gbench`
- Size target: `utility_hash_size`

## Scope

The time of one call of each hash function of the group, and of the construction of an object of
the class template `scl::hash::key<>`, is given on this page for inputs of several lengths, together
with how that time compares with other implementations of the same algorithms. The size of the code
built for the Cortex-M4 processor was measured for each implementation as well.

The implementation of each function was chosen by comparing the variants:

- In the function `siphash` each block of eight bytes is read by one copy, and the last bytes of the
  input, one to seven of them, by one, two or three reads, depending on the length. In version 0.1.4
  the input was read one byte at a time, and from 8 bytes on a call of that version takes 1.2-2.5
  times as long. Every other variant that is faster at some lengths is slower at others. The
  exception is the variant `copy_switch`, which is 7% faster at 3 bytes with MSVC, a difference
  smaller than the largest effect of code placement with MSVC, up to 28%.
- In the function `sdbm` four bytes are taken at each step, as is allowed by the property of the
  SDBM step described in the section [Variants](#variants), and the form of the loop depends on the
  compiler. From 32 bytes on a call of the function of version 0.1.4 takes 1.6-3.8 times as long. No
  other form, those with vector registers among them, is faster at every length with any compiler,
  so none is applied.
- A call of the functions `fnv1a`, `djb2` and `jenkins_one_at_a_time` takes as long with every form
  of the loop from 255 bytes on, since the time of a call is set by the chain of dependencies of the
  step. On shorter inputs the form of the loop depends on the compiler and on the function. With GCC
  for all three functions and with MSVC for the functions `fnv1a` and `djb2` groups of four bytes
  are faster than a loop over one byte at a time, by up to 1.43 times at the lengths from 6 to 64
  bytes. With MSVC the range-based `for` statement is kept for the function `jenkins_one_at_a_time`,
  and with Clang the form for the functions `fnv1a` and `djb2` depends on whether the macro
  `_MSC_VER` is defined.
- The macro `SCL_FORCE_INLINE` is applied to the round function of SipHash-2-4 alone. Without it
  that function is not inlined by GCC 13.1, and a call of the function `siphash` takes 3.5-4.4 times
  as long. How to reduce the size of the code at the cost of time is described in the section
  [Attributes](#attributes).

## Method

### Variants

A variant is one implementation of a hash function. Every variant returns the same value as the
function of the group for every input, and this is checked before a variant is timed. A variant that
returns another value for one input of the batch is not timed and is reported as an error. The
variants of one function over one kind of range are built into one program.

| Variant | Implementation |
|---|---|
| `shipped` | the function of the group as shipped |
| `released` | the algorithm of version 0.1.4, in which one byte at a time is read |
| `range` | a range-based `for` statement over the bytes of the input |
| `pointer` | a loop over the pointer and the length of the input, one byte at each iteration |
| `unrolled` | the same loop, four bytes at each iteration and one byte at a time for the rest |

The variants of the function `siphash` differ in how a block of eight bytes is read and how the last
bytes of the input are taken:

| Variant | Block of eight bytes | Last bytes of the input |
|---|---|---|
| `shipped` | copied by the function `std::memcpy` | from an input of at least eight bytes whose length is not a multiple of eight, the last eight bytes read at once and shifted, from four to seven bytes, two reads of four bytes that overlap, and from one to three bytes, the first, the middle and the last byte |
| `shifts` | assembled from eight bytes by shifts | one byte at a time in a loop |
| `copy` | copied by the function `std::memcpy` | one byte at a time in a loop |
| `shifts_switch`, `copy_switch` | as in the variants `shifts` and `copy` | one byte at a time in a `switch` statement, as in the reference implementation of SipHash |
| `overlap` | copied by the function `std::memcpy` | from an input of at least eight bytes, as in the variant `shipped`; from a shorter input, one byte at a time in a loop |
| `gathered` | gathered in an inner loop of at most eight iterations and compressed after it | in the same inner loop |
| `released` | gathered in one loop over all the bytes, with a test of whether the block is full after each byte | in the same loop |

The SDBM step `h = byte + (h << 6) + (h << 16) - h` equals `h * 65599 + byte` modulo 2^64, so the
step is linear in `h`, and after a group of `K` bytes the value `h` becomes `h * 65599^K` plus a sum
that does not depend on `h`. This property is used differently in the variants of the function
`sdbm`:

| Variant | Implementation |
|---|---|
| `shipped` | groups of four bytes, `h = h * 65599^4 + sum`, where the sum is that of the four bytes multiplied by the powers 65599^3 to 65599^0, and the loop depends on the compiler, as described in the section [SDBM](#sdbm-1) |
| `tail_switch` | groups of four bytes first, then the last one to three bytes folded in one step in a `switch` statement |
| `head` | the first one to three bytes one byte at a time, then groups of four bytes up to the end of the input |
| `short` | one byte at a time below eight bytes, groups of four bytes from eight bytes on |
| `powers4`, `powers8` | groups of four or eight bytes, the sum written as a fold over the bytes of a group |
| `blocks4`, `blocks8`, `blocks16`, `blocks32` | groups of 4, 8, 16 or 32 bytes, the sum computed as the dot product of the bytes with a table of the powers, so it may be computed in vector registers |
| `split8`, `split16`, `split32` | the same groups, each power split into its lower and upper 32-bit halves, so every product is that of two 32-bit integers with a 64-bit result, which is multiplied in vector registers by the SSE2 instruction `pmuludq` |
| `gathered` | groups of four bytes over any range, the sum of a group computed by Horner's scheme in a loop and the power of the multiplier taken from a table by the count of bytes read |

The steps of the functions `fnv1a`, `djb2` and `jenkins_one_at_a_time` are not linear in `h`, since
in each of them `h` is combined with a byte by the operation XOR or shifted right. So no sum that
does not depend on `h` can be formed for a group of bytes, and the input cannot be split into
independent parts. Their variants differ only in how the bytes are taken in the loop:

| Variant | Implementation |
|---|---|
| `head` | the first one to three bytes one byte at a time, then four bytes at each iteration while the position is below the length |
| `head_le` | the same, while at least four bytes remain |

### Inputs

Each case is run on inputs of 3, 6, 8, 15, 32, 64, 255 and 1024 bytes. Among the lengths are an
input shorter than one block of four or eight bytes, exactly one block, a block with a tail and a
long input. The bytes of the inputs are drawn by a linear congruential generator whose seed depends
only on the length, so the bytes are the same for every variant.

In a case named `byte_view_<variant>` a string of the type `std::u16string` is passed to the
function through the view `scl::hash::byte_view`, so the input is a range that is not contiguous.
Its length is given in elements of two bytes, so 2048 bytes are read in a case of the length 1024.
The functions `siphash`, `sdbm` and `fnv1a` are measured over the view `scl::hash::byte_view`, since
in the first two such a range is read by an algorithm of their own, and the function `fnv1a` is
measured as a representative of the functions in which it is read one byte at a time. The variants
of the function `sdbm` over the view are these:

| Variant | Implementation |
|---|---|
| `byte_view_shipped` | the function `sdbm` as shipped, with the four steps of a group written out, each followed by its test of the end of the range |
| `byte_view_steps` | the same algorithm written in the benchmark, in which the position is compared with the end by the operator `==` |
| `byte_view_gathered` | groups of four bytes, the sum of a group computed in an inner loop and the power of the multiplier taken from a table by the count of bytes read |

In the case `key` an object of the type `scl::hash::key<>` is constructed from a string, and the
function `siphash` is called under the key `siphash_default_key`.

### Batch of calls

A call on a short input lasts a few nanoseconds, so a batch of 8 calls on 8 different inputs of one
length is run at each iteration of the timing loop. The function `benchmark::DoNotOptimize` is
called before the batch and after it, so the calls of the batch are not discarded by the compiler,
and the cost of the calls of that function and of the loop itself is shared by the 8 calls of the
batch. The time of one call is the time of an iteration divided by 8.

The calls of a batch do not depend on each other, so the processor may run several of them at once.
The time of one call in a batch is therefore the time per call at which calls are completed, and a
single call whose result the program waits for may take longer.

### Code of the variants

The code of each variant was compared with the code of the shipped function with each compiler of
the measurements, on Windows and on Linux. Functions of the form `std::uint64_t f(std::string_view)`
in which the shipped function or a variant is called were compiled by each compiler with the same
options into assembly, and the bodies of the functions were compared line by line. A variant whose
code matches the code of the shipped function differs from it only in its placement in the program:

| Compiler | `fnv1a` | `djb2` | `jenkins_one_at_a_time` |
|---|---|---|---|
| GCC 13.1 | `head_le` | `head_le` | `head_le` |
| Clang 22.1 | `range`, but for the order of the blocks and the allocation of registers | `pointer` | `range` |
| MSVC 19.44 | `head_le` | `head_le` | `range` |
| GCC 16.0.1, Linux | `head_le` | `head_le` | `head_le` |
| Clang 22.1, Linux | `head` | `head` | `range` |

On Linux every variant of the table takes as long as the variant `shipped` at each length, so the
tables of Linux give the ratios to the variant `shipped` itself.

A difference in time between the variant `shipped` and a variant in which the same instructions are
run comes from the placement of the code, as described below. In the batch of calls the function is
inlined into the timing loop, and there the code of a variant of the table may differ slightly from
the code of the variant `shipped`, as shown below for MSVC.

### Rounds and floor

The program built by each compiler is measured in four rounds run one after another, and in each
round it is run twice. The variants of one function over one kind of range are built into one
program and measured in one process, so the machine heating up during the measurement affects every
variant alike.

The times of two runs of one program differ only by noise. The relative difference in time between
the two runs of a round is the null channel, and the null floor of a program built by a compiler is
the 90th percentile of the null channel over all the cases of that program and all its rounds. A
variant counts as faster or slower than the variant `shipped` only where its time differs in the
same direction in all four rounds, and by more than the null floor. Otherwise the times of the two
variants count as equal.

The cases are measured in four programs, each of them a run of the target `utility_hash_gbench`
whose cases are selected by the flag `--benchmark_filter`. The cases of the function `siphash`,
those over the view `scl::hash::byte_view` among them, and the case of the type `scl::hash::key<>`
are built into one program, the cases of the function `sdbm` over a contiguous range into another,
its cases over the view `scl::hash::byte_view` into a third, and the cases of the functions `fnv1a`,
`djb2` and `jenkins_one_at_a_time`, the case of the function `fnv1a` over the view among them, into
a fourth. Each program is built from the final code of its functions, and the null floor is computed
for each program and each compiler:

| Compiler | Program | Median of the null channel | Null floor (90th percentile) | Largest value of the null channel |
|---|---|---|---|---|
| GCC 13.1 | `siphash`, `key` | -0.32% | 4.37% | 12.73% |
| GCC 13.1 | `sdbm` | +0.07% | 3.22% | 9.57% |
| GCC 13.1 | `sdbm` over `byte_view` | -0.52% | 4.95% | 11.22% |
| GCC 13.1 | `fnv1a`, `djb2`, `jenkins_one_at_a_time` | -0.25% | 4.36% | 18.79% |
| Clang 22.1 | `siphash`, `key` | +0.06% | 5.30% | 15.03% |
| Clang 22.1 | `sdbm` | 0.00% | 3.28% | 10.77% |
| Clang 22.1 | `sdbm` over `byte_view` | -0.74% | 5.87% | 16.48% |
| Clang 22.1 | `fnv1a`, `djb2`, `jenkins_one_at_a_time` | -0.15% | 2.48% | 18.73% |
| MSVC 19.44 | `siphash`, `key` | +0.06% | 4.47% | 10.45% |
| MSVC 19.44 | `sdbm` | +0.23% | 3.25% | 7.24% |
| MSVC 19.44 | `sdbm` over `byte_view` | -0.58% | 4.89% | 10.94% |
| MSVC 19.44 | `fnv1a`, `djb2`, `jenkins_one_at_a_time` | -0.04% | 1.94% | 8.81% |
| GCC 16.0.1, Linux | `siphash`, `key` | +0.14% | 4.06% | 11.25% |
| GCC 16.0.1, Linux | `sdbm` | -0.10% | 4.20% | 11.06% |
| GCC 16.0.1, Linux | `sdbm` over `byte_view` | -0.21% | 5.16% | 13.31% |
| GCC 16.0.1, Linux | `fnv1a`, `djb2`, `jenkins_one_at_a_time` | +0.43% | 3.20% | 8.61% |
| Clang 22.1, Linux | `siphash`, `key` | +0.86% | 3.94% | 9.05% |
| Clang 22.1, Linux | `sdbm` | +0.03% | 3.54% | 10.78% |
| Clang 22.1, Linux | `sdbm` over `byte_view` | +0.27% | 4.19% | 8.76% |
| Clang 22.1, Linux | `fnv1a`, `djb2`, `jenkins_one_at_a_time` | +0.11% | 2.93% | 8.05% |

In both runs of a round the same program is executed, so the code of each variant lies at the same
addresses in both runs, and the effect of code placement is not included in the null channel. That
effect shows on the variants in which the same instructions are run as in the variant `shipped`:

- With MSVC the code of the variant `tail_switch` of the function `sdbm` matches the code of the
  variant `shipped` instruction for instruction, and the variant is still faster by 8-28% at the
  lengths from 3 to 32 bytes.
- With GCC 13.1 the code of the variant `byte_view_steps` of the function `sdbm` matches the code of
  the variant `byte_view_shipped`, and the variant is still slower by 1.13-1.33 times from 32
  elements on.
- With MSVC the code of the variants `shipped` and `head_le` of the functions `fnv1a` and `djb2` in
  the batch of calls differs only in the place of one load, and the variant `head_le` is still
  faster by 6-21% at the lengths from 6 to 32 bytes.

A difference of this size may therefore come from the placement of the code rather than from the
instructions. A decision rests on the comparison with a variant in which the same instructions are
run as in the variant `shipped`.

### Settings

Each case is run in 10 repetitions of at least 0.05 seconds each, and the value of the case is the
median of the repetitions. Even within 0.05 seconds the batch of calls on the longest inputs is
repeated several thousand times.

On Windows the process is bound to one logical processor and run at high priority, and the load of
the other processes is recorded during each run. A run during which the other processes loaded the
machine is repeated, at most three times. On Linux, run in WSL 2 on the same machine, the process is
bound to one logical processor by the command `taskset` and run at normal priority. The machine has
an Intel Core i7-10875H processor.

| System | Compiler | Library | Compiler options |
|---|---|---|---|
| Windows | GCC 13.1 (MinGW) | libstdc++ | `-O3`, `-std=gnu++20` |
| Windows | Clang 22.1 | MSVC | `-O3`, `-std=gnu++20` |
| Windows | MSVC 19.44 | MSVC | `/O2 /Ob2`, `/std:c++20` |
| Linux | GCC 16.0.1 | libstdc++ | `-O3`, `-std=gnu++20` |
| Linux | Clang 22.1 | libstdc++ | `-O3`, `-std=gnu++20` |

## Cost per call

The median time of one call in the variant `shipped` is given in the tables, in nanoseconds.

### `siphash`

| Length, bytes | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 8.6 | 9.6 | 13.4 | 8.9 | 10.1 |
| 6 | 7.9 | 9.0 | 13.1 | 8.3 | 9.1 |
| 8 | 10.1 | 11.0 | 14.2 | 10.7 | 11.4 |
| 15 | 10.3 | 11.1 | 14.6 | 11.1 | 11.4 |
| 32 | 18.6 | 19.8 | 22.8 | 19.5 | 20.2 |
| 64 | 29.8 | 31.3 | 33.8 | 31.5 | 32.9 |
| 255 | 97.2 | 99.7 | 102 | 103 | 104 |
| 1024 | 384 | 375 | 374 | 393 | 398 |

### `key`

| Length, bytes | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 8.6 | 9.7 | 13.2 | 8.9 | 10.0 |
| 6 | 8.0 | 9.1 | 12.8 | 8.3 | 9.0 |
| 8 | 10.1 | 11.0 | 13.9 | 10.7 | 11.4 |
| 15 | 10.5 | 11.1 | 14.4 | 11.0 | 11.5 |
| 32 | 18.5 | 19.7 | 22.6 | 19.5 | 20.3 |
| 64 | 30.0 | 31.6 | 33.7 | 31.1 | 32.4 |
| 255 | 97.5 | 101 | 101 | 103 | 106 |
| 1024 | 378 | 383 | 371 | 393 | 397 |

### `sdbm`

| Length, bytes | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 1.2 | 1.8 | 2.3 | 1.2 | 1.0 |
| 6 | 2.1 | 2.4 | 3.4 | 2.0 | 1.6 |
| 8 | 2.6 | 2.7 | 4.0 | 2.7 | 2.2 |
| 15 | 3.8 | 4.4 | 5.8 | 4.0 | 3.7 |
| 32 | 8.0 | 8.4 | 9.5 | 8.6 | 8.2 |
| 64 | 15.7 | 17.8 | 17.4 | 17.4 | 17.5 |
| 255 | 64.0 | 88.4 | 66.1 | 67.6 | 86.0 |
| 1024 | 235 | 342 | 239 | 252 | 366 |

### `fnv1a`

| Length, bytes | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 1.5 | 2.1 | 2.9 | 1.4 | 1.1 |
| 6 | 2.3 | 3.1 | 3.3 | 2.3 | 1.8 |
| 8 | 2.8 | 2.3 | 4.1 | 2.8 | 2.4 |
| 15 | 5.4 | 5.7 | 7.5 | 5.5 | 5.1 |
| 32 | 14.1 | 13.5 | 17.4 | 14.2 | 13.5 |
| 64 | 37.2 | 36.8 | 39.6 | 37.5 | 36.1 |
| 255 | 208 | 207 | 211 | 212 | 211 |
| 1024 | 888 | 895 | 889 | 901 | 903 |

### `djb2`

| Length, bytes | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 1.4 | 2.1 | 3.5 | 1.4 | 1.4 |
| 6 | 2.7 | 3.1 | 3.5 | 2.7 | 2.2 |
| 8 | 3.4 | 3.3 | 4.2 | 3.4 | 2.9 |
| 15 | 5.6 | 5.9 | 7.4 | 5.6 | 5.3 |
| 32 | 15.2 | 14.6 | 17.6 | 14.9 | 14.4 |
| 64 | 36.4 | 35.3 | 39.3 | 36.7 | 35.5 |
| 255 | 168 | 164 | 209 | 167 | 166 |
| 1024 | 696 | 678 | 891 | 685 | 684 |

### `jenkins_one_at_a_time`

| Length, bytes | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 2.5 | 2.9 | 2.5 | 2.5 | 2.7 |
| 6 | 4.2 | 4.4 | 4.3 | 4.2 | 4.3 |
| 8 | 5.9 | 5.5 | 5.7 | 6.0 | 5.5 |
| 15 | 11.2 | 11.1 | 11.8 | 11.4 | 11.3 |
| 32 | 30.2 | 30.2 | 31.5 | 30.6 | 29.9 |
| 64 | 66.9 | 65.2 | 76.0 | 67.3 | 66.2 |
| 255 | 282 | 277 | 332 | 285 | 281 |
| 1024 | 1143 | 1134 | 1351 | 1156 | 1150 |

### `siphash` over `byte_view`

| Length, elements | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 10.9 | 9.1 | 16.9 | 11.4 | 9.5 |
| 6 | 14.4 | 12.6 | 24.4 | 15.1 | 13.0 |
| 8 | 17.8 | 15.8 | 29.8 | 18.8 | 16.4 |
| 15 | 23.4 | 19.1 | 44.9 | 24.1 | 20.0 |
| 32 | 43.7 | 35.9 | 92.5 | 45.6 | 37.4 |
| 64 | 79.3 | 62.8 | 166 | 82.5 | 65.9 |
| 255 | 283 | 224 | 623 | 297 | 235 |
| 1024 | 1140 | 879 | 2464 | 1168 | 914 |

### `sdbm` over `byte_view`

| Length, elements | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 2.6 | 3.2 | 5.6 | 2.5 | 2.3 |
| 6 | 4.3 | 5.2 | 9.5 | 4.0 | 4.0 |
| 8 | 5.4 | 7.1 | 11.9 | 5.0 | 5.2 |
| 15 | 9.7 | 10.7 | 20.4 | 8.9 | 8.8 |
| 32 | 20.5 | 21.9 | 44.3 | 18.7 | 18.3 |
| 64 | 44.9 | 47.1 | 88.8 | 41.5 | 39.6 |
| 255 | 160 | 171 | 344 | 153 | 147 |
| 1024 | 623 | 663 | 1340 | 591 | 591 |

### `fnv1a` over `byte_view`

| Length, elements | GCC 13.1 | Clang 22.1 | MSVC 19.44 | GCC 16.0.1, Linux | Clang 22.1, Linux |
|---|---|---|---|---|---|
| 3 | 3.7 | 5.2 | 6.1 | 2.8 | 4.4 |
| 6 | 6.8 | 9.0 | 12.3 | 5.0 | 8.3 |
| 8 | 9.1 | 11.4 | 16.2 | 7.0 | 10.8 |
| 15 | 19.7 | 20.8 | 31.0 | 15.5 | 20.4 |
| 32 | 48.0 | 48.4 | 54.2 | 39.6 | 52.8 |
| 64 | 106 | 110 | 110 | 98.4 | 109 |
| 255 | 455 | 450 | 449 | 440 | 447 |
| 1024 | 1839 | 1814 | 1813 | 1826 | 1833 |

Each function is timed in the program built from its final code, as described in the section [Rounds
and floor](#rounds-and-floor). The times of two functions measured in different programs may
therefore differ by the effect of code placement as well.

## Algorithms

The ratio of the time of every variant to the time of the variant `shipped` at every length is given
for each function and each configuration in the section [Comparison of the
variants](#comparison-of-the-variants). The decisions below rest on those tables.

### SipHash-2-4

- **Reading a block.** A block of eight bytes is copied by the function `std::memcpy`, and the copy
  is turned into one load by every compiler. With Clang the assembly of a block from eight bytes by
  shifts is turned into one load as well, while the variants `shifts` and `shifts_switch` with GCC
  and MSVC and the variant `gathered` with every compiler, in which a block is assembled from bytes,
  take 1.2-2.6 times as long from 8 bytes on.
- **The last bytes.** From an input of at least eight bytes whose length is not a multiple of eight
  the last eight bytes are read at once and shifted, so the bytes already hashed are dropped, and
  from an input shorter than eight bytes, four to seven bytes are read by two reads of four bytes
  that overlap, and of one to three bytes the first, the middle and the last byte are taken. Where
  the last bytes are taken in a loop or in a `switch` statement, as in the variants `copy` and
  `copy_switch`, a call takes up to 1.4 times as long at 6 or 15 bytes, where six or seven bytes
  remain. In the variant `overlap` only an input shorter than eight bytes is taken one byte at a
  time, so its time equals that of the variant `shipped` at 15 bytes, and its call takes 1.09-1.26
  times as long at 6 bytes.
- **Inputs of three bytes.** With MSVC the variants `shifts_switch`, `gathered` and `released` are
  9-17% faster at 3 bytes, and with Clang 22.1 on Linux the variants `overlap` and `gathered` are
  7-8% faster. Each of them is slower at other lengths, by up to 2.6 times. With MSVC the variant
  `copy_switch` is 7% faster at 3 bytes and as fast at the other lengths, a difference smaller than
  the largest effect of code placement with MSVC, up to 28%, shown in the section [Rounds and
  floor](#rounds-and-floor). The variant `shipped` is therefore kept.
- **A range that is not contiguous.** A block of eight bytes is gathered in an inner loop of at most
  eight iterations and compressed after it. The variant `byte_view_released`, in which all the bytes
  are taken in one loop and whether the block is full is tested after each byte, takes 1.2-2.7 times
  as long with GCC and Clang. With MSVC it is 5-10% faster at 3 and 6 elements and 5-11% slower from
  32 elements on. Both differences with MSVC are smaller than the largest effect of code placement
  with MSVC, so the same algorithm as with the other compilers is kept with MSVC.

The construction of an object of the type `scl::hash::key<>` takes as long as a call of the function
`siphash` at every length with every compiler.

### SDBM

The bytes of a contiguous range are taken four at each step, `h = h * 65599^4 + sum`, and the form
of the loop depends on the compiler:

| Compiler | Form of the loop |
|---|---|
| GCC | the first one to three bytes one byte at a time, then groups of four bytes while four more bytes remain |
| Clang | the first one to three bytes one byte at a time, then groups of four bytes while the position is less than the length |
| MSVC | groups of four bytes while four more bytes remain, then the last one to three bytes in one step in a `switch` statement |

With Clang the same algorithm is run in the variant `head` as in the variant `shipped`, and their
times are equal at every length. With MSVC the same instructions are run in the variant
`tail_switch` as in the variant `shipped`, so the other forms are compared with the variant
`tail_switch`, as explained in the section [Rounds and floor](#rounds-and-floor). The differences of
the other forms of the loop from the chosen one are given in the table:

| Compiler | Other forms of the loop compared with the chosen one |
|---|---|
| GCC 13.1 | the variant `head` is 5-7% faster at 3 and 6 bytes and from 32 to 255 bytes, but 15% slower at 8 bytes; the variant `tail_switch` is slower by 1.5 times at 3 bytes and 7% slower at 8 bytes; the variant `powers8` is 6-9% faster at 8, 32 and 64 bytes and slower by 1.4-1.9 times at 3, 6 and 15 bytes; the variant `powers4` is 5% faster at 32 bytes and slower by 1.12-1.4 times at 3, 6 and 15 bytes |
| GCC 16.0.1, Linux | the variant `head` is 7% faster at 3 bytes and slower by 1.07-1.64 times from 6 to 32 bytes; the variant `tail_switch` is slower by 1.1-1.3 times up to 15 bytes and 5-7% faster at 64 and 255 bytes; the variant `powers8` is 7-10% faster at 32 and 64 bytes and slower by 1.06-1.8 times at 3, 6, 8 and 15 bytes; the variant `powers4` is 7-8% faster at 32 and 64 bytes and the variant `short` 8% faster at 64 bytes, but both are slower by up to 1.7 times up to 15 bytes |
| Clang 22.1 | the variant `tail_switch` is 6% faster at 3 bytes and slower by 1.06-1.16 times from 8 to 64 bytes; the variant `powers8` is 6-8% faster at 255 and 1024 bytes and slower by 1.1-1.3 times up to 64 bytes; the variant `gathered` is 23% faster at 3 bytes and slower by 1.11-1.38 times from 8 bytes on; the variant `pointer` is 10% faster at 8 bytes and slower by 1.08-2.63 times at the other lengths but 6 bytes |
| Clang 22.1, Linux | the variant `tail_switch` is slower by 1.2-1.7 times up to 15 bytes and 6-18% faster from 64 bytes on; the variants `short`, `powers4` and `blocks4` are 11-18% faster from 64 bytes on and the variant `powers8` by 1.12-1.47 times, but all of them are slower by 1.2-2.8 times up to 15 bytes |
| MSVC 19.44 | the variant `head` is 5-9% faster from 8 to 32 bytes and slower by 1.8 times at 3 bytes; the variant `powers4` is 11% faster at 8 bytes and slower by 1.07-1.4 times at 3 and 6 bytes; the variant `powers8` is 10-13% faster at 8, 32 and 64 bytes and slower by 1.3-1.8 times at 3, 6 and 15 bytes |

No other form is faster at every length with any compiler, so the form of each compiler is kept.

- **Vector registers.** In the variants `blocks4`-`blocks32` and `split8`-`split32` the sum of a
  group may be computed in vector registers. With Clang 22.1 on Windows the variants `blocks16` and
  `blocks32` are faster by up to 1.3 times at 255 and 1024 bytes, and on Linux the variants
  `blocks8` and `blocks16` are faster by up to 1.5 times at 1024 bytes. Up to 15 bytes these
  variants are slower with Clang, by up to 2.7 times. With GCC the variants `blocks4`, `blocks8` and
  `blocks16` are 5-11% faster from 32 to 255 bytes and slower up to 15 bytes, by up to 2.2 times,
  and the variant `blocks32` is slower at every length. With MSVC all these variants are slower than
  the variant `tail_switch` at every length. The variants `split8`-`split32` are faster at no length
  with any compiler. None of these variants is faster at every length, so none of them is used.
- **Version 0.1.4.** In the variant `released` one byte is taken at each step, and from 32 bytes on
  its call takes 1.6-3.8 times as long. It is faster only with Clang 22.1 on Windows, by 18% at 8
  bytes.
- **A range that is not contiguous.** The four steps of a group are written out, each followed by
  its test of the end of the range. The variant `byte_view_gathered`, in which a group is summed in
  an inner loop, takes 1.3-1.8 times as long with MSVC. With GCC and Clang its time equals that of
  the variant `byte_view_shipped` except at 8 elements with Clang 22.1 on Windows and at 3 elements
  with GCC 16.0.1. There it is 7-9% faster, and the variant `byte_view_steps`, in which the
  algorithm of the variant `byte_view_shipped` is run, is 7-11% faster, so this difference comes
  from the placement of the code.

### FNV-1a, djb2a and Jenkins one-at-a-time

The step of these functions depends on the result of the previous step, so on long inputs the time
of a call is set by the chain of dependencies of the step, and from 255 bytes on every form of the
loop takes as long. Only the count of jumps and of tests of the length depends on the form of the
loop, and it shows on short inputs. The bytes of a contiguous range are taken as follows:

| Compiler | `fnv1a` | `djb2` | `jenkins_one_at_a_time` |
|---|---|---|---|
| GCC | groups, while at least four bytes remain | groups, while at least four bytes remain | groups, while at least four bytes remain |
| Clang targeting MSVC | a range-based `for` statement | a loop over the pointer and the length | a range-based `for` statement |
| Clang with another target | groups, while the position is below the length | groups, while the position is below the length | a range-based `for` statement |
| MSVC | groups, while at least four bytes remain | groups, while at least four bytes remain | a range-based `for` statement |

Groups here are the first one to three bytes taken one byte at a time and the other bytes taken four
at each iteration. Each form was compared with the variant whose code matches the code of the
shipped function, as described in the section [Code of the variants](#code-of-the-variants):

- **GCC.** With GCC 13.1 and GCC 16.0.1 the loops over one byte at a time, the variants `range` and
  `pointer`, take up to 1.43 times as long as the groups up to 64 bytes and are faster at no length.
  The loop of groups with a test of the position, the variant `head`, is 7-9% faster with GCC 13.1
  at 6 and 8 bytes for the functions `fnv1a` and `djb2`, and 5-19% slower with GCC 16.0.1 at the
  lengths from 6 to 32 bytes, so the remaining length is tested in the loop of groups.
- **Clang with another target.** With Clang 22.1 on Linux the loops over one byte at a time take
  1.37-1.75 times as long as the groups at 3 and 6 bytes for the functions `fnv1a` and `djb2`. For
  the function `jenkins_one_at_a_time` the groups, the variants `head` and `head_le`, are 12-16%
  slower than the range-based `for` statement at 8 bytes, and the variant `head_le` is faster only
  at 3 bytes, by 6%.
- **Clang targeting MSVC.** With Clang 22.1 on Windows the groups for the function `fnv1a` are
  10-13% faster than the range-based `for` statement at 6 bytes, and the variant `head` 5% faster at
  3 bytes, but take up to 1.42 times as long at the lengths from 8 to 64 bytes. The loop over the
  pointer and the length, the variant `pointer`, is 16% faster than the range-based `for` statement
  at 6 bytes and 3% faster at 15 bytes, but 6-8% slower at 3 and 8 bytes. For the function `djb2`
  the range-based `for` statement is 9-27% slower than the loop over the pointer and the length at 3
  and 6 bytes and 4% faster at 8 bytes, and the groups are 4-16% slower at the lengths from 8 to 64
  bytes and faster only in the variant `head` at 6 bytes, by 5%. For the function
  `jenkins_one_at_a_time` the groups are 7-20% slower than the range-based `for` statement at the
  lengths up to 15 bytes.
- **MSVC.** With MSVC 19.44 the range-based `for` statement takes 8-39% longer than the groups for
  the functions `fnv1a` and `djb2` at the lengths from 6 to 64 bytes and is faster, by 1.35-1.54
  times, only at 3 bytes. The two forms compare the same way in another program with the same cases,
  whose code lies at other addresses, so the difference comes from the code rather than from its
  placement. The ratio of the time of the range-based `for` statement to the time of the variant
  `head_le` in both programs is given in the table below. The loop of groups with a test of the
  position, the variant `head`, is never slower than the variant `head_le` and is faster by up to
  1.6 times at 3 bytes, where no group is read, and by at most 9% at other lengths, so the
  difference is taken as the effect of code placement and the remaining length is tested. For the
  function `jenkins_one_at_a_time` the forms differ by at most 9% either way, so the simplest loop
  is kept.

The median ratios of the time of the range-based `for` statement to the time of the variant
`head_le` with MSVC 19.44 are given in the table:

| Function | Program | 3 | 6 | 8 | 15 | 32 | 64 |
|---|---|---|---|---|---|---|---|
| `fnv1a` | the one of the tables | 0.74 | 1.30 | 1.39 | 1.34 | 1.18 | 1.12 |
| `fnv1a` | another | 0.76 | 1.23 | 1.24 | 1.15 | 1.12 | 1.08 |
| `djb2` | the one of the tables | 0.65 | 1.18 | 1.17 | 1.14 | 1.11 | 1.08 |
| `djb2` | another | 0.65 | 1.19 | 1.24 | 1.14 | 1.12 | 1.07 |

## Attributes

The effect of the macro `SCL_FORCE_INLINE` was measured on the final algorithms by the same batched
measurement with GCC 13.1, Clang 22.1 and MSVC 19.44 on Windows, and for the helper functions with
GCC 16.0.1 and Clang 22.1 on Linux as well. The code with and without the macro was also compared
line by line with GCC 16.0.1 and Clang 22.1 on Linux for the round function and in all five
configurations for the helper functions. The macro was compared at these places:

- the macro `SCL_FORCE_INLINE` on the round function of SipHash-2-4;
- the macro `SCL_FORCE_INLINE` on the round function and on the compression of a block
  of SipHash-2-4;
- the macro `SCL_FORCE_INLINE` on the helper functions `as_byte` and `element_bits`, which convert
  an element of a range to its bits. The first of them is called by every hash function of the
  group.

Without the attribute the round function of SipHash-2-4 is not inlined by GCC 13.1, and a call of
the function `siphash` takes 3.5-4.4 times as long as with it. Whether the round function is inlined
by GCC 13.1 depends on the other code of the translation unit, and in a program with fewer cases of
the benchmark the function is inlined without the attribute as well. With Clang 22.1 and MSVC 19.44
on Windows the times with and without the attribute are equal, and with GCC 16.0.1 and Clang 22.1 on
Linux the code of the function `siphash` with and without the attribute matches instruction for
instruction. The macro `SCL_FORCE_INLINE` is therefore applied to the round function. With the macro
on the compression of a block the time does not change with any compiler on Windows, and with the
macro on the helper functions the code of every hash function matches the code without it in all
five configurations. So the macro is applied to neither of them.

The ratio of the time of a call of the function `siphash` without the attribute on the round
function to the time with it is given in the table:

| Compiler | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| GCC 13.1 | 4.18 | 4.38 | 4.30 | 4.23 | 3.97 | 3.83 | 3.47 | 3.49 |
| Clang 22.1 | = | = | = | = | = | = | = | = |
| MSVC 19.44 | = | = | = | = | = | = | = | = |

With the attribute the code of a call of the function `siphash` for the Cortex-M4 takes 1324 bytes,
against 786 bytes without it. The code of the construction of an object of the type
`scl::hash::key<>` takes as much. The macro `SCL_FORCE_INLINE` should be defined as `inline` before
any header of the module is included if the size of the code matters more than the time. Whether the
round function is inlined is then decided by the compiler, and the definition applies to every
function of the module marked by the macro.

## Code size

How many bytes the functions of the file `hash_size.cpp` take in the section `.text` is given in the
table. The code is built by the compiler `arm-none-eabi-g++` 13.2.1 for the Cortex-M4 with the
option `-Os`, without RTTI and without exceptions, as in the preset `arm-none-eabi`. Each call runs
in its own wrapper function, to which a string view is passed, or a view of the type
`std::u16string_view` in the cases `byte_view_<variant>`. The names of the wrappers of the variants
of the function `sdbm` and of two variants of the function `siphash` end with the suffix `_text`,
since for several of these variants the name without the suffix already belongs to the function
called in the wrapper. The functions called by a wrapper directly or through other functions are
found from the output of the command `objdump -dr`. The size of a case is the sum of the sizes of
the wrapper and of those functions, and the size of each function is taken from the output of the
command `nm -S`. A helper function is therefore counted together with the function calling it.

| Case | Bytes |
|---|---|
| `siphash_shipped` | 1324 |
| `siphash_shifts` | 990 |
| `siphash_copy` | 934 |
| `siphash_shifts_switch` | 1066 |
| `siphash_copy_switch` | 1014 |
| `siphash_overlap_text` | 998 |
| `siphash_gathered_text` | 958 |
| `siphash_released` | 1120 |
| `key_shipped` | 1324 |
| `siphash_byte_view_shipped` | 1234 |
| `siphash_byte_view_gathered` | 1020 |
| `siphash_byte_view_released` | 1200 |
| `sdbm_shipped` | 184 |
| `sdbm_tail_switch_text` | 302 |
| `sdbm_head_text` | 184 |
| `sdbm_short_text` | 188 |
| `sdbm_powers4` | 210 |
| `sdbm_powers8` | 388 |
| `sdbm_blocks4_text` | 164 |
| `sdbm_blocks8_text` | 168 |
| `sdbm_blocks16_text` | 168 |
| `sdbm_blocks32_text` | 168 |
| `sdbm_split8_text` | 176 |
| `sdbm_split16_text` | 184 |
| `sdbm_split32_text` | 176 |
| `sdbm_gathered_text` | 140 |
| `sdbm_pointer` | 52 |
| `sdbm_unrolled` | 258 |
| `sdbm_released` | 52 |
| `sdbm_byte_view_shipped` | 342 |
| `sdbm_byte_view_gathered` | 218 |
| `sdbm_byte_view_steps` | 342 |
| `fnv1a_shipped` | 152 |
| `fnv1a_range` | 60 |
| `fnv1a_pointer` | 60 |
| `fnv1a_unrolled` | 152 |
| `fnv1a_head` | 156 |
| `fnv1a_head_le` | 152 |
| `fnv1a_byte_view_shipped` | 150 |
| `djb2_shipped` | 122 |
| `djb2_range` | 46 |
| `djb2_pointer` | 46 |
| `djb2_unrolled` | 122 |
| `djb2_head` | 126 |
| `djb2_head_le` | 122 |
| `jenkins_shipped` | 124 |
| `jenkins_range` | 52 |
| `jenkins_pointer` | 52 |
| `jenkins_unrolled` | 134 |
| `jenkins_head` | 136 |
| `jenkins_head_le` | 134 |

With groups of four bytes the code of the functions `fnv1a`, `djb2` and `jenkins_one_at_a_time` is
2.4-2.7 times as large as with a range-based `for` statement. The code of the function `djb2` takes
122 bytes instead of 46, the code of the function `fnv1a` 152 bytes instead of 60, and the code of
the function `jenkins_one_at_a_time` 124 bytes instead of 52. The code for the Cortex-M4 is built by
GCC, so the form of the loop of GCC is used in it.

## Comparison of the variants

The ratio of the time of a variant at each length to the time of the variant `shipped`, or of the
variant whose code matches its code as stated before a table, is given in the tables for each
configuration. A number below 1 means the variant is faster. The sign `=` stands where the times
count as equal by the rule of the section [Rounds and floor](#rounds-and-floor).

### `siphash`

#### GCC 13.1

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_shifts` | = | 1.33 | 1.20 | 1.42 | 1.26 | 1.28 | 1.33 | 1.26 |
| `siphash_copy` | 1.09 | 1.37 | = | 1.32 | = | = | = | = |
| `siphash_shifts_switch` | = | 1.22 | 1.22 | 1.35 | 1.26 | 1.29 | 1.32 | 1.27 |
| `siphash_copy_switch` | = | 1.22 | = | 1.16 | = | = | = | = |
| `siphash_overlap` | = | 1.13 | = | = | = | = | = | = |
| `siphash_gathered` | = | 1.27 | 1.28 | 1.37 | 1.33 | 1.37 | 1.39 | 1.35 |
| `siphash_released` | 1.07 | 1.44 | 1.45 | 1.77 | 1.86 | 2.00 | 2.18 | 2.10 |
| `key_shipped` | = | = | = | = | = | = | = | = |

#### Clang 22.1

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_shifts` | = | 1.28 | = | 1.25 | = | = | = | = |
| `siphash_copy` | = | 1.25 | = | 1.24 | = | = | = | = |
| `siphash_shifts_switch` | = | 1.17 | = | 1.09 | = | = | = | = |
| `siphash_copy_switch` | = | 1.16 | = | 1.09 | = | = | = | = |
| `siphash_overlap` | = | 1.26 | = | = | = | = | = | = |
| `siphash_gathered` | = | 1.20 | 1.30 | 1.38 | 1.37 | 1.47 | 1.53 | 1.57 |
| `siphash_released` | 1.08 | 1.36 | 1.43 | 1.73 | 1.83 | 1.99 | 2.23 | 2.25 |
| `key_shipped` | = | = | = | = | = | = | = | = |

#### MSVC 19.44

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_shifts` | = | 1.12 | 1.20 | 1.35 | 1.32 | 1.41 | 1.48 | 1.55 |
| `siphash_copy` | = | 1.12 | = | 1.20 | = | = | = | = |
| `siphash_shifts_switch` | 0.91 | = | 1.23 | 1.20 | 1.32 | 1.40 | 1.46 | 1.52 |
| `siphash_copy_switch` | 0.93 | = | = | = | = | = | = | = |
| `siphash_overlap` | = | 1.09 | = | = | = | = | = | = |
| `siphash_gathered` | 0.83 | = | 1.28 | 1.47 | 1.73 | 2.05 | 2.41 | 2.55 |
| `siphash_released` | 0.88 | = | 1.16 | 1.42 | 1.64 | 2.04 | 2.36 | 2.53 |
| `key_shipped` | = | = | = | = | = | = | = | = |

#### GCC 16.0.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_shifts` | = | 1.35 | 1.17 | 1.38 | 1.23 | 1.23 | 1.30 | 1.26 |
| `siphash_copy` | = | 1.34 | = | 1.26 | = | = | = | = |
| `siphash_shifts_switch` | = | 1.19 | 1.19 | 1.30 | 1.23 | 1.23 | 1.28 | 1.26 |
| `siphash_copy_switch` | = | 1.20 | = | 1.12 | = | = | = | = |
| `siphash_overlap` | = | 1.11 | = | = | = | = | = | = |
| `siphash_gathered` | = | 1.26 | 1.27 | 1.32 | 1.30 | 1.35 | 1.36 | 1.37 |
| `siphash_released` | 1.07 | 1.43 | 1.50 | 1.68 | 1.73 | 1.83 | 1.95 | 1.98 |
| `key_shipped` | = | = | = | = | = | = | = | = |

#### Clang 22.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_shifts` | = | 1.29 | = | 1.27 | = | = | = | = |
| `siphash_copy` | = | 1.28 | = | 1.22 | = | = | = | = |
| `siphash_shifts_switch` | = | 1.16 | = | 1.08 | = | = | = | = |
| `siphash_copy_switch` | = | 1.16 | = | 1.08 | = | = | = | = |
| `siphash_overlap` | 0.92 | 1.09 | = | = | = | = | = | = |
| `siphash_gathered` | 0.93 | 1.13 | 1.18 | 1.35 | 1.28 | 1.34 | 1.40 | 1.44 |
| `siphash_released` | = | 1.35 | 1.43 | 1.72 | 1.81 | 1.94 | 2.19 | 2.23 |
| `key_shipped` | = | = | = | = | = | = | = | = |

### `siphash` over `byte_view`

#### GCC 13.1

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_byte_view_gathered` | = | = | = | = | = | = | = | = |
| `siphash_byte_view_released` | 1.18 | 1.37 | 1.44 | 1.62 | 1.79 | 1.83 | 1.93 | 1.87 |

#### Clang 22.1

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_byte_view_gathered` | = | = | = | = | = | = | = | = |
| `siphash_byte_view_released` | 1.50 | 1.70 | 1.71 | 2.12 | 2.22 | 2.46 | 2.62 | 2.64 |

#### MSVC 19.44

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_byte_view_gathered` | = | = | 1.08 | = | = | = | = | = |
| `siphash_byte_view_released` | 0.90 | 0.95 | = | = | 1.05 | 1.10 | 1.10 | 1.11 |

#### GCC 16.0.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_byte_view_gathered` | = | = | = | = | = | = | = | = |
| `siphash_byte_view_released` | 1.17 | 1.37 | 1.39 | 1.70 | 1.92 | 1.98 | 2.09 | 2.11 |

#### Clang 22.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `siphash_byte_view_gathered` | = | = | = | = | = | = | = | = |
| `siphash_byte_view_released` | 1.48 | 1.61 | 1.69 | 2.10 | 2.25 | 2.51 | 2.64 | 2.69 |

### `sdbm`

#### GCC 13.1

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_tail_switch` | 1.50 | = | 1.07 | = | = | = | = | = |
| `sdbm_head` | 0.95 | 0.93 | 1.15 | = | 0.93 | 0.95 | 0.94 | = |
| `sdbm_short` | 1.32 | 1.28 | 1.37 | 1.20 | = | = | = | = |
| `sdbm_powers4` | 1.40 | 1.12 | = | 1.15 | 0.95 | = | = | = |
| `sdbm_powers8` | 1.87 | 1.72 | 0.94 | 1.39 | 0.91 | 0.92 | = | = |
| `sdbm_blocks4` | 1.69 | 1.11 | = | 1.14 | = | = | = | = |
| `sdbm_blocks8` | 1.81 | 1.61 | = | 1.40 | 0.92 | 0.92 | = | = |
| `sdbm_blocks16` | 2.14 | 1.77 | 1.75 | 2.21 | = | 0.95 | = | = |
| `sdbm_blocks32` | 1.69 | 1.55 | 1.61 | 2.01 | 2.40 | 2.39 | 1.98 | 2.48 |
| `sdbm_split8` | 1.75 | 1.48 | 1.59 | 1.76 | 1.49 | 1.49 | 1.50 | 1.58 |
| `sdbm_split16` | 2.06 | 1.79 | 1.81 | 2.22 | 1.71 | 1.69 | 1.72 | 1.78 |
| `sdbm_split32` | 1.84 | 1.70 | 1.75 | 2.18 | 3.01 | 2.91 | 2.61 | 2.95 |
| `sdbm_gathered` | 1.32 | 1.13 | 1.13 | 1.30 | 1.24 | 1.27 | 1.23 | 1.28 |
| `sdbm_pointer` | 1.16 | 1.14 | 1.21 | 1.89 | 2.23 | 2.63 | 3.28 | 3.82 |
| `sdbm_unrolled` | 1.29 | 1.34 | 1.66 | 2.10 | 2.97 | 3.42 | 3.53 | 3.93 |
| `sdbm_released` | 1.17 | 1.14 | 1.23 | 1.87 | 2.22 | 2.66 | 3.28 | 3.80 |

#### Clang 22.1

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_tail_switch` | 0.94 | = | 1.16 | 1.06 | 1.12 | 1.09 | = | = |
| `sdbm_head` | = | = | = | = | = | = | = | = |
| `sdbm_short` | 1.90 | 1.22 | 1.10 | 1.12 | 1.07 | = | 0.96 | = |
| `sdbm_powers4` | 1.11 | 1.20 | 1.07 | 1.14 | 1.04 | = | 0.95 | = |
| `sdbm_powers8` | 1.14 | 1.16 | 1.24 | 1.27 | 1.23 | 1.09 | 0.94 | 0.92 |
| `sdbm_blocks4` | 1.32 | 1.51 | 1.07 | 1.19 | 1.05 | = | = | = |
| `sdbm_blocks8` | 1.15 | 1.16 | 1.26 | 1.28 | 1.22 | 1.10 | 0.94 | 0.93 |
| `sdbm_blocks16` | 1.29 | 1.28 | 1.22 | 1.44 | = | = | 0.79 | 0.76 |
| `sdbm_blocks32` | 1.19 | 1.20 | 1.18 | 1.36 | 1.06 | = | 0.88 | 0.76 |
| `sdbm_split8` | 1.36 | 1.16 | 1.25 | 1.43 | 1.38 | 1.31 | 1.10 | 1.09 |
| `sdbm_split16` | 1.14 | 1.18 | 1.15 | 1.37 | 1.53 | 1.47 | 1.18 | 1.20 |
| `sdbm_split32` | 1.10 | 1.11 | 1.15 | 1.30 | 1.84 | 1.69 | 1.39 | 1.37 |
| `sdbm_gathered` | 0.77 | = | 1.13 | 1.19 | 1.38 | 1.31 | 1.11 | 1.13 |
| `sdbm_pointer` | 1.08 | = | 0.90 | 1.20 | 1.65 | 2.04 | 2.33 | 2.63 |
| `sdbm_unrolled` | 1.10 | 1.20 | 1.10 | 1.37 | 1.78 | 2.11 | 2.37 | 2.63 |
| `sdbm_released` | 1.06 | 1.10 | 0.82 | 1.23 | 1.56 | 2.06 | 2.30 | 2.59 |

#### MSVC 19.44

The ratios in this table are to the time of the variant `sdbm_tail_switch`, whose code matches the
code of the variant `sdbm_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_head` | 1.80 | = | 0.91 | 0.95 | 0.91 | = | = | = |
| `sdbm_short` | 1.31 | 1.39 | 1.19 | = | = | = | = | = |
| `sdbm_powers4` | 1.38 | 1.07 | 0.89 | = | = | = | = | = |
| `sdbm_powers8` | 1.76 | 1.53 | 0.90 | 1.28 | 0.90 | 0.87 | = | = |
| `sdbm_blocks4` | 1.23 | 1.58 | 1.72 | 1.82 | 2.03 | 2.33 | 2.09 | 2.21 |
| `sdbm_blocks8` | 1.34 | 1.48 | 1.43 | 1.52 | 1.67 | 1.89 | 1.62 | 1.61 |
| `sdbm_blocks16` | 1.76 | 1.44 | 1.25 | 1.54 | 1.48 | 1.38 | 1.44 | 1.40 |
| `sdbm_blocks32` | 1.76 | 1.45 | 1.34 | 1.53 | 1.41 | 1.29 | 1.51 | 1.25 |
| `sdbm_split8` | 1.97 | 1.73 | 2.87 | 2.34 | 2.71 | 2.58 | 2.53 | 2.63 |
| `sdbm_split16` | 1.53 | 1.46 | 1.26 | 1.53 | 2.38 | 2.31 | 2.33 | 2.42 |
| `sdbm_split32` | 2.22 | 1.80 | 1.76 | 1.81 | 2.88 | 2.84 | 2.82 | 2.97 |
| `sdbm_gathered` | 1.66 | 1.78 | 1.80 | 1.88 | 2.20 | 2.47 | 2.15 | 2.23 |
| `sdbm_pointer` | 1.08 | 1.34 | 1.24 | 1.46 | 2.11 | 2.45 | 3.30 | 3.71 |
| `sdbm_unrolled` | 1.31 | 1.06 | = | = | = | = | = | = |
| `sdbm_released` | 1.05 | 1.29 | 1.22 | 1.46 | 2.09 | 2.45 | 3.26 | 3.76 |
| `sdbm_shipped` | 1.38 | 1.33 | 1.29 | 1.21 | 1.09 | = | = | = |

#### GCC 16.0.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_tail_switch` | 1.20 | 1.30 | 1.15 | 1.12 | = | 0.93 | 0.95 | = |
| `sdbm_head` | 0.93 | 1.64 | 1.16 | 1.16 | 1.07 | = | = | = |
| `sdbm_short` | 1.56 | 1.66 | 1.09 | 1.22 | = | 0.92 | = | = |
| `sdbm_powers4` | 1.69 | 1.48 | = | 1.22 | 0.93 | 0.92 | = | = |
| `sdbm_powers8` | 1.61 | 1.81 | 1.06 | 1.48 | 0.93 | 0.90 | = | = |
| `sdbm_blocks4` | 1.21 | 1.38 | = | 1.14 | 0.93 | 0.93 | 0.94 | = |
| `sdbm_blocks8` | 1.41 | 1.39 | 1.07 | 1.36 | 0.93 | 0.89 | = | = |
| `sdbm_blocks16` | 1.40 | 1.41 | 1.27 | 1.76 | = | = | = | = |
| `sdbm_blocks32` | 1.60 | 1.70 | 1.44 | 1.93 | 1.78 | 1.54 | 1.62 | 1.64 |
| `sdbm_split8` | 1.40 | 1.39 | 1.53 | 1.77 | 1.47 | 1.44 | 1.50 | 1.57 |
| `sdbm_split16` | 1.37 | 1.39 | 1.31 | 1.78 | 1.65 | 1.59 | 1.75 | 1.76 |
| `sdbm_split32` | 1.68 | 1.87 | 1.36 | 1.94 | 1.55 | 1.42 | 1.56 | 1.48 |
| `sdbm_gathered` | 1.38 | 1.40 | 1.19 | 1.40 | 1.26 | 1.25 | 1.32 | 1.37 |
| `sdbm_pointer` | 1.34 | 1.34 | 1.26 | 1.90 | 2.20 | 2.47 | 3.27 | 3.77 |
| `sdbm_unrolled` | 1.18 | 1.76 | 1.71 | 2.18 | 2.96 | 3.38 | 3.64 | 3.98 |
| `sdbm_released` | 1.31 | 1.41 | 1.27 | 1.88 | 2.36 | 2.48 | 3.29 | 3.76 |

#### Clang 22.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_tail_switch` | 1.71 | 1.37 | 1.44 | 1.21 | = | 0.94 | 0.86 | 0.82 |
| `sdbm_head` | = | = | = | = | = | = | = | = |
| `sdbm_short` | 2.28 | 1.42 | 1.20 | 1.26 | 0.94 | 0.89 | 0.85 | 0.84 |
| `sdbm_powers4` | 2.34 | 1.48 | 1.23 | 1.24 | 0.93 | 0.88 | 0.84 | 0.82 |
| `sdbm_powers8` | 2.83 | 1.69 | 1.23 | 1.46 | = | 0.89 | 0.77 | 0.68 |
| `sdbm_blocks4` | 2.36 | 1.47 | 1.22 | 1.25 | 0.93 | 0.88 | 0.84 | 0.83 |
| `sdbm_blocks8` | 2.06 | 1.65 | 1.21 | 1.47 | = | 0.88 | 0.77 | 0.67 |
| `sdbm_blocks16` | 2.72 | 1.92 | 1.59 | 1.77 | 1.05 | 0.94 | 0.80 | 0.69 |
| `sdbm_blocks32` | 2.20 | 1.75 | 1.51 | 1.71 | 1.11 | 1.08 | = | 0.76 |
| `sdbm_split8` | 2.89 | 1.65 | 1.70 | 1.86 | 1.53 | 1.41 | 1.20 | 1.09 |
| `sdbm_split16` | 1.91 | 1.57 | 1.33 | 1.64 | 1.66 | 1.56 | 1.31 | 1.19 |
| `sdbm_split32` | 1.96 | 1.59 | 1.32 | 1.63 | 1.98 | 1.81 | 1.52 | 1.36 |
| `sdbm_gathered` | 2.01 | 2.06 | 1.86 | 1.88 | 1.70 | 1.55 | 1.32 | 1.19 |
| `sdbm_pointer` | 1.70 | 1.44 | 1.16 | 1.54 | 1.74 | 2.14 | 2.54 | 2.58 |
| `sdbm_unrolled` | 2.30 | 1.47 | 1.25 | 1.61 | 1.74 | 2.24 | 2.55 | 2.59 |
| `sdbm_released` | 1.61 | 1.70 | 1.10 | 1.59 | 1.68 | 2.17 | 2.51 | 2.58 |

### `sdbm` over `byte_view`

#### GCC 13.1

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_byte_view_gathered` | = | = | = | = | = | = | = | = |
| `sdbm_byte_view_steps` | = | = | = | = | 1.13 | 1.15 | 1.31 | 1.33 |

#### Clang 22.1

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_byte_view_gathered` | = | = | 0.91 | = | = | = | = | = |
| `sdbm_byte_view_steps` | = | = | 0.89 | = | = | = | = | = |

#### MSVC 19.44

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_byte_view_gathered` | 1.41 | 1.53 | 1.58 | 1.79 | 1.55 | 1.38 | 1.28 | 1.27 |
| `sdbm_byte_view_steps` | = | = | = | = | = | = | = | = |

#### GCC 16.0.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_byte_view_gathered` | 0.93 | = | = | = | = | = | = | = |
| `sdbm_byte_view_steps` | 0.93 | = | = | = | = | = | = | = |

#### Clang 22.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `sdbm_byte_view_gathered` | = | = | = | = | = | = | = | = |
| `sdbm_byte_view_steps` | = | = | = | = | = | = | = | = |

### `fnv1a`

#### GCC 13.1

The ratios in this table are to the time of the variant `fnv1a_head_le`, whose code matches the code
of the variant `fnv1a_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `fnv1a_range` | = | 1.11 | 1.21 | 1.34 | 1.43 | 1.11 | = | = |
| `fnv1a_pointer` | = | 1.12 | 1.20 | 1.33 | 1.41 | 1.11 | = | = |
| `fnv1a_unrolled` | 1.23 | = | = | = | = | = | = | = |
| `fnv1a_head` | = | 0.91 | = | = | = | = | = | = |
| `fnv1a_shipped` | = | = | = | = | = | = | = | = |

#### Clang 22.1

The ratios in this table are to the time of the variant `fnv1a_range`, whose code matches the code
of the variant `fnv1a_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `fnv1a_pointer` | 1.06 | 0.84 | 1.08 | 0.97 | = | = | = | = |
| `fnv1a_unrolled` | 1.10 | 1.12 | 1.30 | 1.10 | 1.13 | = | = | = |
| `fnv1a_head` | 0.95 | 0.87 | 1.37 | 1.08 | 1.12 | 1.04 | = | = |
| `fnv1a_head_le` | = | 0.90 | 1.42 | 1.09 | 1.13 | = | = | = |
| `fnv1a_shipped` | = | = | = | = | = | = | = | = |

#### MSVC 19.44

The ratios in this table are to the time of the variant `fnv1a_head_le`, whose code matches the code
of the variant `fnv1a_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `fnv1a_range` | 0.74 | 1.30 | 1.39 | 1.34 | 1.18 | 1.12 | = | = |
| `fnv1a_pointer` | 0.57 | 1.19 | 1.27 | 1.14 | 1.13 | 1.08 | = | = |
| `fnv1a_unrolled` | 0.64 | 0.92 | 0.93 | = | 1.02 | = | = | = |
| `fnv1a_head` | 0.63 | = | 0.96 | = | 0.95 | = | = | = |
| `fnv1a_shipped` | 0.90 | 1.18 | 1.26 | 1.21 | 1.06 | 1.03 | = | = |

#### GCC 16.0.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `fnv1a_range` | 1.07 | 1.06 | 1.21 | 1.33 | 1.37 | 1.10 | = | = |
| `fnv1a_pointer` | 1.04 | 1.06 | 1.22 | 1.33 | 1.38 | 1.10 | = | = |
| `fnv1a_unrolled` | 1.15 | 1.10 | 1.05 | 1.06 | 1.06 | = | = | = |
| `fnv1a_head` | = | 1.10 | 1.19 | 1.06 | 1.08 | = | = | = |
| `fnv1a_head_le` | = | = | = | = | = | = | = | = |

#### Clang 22.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `fnv1a_range` | 1.64 | 1.61 | = | 1.14 | = | = | = | = |
| `fnv1a_pointer` | 1.75 | 1.41 | = | 1.10 | = | = | = | = |
| `fnv1a_unrolled` | 1.90 | 1.43 | 1.10 | 1.13 | 1.05 | 1.05 | = | = |
| `fnv1a_head` | = | = | = | = | = | = | = | = |
| `fnv1a_head_le` | = | = | 1.06 | = | = | = | = | = |

### `djb2`

#### GCC 13.1

The ratios in this table are to the time of the variant `djb2_head_le`, whose code matches the code
of the variant `djb2_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `djb2_range` | 1.25 | 1.13 | 1.18 | 1.40 | 1.33 | = | = | = |
| `djb2_pointer` | 1.25 | 1.23 | 1.14 | 1.36 | 1.30 | 1.10 | = | = |
| `djb2_unrolled` | 1.44 | = | = | 1.10 | = | = | = | = |
| `djb2_head` | = | 0.92 | 0.93 | = | = | = | = | = |
| `djb2_shipped` | = | = | = | = | = | = | = | = |

#### Clang 22.1

The ratios in this table are to the time of the variant `djb2_pointer`, whose code matches the code
of the variant `djb2_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `djb2_range` | 1.09 | 1.27 | 0.96 | = | = | = | = | = |
| `djb2_unrolled` | 1.15 | 1.19 | 1.17 | 1.16 | 1.05 | 1.03 | = | = |
| `djb2_head` | 1.04 | 0.95 | 1.07 | 1.08 | 1.05 | 1.04 | = | = |
| `djb2_head_le` | = | 1.05 | 1.16 | 1.09 | 1.07 | 1.04 | = | = |
| `djb2_shipped` | = | = | = | = | = | = | = | = |

#### MSVC 19.44

The ratios in this table are to the time of the variant `djb2_head_le`, whose code matches the code
of the variant `djb2_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `djb2_range` | 0.65 | 1.18 | 1.17 | 1.14 | 1.11 | 1.08 | = | = |
| `djb2_pointer` | 0.84 | 1.31 | 1.34 | 1.34 | 1.12 | 1.06 | = | = |
| `djb2_unrolled` | 0.74 | 0.96 | = | = | = | = | = | = |
| `djb2_head` | 0.88 | = | 0.92 | = | 0.96 | = | = | = |
| `djb2_shipped` | 1.25 | 1.26 | 1.23 | 1.21 | 1.07 | = | = | = |

#### GCC 16.0.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `djb2_range` | 1.32 | 1.14 | 1.15 | 1.40 | 1.33 | 1.09 | = | = |
| `djb2_pointer` | 1.31 | 1.17 | 1.14 | 1.37 | 1.33 | 1.08 | = | = |
| `djb2_unrolled` | 1.25 | 1.11 | = | 1.15 | 1.05 | = | = | = |
| `djb2_head` | = | 1.10 | 1.06 | 1.07 | 1.05 | = | = | = |
| `djb2_head_le` | = | = | = | = | = | = | = | = |

#### Clang 22.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `djb2_range` | 1.37 | 1.43 | = | 1.16 | = | = | = | = |
| `djb2_pointer` | 1.50 | 1.38 | 1.09 | 1.12 | = | = | = | = |
| `djb2_unrolled` | 1.53 | 1.45 | 1.22 | 1.17 | = | = | = | = |
| `djb2_head` | = | = | = | = | = | = | = | = |
| `djb2_head_le` | = | 1.15 | 1.07 | = | = | = | = | = |

### `jenkins_one_at_a_time`

#### GCC 13.1

The ratios in this table are to the time of the variant `jenkins_head_le`, whose code matches the
code of the variant `jenkins_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `jenkins_range` | 1.10 | 1.09 | = | 1.07 | 1.07 | = | = | = |
| `jenkins_pointer` | 1.09 | 1.09 | = | = | 1.07 | = | = | = |
| `jenkins_unrolled` | 1.11 | 1.06 | = | = | = | = | = | = |
| `jenkins_head` | = | = | = | = | = | = | = | = |
| `jenkins_shipped` | = | = | = | = | = | = | = | = |

#### Clang 22.1

The ratios in this table are to the time of the variant `jenkins_range`, whose code matches the code
of the variant `jenkins_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `jenkins_pointer` | 1.04 | = | = | = | = | = | = | = |
| `jenkins_unrolled` | 1.15 | 1.11 | 1.11 | 1.05 | = | = | = | = |
| `jenkins_head` | 1.13 | 1.10 | 1.20 | 1.08 | = | = | = | = |
| `jenkins_head_le` | 1.11 | 1.11 | 1.20 | 1.07 | = | = | = | = |
| `jenkins_shipped` | = | = | = | = | = | = | = | = |

#### MSVC 19.44

The ratios in this table are to the time of the variant `jenkins_range`, whose code matches the code
of the variant `jenkins_shipped`.

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `jenkins_pointer` | = | = | = | = | 0.95 | = | = | = |
| `jenkins_unrolled` | 1.09 | = | 0.97 | 0.95 | 0.95 | = | = | = |
| `jenkins_head` | 1.06 | = | = | 0.94 | = | = | = | = |
| `jenkins_head_le` | 1.09 | = | = | 0.95 | = | = | = | = |
| `jenkins_shipped` | = | = | = | = | = | = | = | = |

#### GCC 16.0.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `jenkins_range` | 1.12 | 1.08 | = | 1.06 | 1.08 | = | = | = |
| `jenkins_pointer` | 1.09 | 1.08 | = | 1.07 | 1.09 | = | = | = |
| `jenkins_unrolled` | 1.10 | 1.08 | = | = | = | = | = | = |
| `jenkins_head` | = | 1.08 | 1.06 | = | = | = | = | = |
| `jenkins_head_le` | = | = | = | = | = | = | = | = |

#### Clang 22.1, Linux

| Variant | 3 | 6 | 8 | 15 | 32 | 64 | 255 | 1024 |
|---|---|---|---|---|---|---|---|---|
| `jenkins_range` | = | = | = | = | = | = | = | = |
| `jenkins_pointer` | 1.06 | = | = | = | = | = | = | = |
| `jenkins_unrolled` | 1.15 | 1.11 | 1.12 | 1.05 | = | = | = | = |
| `jenkins_head` | = | = | 1.12 | = | = | = | = | = |
| `jenkins_head_le` | 0.94 | = | 1.16 | = | 1.03 | = | = | = |

---

Previous: [Key built on a hash value](key.md) | [Back to the group](index.md) |
[Back to the main page](../Main.md)
