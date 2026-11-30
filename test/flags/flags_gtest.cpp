#include <gtest_utils.h>

#include <scl/utility/flags.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace
{
    enum class flag_number
    {
        One,
        Two,
        Three,
    };

    using flag_numbers = ::scl::flags<flag_number>;

    enum plain_flag
    {
        PlainFirst,
        PlainSecond,
        PlainThird,
    };

    using plain_flags = ::scl::flags<plain_flag>;

    enum class flag_pair
    {
        One,
        Two,
    };

    using flag_pairs = ::scl::flags<flag_pair, 2>;

    constexpr flag_pair beyond_pair = static_cast<flag_pair>(2);

    template <typename Type>
    concept flags_over = requires { ::scl::flags<Type>{}; };

    template <typename Set, typename Argument>
    concept braced_from = requires(Argument argument) { Set{argument}; };

    template <typename Set, typename Argument>
    concept subscript_takes = requires(Set set, Argument argument) { set[argument]; };

    template <auto Value>
    concept constant_set =
        requires {
            typename ::std::integral_constant<bool, (::scl::flags<decltype(Value)>{Value}, true)>;
        };

    template <typename Set, typename Value>
    void expect_every_member_rejects(Set held, Value value)
    {
        EXPECT_THROW(::std::ignore = Set(value), ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held[value], ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held.contains(value), ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held.all_of(value), ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held.any_of(value), ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held.none_of(value), ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held | value, ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held & value, ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held ^ value, ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held - value, ::std::out_of_range);
        EXPECT_THROW(held |= value, ::std::out_of_range);
        EXPECT_THROW(held &= value, ::std::out_of_range);
        EXPECT_THROW(held ^= value, ::std::out_of_range);
        EXPECT_THROW(held -= value, ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held == value, ::std::out_of_range);
        EXPECT_THROW(::std::ignore = value == held, ::std::out_of_range);
        EXPECT_THROW(::std::ignore = held != value, ::std::out_of_range);
    }

    // Ordinals on the byte boundaries: the last bit of a byte, the first of the next one, and
    // a bit two bytes from the first.
    enum class wide_flag
    {
        First = 0,
        ByteEnd = 7,
        ByteStart = 8,
        Far = 23,
    };

    using wide_flags = ::scl::flags<wide_flag, 24>;

    // The enumerators of a 12-bit mask: the last bit of a byte, the first of the next one and
    // the last valid bit.
    enum class partial_flag
    {
        First = 0,
        ByteEnd = 7,
        ByteStart = 8,
        PartialEnd = 11,
    };

    using partial_flags = ::scl::flags<partial_flag, 12>;

    template <typename Flags>
    constexpr Flags every_ordinal_of()
    {
        Flags result;
        for (::std::size_t ordinal = 0; ordinal < Flags::capacity(); ++ordinal)
            result |= static_cast<Flags::enum_type>(ordinal);
        return result;
    }
} // namespace

TEST(FlagsTest, ConstructAllOfAndSubscript)
{
    STATIC_EXPECT_TRUE(flag_numbers{}.all_of()); // empty pack vacuously true
    STATIC_EXPECT_FALSE(flag_numbers{}.all_of(flag_number::One));

    constexpr flag_numbers f{flag_number::One, flag_number::Two};
    STATIC_EXPECT_TRUE(f.all_of(flag_number::One));
    STATIC_EXPECT_TRUE(f.all_of(flag_number::One, flag_number::Two));
    STATIC_EXPECT_FALSE(f.all_of(flag_number::Three));

    STATIC_EXPECT_TRUE(f[flag_number::One]);
    STATIC_EXPECT_FALSE(f[flag_number::Three]);

    STATIC_EXPECT_TRUE(f == flag_numbers(flag_number::Two, flag_number::One)); // order-independent
    STATIC_EXPECT_TRUE(f != flag_numbers(flag_number::One));
}

TEST(FlagsTest, OrdinalOutOfRangeThrows)
{
    EXPECT_THROW(::std::ignore = flag_pairs(beyond_pair), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = flag_pairs{}[beyond_pair], ::std::out_of_range);
    EXPECT_THROW(::std::ignore = flag_pairs{}.contains(beyond_pair), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = flag_pairs{}.all_of(beyond_pair), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = flag_pairs{}.any_of(beyond_pair), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = flag_pairs{}.none_of(beyond_pair), ::std::out_of_range);
}

TEST(FlagsTest, OrdinalOutOfRangeThroughOperatorsThrows)
{
    flag_pairs held{flag_pair::One};
    EXPECT_THROW(::std::ignore = held | beyond_pair, ::std::out_of_range);
    EXPECT_THROW(::std::ignore = held & beyond_pair, ::std::out_of_range);
    EXPECT_THROW(::std::ignore = held ^ beyond_pair, ::std::out_of_range);
    EXPECT_THROW(::std::ignore = held - beyond_pair, ::std::out_of_range);
    EXPECT_THROW(held |= beyond_pair, ::std::out_of_range);
    EXPECT_THROW(held &= beyond_pair, ::std::out_of_range);
    EXPECT_THROW(held ^= beyond_pair, ::std::out_of_range);
    EXPECT_THROW(held -= beyond_pair, ::std::out_of_range);
    EXPECT_THROW(::std::ignore = held == beyond_pair, ::std::out_of_range);
    EXPECT_THROW(::std::ignore = beyond_pair == held, ::std::out_of_range);
    EXPECT_THROW(::std::ignore = held != beyond_pair, ::std::out_of_range);
}

TEST(FlagsTest, OrdinalOutOfRangeAfterDecidingValueThrows)
{
    flag_pairs const held{flag_pair::One};
    EXPECT_THROW(::std::ignore = held.all_of(flag_pair::Two, beyond_pair), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = held.any_of(flag_pair::One, beyond_pair), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = held.none_of(flag_pair::One, beyond_pair), ::std::out_of_range);
}

TEST(FlagsTest, NegativeOrdinalThrows)
{
    enum class signed_flag : int
    {
        Zero,
        One,
    };
    using signed_flags = ::scl::flags<signed_flag, 2>;
    constexpr signed_flag negative = static_cast<signed_flag>(-1);

    EXPECT_THROW(::std::ignore = signed_flags(negative), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = signed_flags{}[negative], ::std::out_of_range);
    EXPECT_THROW(::std::ignore = signed_flags{}.contains(negative), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = signed_flags{}.all_of(negative), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = signed_flags{}.any_of(negative), ::std::out_of_range);
    EXPECT_THROW(::std::ignore = signed_flags{}.none_of(negative), ::std::out_of_range);
}

TEST(FlagsTest, ValueBeyondSizeTypeThrows)
{
    enum class big_flag : ::std::int64_t
    {
        Low = 1,
    };
    constexpr big_flag high = static_cast<big_flag>((::std::int64_t{1} << 32) | 1);
    constexpr big_flag negative_high = static_cast<big_flag>(-(::std::int64_t{1} << 32) + 1);
    using big_flags = ::scl::flags<big_flag>;
    big_flags const held{big_flag::Low};

    {
        SCOPED_TRACE("high");
        expect_every_member_rejects(held, high);
    }
    {
        SCOPED_TRACE("negative_high");
        expect_every_member_rejects(held, negative_high);
    }
}

TEST(FlagsTest, ValueBeyondSizeTypeFailsInConstantEvaluation)
{
    enum class big_flag : ::std::int64_t
    {
        Low = 1,
    };
    constexpr big_flag high = static_cast<big_flag>((::std::int64_t{1} << 32) | 1);
    constexpr big_flag negative_high = static_cast<big_flag>(-(::std::int64_t{1} << 32) + 1);

    STATIC_EXPECT_TRUE(constant_set<big_flag::Low>);
    STATIC_EXPECT_FALSE(constant_set<high>);
    STATIC_EXPECT_FALSE(constant_set<negative_high>);
}

#if defined(__SIZEOF_INT128__)
TEST(FlagsTest, Int128ValueBeyondSizeTypeThrows)
{
    __extension__ using int128_value = __int128;
    enum class huge_flag : int128_value
    {
        Low = 1,
    };
    constexpr huge_flag high = static_cast<huge_flag>((int128_value{1} << 64) | 1);
    constexpr huge_flag negative_high = static_cast<huge_flag>(-(int128_value{1} << 64) + 1);
    using huge_flags = ::scl::flags<huge_flag>;
    huge_flags const held{huge_flag::Low};

    {
        SCOPED_TRACE("high");
        expect_every_member_rejects(held, high);
    }
    {
        SCOPED_TRACE("negative_high");
        expect_every_member_rejects(held, negative_high);
    }
}

TEST(FlagsTest, Int128ValueBeyondSizeTypeFailsInConstantEvaluation)
{
    __extension__ using int128_value = __int128;
    enum class huge_flag : int128_value
    {
        Low = 1,
    };
    constexpr huge_flag high = static_cast<huge_flag>((int128_value{1} << 64) | 1);
    constexpr huge_flag negative_high = static_cast<huge_flag>(-(int128_value{1} << 64) + 1);

    STATIC_EXPECT_TRUE(constant_set<huge_flag::Low>);
    STATIC_EXPECT_FALSE(constant_set<high>);
    STATIC_EXPECT_FALSE(constant_set<negative_high>);
}
#endif

TEST(FlagsTest, BitwiseOperators)
{
    using enum flag_number;
    constexpr flag_numbers a{One, Two};
    constexpr flag_numbers b{Two, Three};

    STATIC_EXPECT_TRUE((a | b) == flag_numbers(One, Two, Three));
    STATIC_EXPECT_TRUE((a & b) == flag_numbers(Two));
    STATIC_EXPECT_TRUE((a ^ b) == flag_numbers(One, Three));

    STATIC_EXPECT_TRUE((a | Three) == flag_numbers(One, Two, Three));
    STATIC_EXPECT_TRUE((a & One) == flag_numbers(One));
    STATIC_EXPECT_TRUE((a ^ One) == flag_numbers(Two));
}

TEST(FlagsTest, Difference)
{
    using enum flag_number;
    constexpr flag_numbers a{One, Two};

    STATIC_EXPECT_TRUE((a - flag_numbers{Two, Three}) == flag_numbers(One)); // overlapping
    STATIC_EXPECT_TRUE((a - flag_numbers{Three}) == a);                      // disjoint
    STATIC_EXPECT_TRUE((a - a) == flag_numbers{});                           // self
    STATIC_EXPECT_TRUE((a - flag_numbers{}) == a);                           // empty subtrahend
    STATIC_EXPECT_TRUE((flag_numbers{} - a) == flag_numbers{});              // empty minuend
    STATIC_EXPECT_TRUE((a - Two) == flag_numbers(One));
}

TEST(FlagsTest, ComplementAgainstNamedUniverse)
{
    using enum flag_number;
    constexpr flag_numbers universe{One, Two, Three};
    constexpr flag_numbers f{Two};

    STATIC_EXPECT_TRUE((universe - f) == flag_numbers(One, Three));
    STATIC_EXPECT_TRUE((universe ^ f) == flag_numbers(One, Three));
}

TEST(FlagsTest, CompoundAssignment)
{
    using enum flag_number;

    auto const or_flags = [] {
        flag_numbers f{One};
        f |= flag_numbers{Two};
        f |= Three;
        return f;
    };
    STATIC_EXPECT_TRUE(or_flags() == flag_numbers(One, Two, Three));

    auto const and_flags = [] {
        flag_numbers f{One, Two, Three};
        f &= flag_numbers{Two, Three};
        f &= Two;
        return f;
    };
    STATIC_EXPECT_TRUE(and_flags() == flag_numbers(Two));

    auto const xor_flags = [] {
        flag_numbers f{One, Two};
        f ^= flag_numbers{Two, Three};
        f ^= One;
        return f;
    };
    STATIC_EXPECT_TRUE(xor_flags() == flag_numbers(Three));

    auto const minus_flags = [] {
        flag_numbers f{One, Two, Three};
        f -= flag_numbers{Two};
        f -= Three;
        return f;
    };
    STATIC_EXPECT_TRUE(minus_flags() == flag_numbers(One));
}

TEST(FlagsTest, VariadicPredicates)
{
    using enum flag_number;
    constexpr flag_numbers f{One, Two};

    STATIC_EXPECT_TRUE(f.any_of(One, Three));
    STATIC_EXPECT_FALSE(f.any_of(Three));
    STATIC_EXPECT_FALSE(f.any_of()); // empty pack

    STATIC_EXPECT_TRUE(f.none_of(Three));
    STATIC_EXPECT_FALSE(f.none_of(One, Three));
    STATIC_EXPECT_TRUE(f.none_of()); // empty pack
}

TEST(FlagsTest, FlagsFormPredicates)
{
    using enum flag_number;
    constexpr flag_numbers f{One, Two};

    STATIC_EXPECT_TRUE(f.all_of(flag_numbers{One, Two})); // subset (equal)
    STATIC_EXPECT_TRUE(f.all_of(flag_numbers{One}));      // subset (proper)
    STATIC_EXPECT_FALSE(f.all_of(flag_numbers{One, Three}));

    STATIC_EXPECT_TRUE(f.any_of(flag_numbers{Two, Three})); // intersection
    STATIC_EXPECT_FALSE(f.any_of(flag_numbers{Three}));

    STATIC_EXPECT_TRUE(f.none_of(flag_numbers{Three})); // disjoint
    STATIC_EXPECT_FALSE(f.none_of(flag_numbers{Two, Three}));
}

TEST(FlagsTest, ContainsTellsWhetherTheSetHoldsTheValue)
{
    using enum flag_number;
    constexpr flag_numbers f{One, Three};

    STATIC_EXPECT_TRUE(f.contains(One));
    STATIC_EXPECT_TRUE(f.contains(Three));
    STATIC_EXPECT_FALSE(f.contains(Two));
}

TEST(FlagsTest, EmptyTellsWhetherTheSetHoldsNoValue)
{
    using enum flag_number;

    STATIC_EXPECT_TRUE(flag_numbers{}.empty());
    STATIC_EXPECT_FALSE(flag_numbers{One}.empty());
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.empty()));
}

#ifndef SCL_HAS_FLAGS_ALL
#error "SCL_HAS_FLAGS_ALL must always be defined, so that #if catches a misspelling"
#endif

#ifdef __cpp_lib_reflection
TEST(FlagsSclHasFlagsAll, ExpandsToOneWhereTheLibraryHasReflection)
{
    STATIC_EXPECT_EQ(SCL_HAS_FLAGS_ALL, 1);
}
#else
TEST(FlagsSclHasFlagsAll, ExpandsToZeroElsewhere) { STATIC_EXPECT_EQ(SCL_HAS_FLAGS_ALL, 0); }
#endif

#if SCL_HAS_FLAGS_ALL
TEST(FlagsTest, AllHoldsTheValueOfEveryEnumerator)
{
    enum class gapped
    {
        first = 0,
        second = 3,
        alias = 3,
        last = 9,
    };
    using gapped_flags = ::scl::flags<gapped, 16>;

    STATIC_EXPECT_TRUE(gapped_flags::all() == gapped_flags(gapped::first, gapped::second, gapped::last));
    STATIC_EXPECT_EQ(gapped_flags::all().size(), 3u);
    STATIC_EXPECT_FALSE(gapped_flags::all()[static_cast<gapped>(5)]);
    STATIC_EXPECT_TRUE(noexcept(gapped_flags::all()));
}

TEST(FlagsTest, ComplementHoldsTheEnumeratorsTheSetLacks)
{
    using enum flag_number;

    STATIC_EXPECT_TRUE(~flag_numbers{One} == flag_numbers(Two, Three));
    STATIC_EXPECT_TRUE(~flag_numbers{} == flag_numbers::all());
    STATIC_EXPECT_TRUE(~flag_numbers::all() == flag_numbers{});
    STATIC_EXPECT_TRUE(~flag_numbers(One, static_cast<flag_number>(7)) == flag_numbers(Two, Three));
    STATIC_EXPECT_TRUE(noexcept(~flag_numbers{}));
}
#endif

TEST(FlagsTest, ClearRemovesEveryValue)
{
    using enum flag_number;
    constexpr auto cleared = [] {
        flag_numbers result{One, Two, Three};
        result.clear();
        return result;
    }();

    constexpr auto cleared_wide = [] {
        wide_flags result{wide_flag::First, wide_flag::ByteStart, wide_flag::Far};
        result.clear();
        return result;
    }();

    STATIC_EXPECT_TRUE(cleared == flag_numbers{});
    STATIC_EXPECT_TRUE(cleared_wide == wide_flags{});
    STATIC_EXPECT_TRUE(noexcept(::std::declval<flag_numbers &>().clear()));
}

TEST(FlagsTest, WholeMaskQueries)
{
    using enum flag_pair;
    constexpr flag_pairs universe{One, Two};

    STATIC_EXPECT_TRUE(flag_pairs{}.none());
    STATIC_EXPECT_FALSE(flag_pairs{}.any());
    STATIC_EXPECT_FALSE(flag_pairs{}.all_of(universe));

    STATIC_EXPECT_TRUE(flag_pairs(One).any());
    STATIC_EXPECT_FALSE(flag_pairs(One).none());
    STATIC_EXPECT_FALSE(flag_pairs(One).all_of(universe));

    STATIC_EXPECT_TRUE(universe.all_of(universe));

    STATIC_EXPECT_FALSE(static_cast<bool>(flag_pairs{}));
    STATIC_EXPECT_TRUE(static_cast<bool>(flag_pairs(One)));
}

TEST(FlagsTest, AcceptsAnyEnumeration)
{
    STATIC_EXPECT_TRUE(flags_over<flag_number>);
    STATIC_EXPECT_TRUE(flags_over<plain_flag>);
    STATIC_EXPECT_FALSE(flags_over<int>);
}

TEST(FlagsTest, UnscopedEnumerationLetsNoIntegerIn)
{
    STATIC_EXPECT_TRUE(::std::is_integral_v<decltype(PlainFirst | PlainSecond)>);
    STATIC_EXPECT_TRUE((braced_from<plain_flags, plain_flag>));
    STATIC_EXPECT_FALSE((braced_from<plain_flags, int>));
    STATIC_EXPECT_TRUE((subscript_takes<plain_flags, plain_flag>));
    STATIC_EXPECT_FALSE((subscript_takes<plain_flags, int>));
}

TEST(FlagsTest, UnscopedEnumerationHoldsItsValues)
{
    constexpr plain_flags held{PlainFirst, PlainThird};

    STATIC_EXPECT_TRUE(held[PlainFirst]);
    STATIC_EXPECT_FALSE(held[PlainSecond]);
    STATIC_EXPECT_TRUE(held[PlainThird]);
    STATIC_EXPECT_EQ(held.size(), ::std::size_t{2});
}

TEST(FlagsTest, RangeConceptsAndSize)
{
    static_assert(::std::bidirectional_iterator<flag_numbers::const_iterator>);

    // Only flags builds an iterator over a set: the owner-taking constructor is its own.
    static_assert(
        !::std::is_constructible_v<flag_numbers::const_iterator, flag_numbers const *, ::std::size_t>);
    static_assert(::std::ranges::bidirectional_range<flag_numbers>);
    static_assert(::std::ranges::sized_range<flag_numbers>);

    using enum flag_number;
    STATIC_EXPECT_TRUE(flag_numbers{}.size() == 0u);
    STATIC_EXPECT_TRUE(flag_numbers(One, Three).size() == 2u);
}

TEST(FlagsTest, IteratorDereferenceIsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(*::std::declval<flag_numbers::const_iterator const &>()));
}

TEST(FlagsTest, ForwardIteration)
{
    using enum flag_number;
    flag_numbers const f{One, Three};

    ::std::vector<flag_number> seen;
    for (flag_number const flag : f)
        seen.push_back(flag);

    ASSERT_EQ(seen.size(), 2u);
    EXPECT_EQ(seen[0], One); // ascending ordinal order
    EXPECT_EQ(seen[1], Three);
}

TEST(FlagsTest, ReverseIteration)
{
    using enum flag_number;
    flag_numbers const f{One, Three};

    ::std::vector<flag_number> seen;
    for (auto it = f.rbegin(); it != f.rend(); ++it)
        seen.push_back(*it);

    ASSERT_EQ(seen.size(), 2u);
    EXPECT_EQ(seen[0], Three);
    EXPECT_EQ(seen[1], One);
}

TEST(FlagsTest, ConstReverseIteratorsMatchReverseIterators)
{
    using enum flag_number;
    flag_numbers const f{One, Three};

    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(f.crbegin()), flag_numbers::const_reverse_iterator>));
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(f.crend()), flag_numbers::const_reverse_iterator>));
    EXPECT_EQ(f.crbegin(), f.rbegin());
    EXPECT_EQ(f.crend(), f.rend());
}

TEST(FlagsTest, IteratorBoundaries)
{
    using enum flag_number;

    flag_numbers const empty{};
    EXPECT_EQ(empty.begin(), empty.end()); // empty range
    EXPECT_EQ(empty.rbegin(), empty.rend());

    flag_numbers const single{Two};
    ASSERT_EQ(single.size(), 1u);
    EXPECT_EQ(*single.begin(), Two);
    EXPECT_EQ(::std::next(single.begin()), single.end());
    EXPECT_EQ(*single.rbegin(), Two); // single-element reverse
    EXPECT_EQ(::std::next(single.rbegin()), single.rend());
}

TEST(FlagsTest, BidirectionalIterator)
{
    using enum flag_number;
    flag_numbers const f{One, Two, Three};

    EXPECT_EQ(*::std::next(f.begin(), 2), Three);
    EXPECT_EQ(*::std::prev(f.end()), Three);
    EXPECT_EQ(::std::ranges::distance(f), 3);

    auto it = f.begin();
    ++it;
    EXPECT_EQ(*it, Two);
    --it;
    EXPECT_EQ(*it, One);
}

TEST(FlagsTest, ForwardIterationCrossesByteBoundary)
{
    using enum wide_flag;
    wide_flags const f{ByteEnd, ByteStart};

    ::std::vector<wide_flag> seen;
    for (wide_flag const flag : f)
        seen.push_back(flag);

    ASSERT_EQ(seen.size(), 2u);
    EXPECT_EQ(seen[0], ByteEnd);
    EXPECT_EQ(seen[1], ByteStart);
}

TEST(FlagsTest, ReverseIterationCrossesByteBoundary)
{
    using enum wide_flag;
    wide_flags const f{ByteEnd, ByteStart};

    ::std::vector<wide_flag> seen;
    for (auto it = f.rbegin(); it != f.rend(); ++it)
        seen.push_back(*it);

    ASSERT_EQ(seen.size(), 2u);
    EXPECT_EQ(seen[0], ByteStart);
    EXPECT_EQ(seen[1], ByteEnd);
}

TEST(FlagsTest, IterationSkipsBytesWithoutSetBits)
{
    using enum wide_flag;
    wide_flags const f{First, Far};

    ::std::vector<wide_flag> seen;
    for (wide_flag const flag : f)
        seen.push_back(flag);

    ASSERT_EQ(seen.size(), 2u);
    EXPECT_EQ(seen[0], First);
    EXPECT_EQ(seen[1], Far);
}

TEST(FlagsTest, SingleBitOnByteBoundaryIsReachedFromBothEnds)
{
    using enum wide_flag;

    wide_flags const at_byte_end{ByteEnd};
    EXPECT_EQ(*at_byte_end.begin(), ByteEnd);
    EXPECT_EQ(*at_byte_end.rbegin(), ByteEnd);
    EXPECT_EQ(::std::next(at_byte_end.begin()), at_byte_end.end());

    wide_flags const at_byte_start{ByteStart};
    EXPECT_EQ(*at_byte_start.begin(), ByteStart);
    EXPECT_EQ(*at_byte_start.rbegin(), ByteStart);
    EXPECT_EQ(::std::next(at_byte_start.begin()), at_byte_start.end());
}

TEST(FlagsTest, EmptyMultiByteMaskYieldsEmptyRange)
{
    wide_flags const f{};

    STATIC_EXPECT_EQ(wide_flags{}.size(), 0u);
    EXPECT_EQ(f.begin(), f.end());
    EXPECT_EQ(f.rbegin(), f.rend());
}

TEST(FlagsTest, FullMaskWithPartialLastByteStopsAtCapacity)
{
    using enum partial_flag;
    constexpr partial_flags full = every_ordinal_of<partial_flags>();

    STATIC_EXPECT_EQ(full.size(), 12u);
    EXPECT_EQ(::std::ranges::distance(full), 12);
    EXPECT_EQ(*full.begin(), First);
    EXPECT_EQ(*::std::prev(full.end()), PartialEnd);
}

TEST(FlagsTest, SizeCountsSetBitsInEveryByte)
{
    using enum wide_flag;

    constexpr wide_flags spread{First, ByteEnd, ByteStart, Far};
    STATIC_EXPECT_EQ(spread.size(), 4u);
    STATIC_EXPECT_EQ(every_ordinal_of<wide_flags>().size(), 24u);
    STATIC_EXPECT_EQ(wide_flags{Far}.size(), 1u);
}

TEST(FlagsTest, IterationRunsInConstantEvaluation)
{
    using enum wide_flag;

    auto const walk = [] {
        constexpr wide_flags f{ByteEnd, ByteStart, Far};
        ::std::array<wide_flag, 3> seen{};
        ::std::size_t index = 0;
        for (wide_flag const flag : f)
            seen[index++] = flag;
        return seen;
    };

    constexpr ::std::array expected{ByteEnd, ByteStart, Far};
    STATIC_EXPECT_TRUE(walk() == expected);
}

TEST(FlagsTest, ReverseIterationRunsInConstantEvaluation)
{
    using enum partial_flag;

    auto const walk_back = [] {
        constexpr partial_flags f{First, ByteEnd, ByteStart, PartialEnd};
        ::std::array<partial_flag, 4> seen{};
        ::std::size_t index = 0;
        for (auto it = f.rbegin(); it != f.rend(); ++it)
            seen[index++] = *it;
        return seen;
    };

    constexpr ::std::array expected{PartialEnd, ByteStart, ByteEnd, First};
    STATIC_EXPECT_TRUE(walk_back() == expected);
}
