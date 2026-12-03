#include <gtest_utils.h>

#include <scl/utility/flags.h>

#include <array>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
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

    // Values written as bit masks rather than as bit numbers, with an operator | of the caller.
    enum class mask_flag
    {
        Read = 1,
        Write = 2,
        Execute = 4,
    };

    using mask_flags = ::scl::flags<mask_flag, 8>;

    constexpr mask_flag operator|(mask_flag const left, mask_flag const right) noexcept
    {
        using raw = ::std::underlying_type_t<mask_flag>;
        return static_cast<mask_flag>(static_cast<raw>(left) | static_cast<raw>(right));
    }

    enum class alias_flag
    {
        First,
        Second,
        Again = Second,
    };

    using alias_flags = ::scl::flags<alias_flag, 4>;

    // Positions on the boundaries of 32-bit and of 64-bit words, and the last bit of a set
    // wider than two 64-bit words.
    enum class wide_flag
    {
        First = 0,
        HalfEnd = 31,
        HalfStart = 32,
        WordEnd = 63,
        WordStart = 64,
        Far = 129,
    };

    using wide_flags = ::scl::flags<wide_flag, 130>;

    // A set of more than eight words, and more than the 31 words size() sums in one pass.
    using long_flags = ::scl::flags<wide_flag, 2100>;

    // The enumerators of a 12-bit set, which takes part of one word.
    enum class partial_flag
    {
        First = 0,
        Seven = 7,
        Eight = 8,
        PartialEnd = 11,
    };

    using partial_flags = ::scl::flags<partial_flag, 12>;

    template <typename Type>
    concept flags_over = requires { typename ::scl::flags<Type>; } &&
        requires { ::scl::flags<Type>{}; };

    template <typename Set, typename Argument>
    concept braced_from = requires(Argument argument) { Set{argument}; };

    template <typename Argument>
    concept deduces_flags_from = requires(Argument argument) { ::scl::flags{argument}; };

    template <typename Set, typename Argument>
    concept subscript_takes = requires(Set set, Argument argument) { set[argument]; };

    template <typename Left, typename Right>
    concept union_of = requires(Left left, Right right) { left | right; };

    template <typename Set>
    concept three_way_comparable = requires(Set left, Set right) { left <=> right; };

    template <typename Set>
    concept less_comparable = requires(Set left, Set right) { left < right; };

    // The members that take a value of the enumeration, each called once by call_with.
    enum class member
    {
        constructor,
        subscript,
        contains,
        all_of,
        any_of,
        none_of,
        union_with,
        intersection_with,
        symmetric_difference_with,
        difference_with,
        compound_union,
        compound_intersection,
        compound_symmetric_difference,
        compound_difference,
        equal,
        equal_reversed,
        not_equal,
    };

    constexpr ::std::size_t member_count = static_cast<::std::size_t>(member::not_equal) + 1;

    template <typename Set, typename Set::enum_type Value>
    constexpr bool call_with(member const called)
    {
        Set held{};
        switch (called)
        {
        case member::constructor:
            return Set{Value}.any();
        case member::subscript:
            return held[Value];
        case member::contains:
            return held.contains(Value);
        case member::all_of:
            return held.all_of(Value);
        case member::any_of:
            return held.any_of(Value);
        case member::none_of:
            return held.none_of(Value);
        case member::union_with:
            return (held | Value).any();
        case member::intersection_with:
            return (held & Value).any();
        case member::symmetric_difference_with:
            return (held ^ Value).any();
        case member::difference_with:
            return (held - Value).any();
        case member::compound_union:
            return (held |= Value).any();
        case member::compound_intersection:
            return (held &= Value).any();
        case member::compound_symmetric_difference:
            return (held ^= Value).any();
        case member::compound_difference:
            return (held -= Value).any();
        case member::equal:
            return held == Value;
        case member::equal_reversed:
            return Value == held;
        case member::not_equal:
            return held != Value;
        }
        return false;
    }

    template <typename Set, typename Set::enum_type Value, member Called>
    concept constant_call =
        requires { typename ::std::bool_constant<(call_with<Set, Value>(Called), true)>; };

    // Each member is checked in an instantiation of its own.
    template <bool Compiles, typename Set, typename Set::enum_type Value>
    void expect_every_member_in_constant_evaluation()
    {
        [&]<::std::size_t... Index>(::std::index_sequence<Index...>) {
            ([&] {
                constexpr member called = static_cast<member>(Index);
                static_assert(constant_call<Set, Value, called> == Compiles);
                EXPECT_EQ((constant_call<Set, Value, called>), Compiles) << "member " << Index;
            }(), ...);
        }(::std::make_index_sequence<member_count>{});
    }

    // A call that receives a value out of range throws std::out_of_range, and ends the program
    // through std::abort() where SCL_HAS_EXCEPTIONS is 0.
    template <typename Call>
    void expect_rejected(char const * const called, [[maybe_unused]] Call call)
    {
        SCOPED_TRACE(called);
#if SCL_HAS_EXCEPTIONS
        EXPECT_THROW(call(), ::std::out_of_range);
#elif GTEST_HAS_DEATH_TEST && defined(_WIN32)
        // std::abort() ends a Windows process with the exit code 3.
        EXPECT_EXIT(call(), ::testing::ExitedWithCode(3), "");
#elif GTEST_HAS_DEATH_TEST
        EXPECT_EXIT(call(), ::testing::KilledBySignal(SIGABRT), "");
#else
        GTEST_SKIP() << "no exceptions and no death tests in this build";
#endif
    }

    template <typename Set, typename Value>
    void expect_every_member_rejects(Set const held, Value const value)
    {
        expect_rejected("constructor", [&] { ::std::ignore = Set(value); });
        expect_rejected("operator[]", [&] { ::std::ignore = held[value]; });
        expect_rejected("contains", [&] { ::std::ignore = held.contains(value); });
        expect_rejected("all_of", [&] { ::std::ignore = held.all_of(value); });
        expect_rejected("any_of", [&] { ::std::ignore = held.any_of(value); });
        expect_rejected("none_of", [&] { ::std::ignore = held.none_of(value); });
        expect_rejected("operator|", [&] { ::std::ignore = held | value; });
        expect_rejected("operator&", [&] { ::std::ignore = held & value; });
        expect_rejected("operator^", [&] { ::std::ignore = held ^ value; });
        expect_rejected("operator-", [&] { ::std::ignore = held - value; });
        expect_rejected("operator|=", [&] {
            Set target = held;
            target |= value;
        });
        expect_rejected("operator&=", [&] {
            Set target = held;
            target &= value;
        });
        expect_rejected("operator^=", [&] {
            Set target = held;
            target ^= value;
        });
        expect_rejected("operator-=", [&] {
            Set target = held;
            target -= value;
        });
        expect_rejected("operator==", [&] { ::std::ignore = held == value; });
        expect_rejected("operator== reversed", [&] { ::std::ignore = value == held; });
        expect_rejected("operator!=", [&] { ::std::ignore = held != value; });
    }

    template <typename Flags>
    constexpr Flags every_ordinal_of()
    {
        Flags result;
        for (::std::size_t ordinal = 0; ordinal < Flags::capacity(); ++ordinal)
            result |= static_cast<Flags::enum_type>(ordinal);
        return result;
    }

    template <typename Set>
    ::std::vector<typename Set::value_type> forward_values(Set const & set)
    {
        ::std::vector<typename Set::value_type> seen;
        for (typename Set::value_type const value : set)
            seen.push_back(value);
        return seen;
    }

    template <typename Set>
    ::std::vector<typename Set::value_type> reverse_values(Set const & set)
    {
        ::std::vector<typename Set::value_type> seen;
        for (auto it = set.rbegin(); it != set.rend(); ++it)
            seen.push_back(*it);
        return seen;
    }
} // namespace

// ---------------------------------------------------------------------------------------------
// Template parameters
// ---------------------------------------------------------------------------------------------

TEST(FlagsEnum, AcceptsAScopedEnumeration) { STATIC_EXPECT_TRUE(flags_over<flag_number>); }

TEST(FlagsEnum, AcceptsAnUnscopedEnumeration) { STATIC_EXPECT_TRUE(flags_over<plain_flag>); }

TEST(FlagsEnum, RejectsAnIntegerType) { STATIC_EXPECT_FALSE(flags_over<int>); }

TEST(FlagsEnum, RejectsAConstEnumeration) { STATIC_EXPECT_FALSE(flags_over<flag_number const>); }

TEST(FlagsEnum, RejectsAVolatileEnumeration)
{
    STATIC_EXPECT_FALSE(flags_over<flag_number volatile>);
}

TEST(FlagsEnum, RejectsAConstVolatileEnumeration)
{
    STATIC_EXPECT_FALSE(flags_over<flag_number const volatile>);
}

TEST(FlagsCapacity, ReturnsThirtyTwoForTheDefaultWidth)
{
    STATIC_EXPECT_EQ(flag_numbers::capacity(), 32u);
}

TEST(FlagsCapacity, ReturnsTheGivenWidth) { STATIC_EXPECT_EQ(flag_pairs::capacity(), 2u); }

TEST(FlagsCapacity, ReturnsSizeType)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(flag_numbers::capacity()), flag_numbers::size_type>));
}

TEST(FlagsCapacity, IsNoexcept) { STATIC_EXPECT_TRUE(noexcept(flag_numbers::capacity())); }

namespace
{
    constexpr bool wide_size_type = ::std::numeric_limits<::std::size_t>::digits >= 64;

    // No enumerator, so a set of any width meets the requirement on the enumeration.
    enum class bare_flag : unsigned
    {
    };
} // namespace

TEST(FlagsLayout, TakesOneWordOfThirtyTwoBitsUpToThirtyTwoValues)
{
    STATIC_EXPECT_EQ(sizeof(::scl::flags<bare_flag, 1>), sizeof(::std::uint32_t));
    STATIC_EXPECT_EQ(alignof(::scl::flags<bare_flag, 1>), alignof(::std::uint32_t));
    STATIC_EXPECT_EQ(sizeof(::scl::flags<bare_flag, 32>), sizeof(::std::uint32_t));
    STATIC_EXPECT_EQ(alignof(::scl::flags<bare_flag, 32>), alignof(::std::uint32_t));
}

TEST(FlagsLayout, TakesWordsOfTheWidthOfSizeTPastThirtyTwoValues)
{
    constexpr ::std::size_t word = wide_size_type ? sizeof(::std::uint64_t) : sizeof(::std::uint32_t);
    constexpr ::std::size_t alignment = wide_size_type ? alignof(::std::uint64_t) : alignof(::std::uint32_t);
    STATIC_EXPECT_EQ(sizeof(::scl::flags<bare_flag, 33>), wide_size_type ? word : 2 * word);
    STATIC_EXPECT_EQ(sizeof(::scl::flags<bare_flag, 64>), wide_size_type ? word : 2 * word);
    STATIC_EXPECT_EQ(sizeof(::scl::flags<bare_flag, 65>), wide_size_type ? 2 * word : 3 * word);
    STATIC_EXPECT_EQ(sizeof(::scl::flags<bare_flag, 130>), wide_size_type ? 3 * word : 5 * word);
    STATIC_EXPECT_EQ(alignof(::scl::flags<bare_flag, 33>), alignment);
    STATIC_EXPECT_EQ(alignof(::scl::flags<bare_flag, 130>), alignment);
}

// ---------------------------------------------------------------------------------------------
// Requirement on the enumeration
// ---------------------------------------------------------------------------------------------

namespace
{
    enum class beyond_the_width
    {
        Far = 40,
    };

    // An alias declaration does not instantiate the class template, so the enumerator beyond
    // the width breaks no build here.
    using beyond_the_width_flags = ::scl::flags<beyond_the_width, 2>;

    enum class defined_later : int;

    // The class template is instantiated here, before the enumerators exist.
    constexpr ::std::size_t defined_later_capacity = ::scl::flags<defined_later, 2>::capacity();

    enum class defined_later : int
    {
        Far = 40,
    };
} // namespace

TEST(FlagsRequirement, AliasDeclarationChecksNothing)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<beyond_the_width_flags, ::scl::flags<beyond_the_width, 2>>));
}

TEST(FlagsRequirement, EnumeratorsDefinedAfterTheInstantiationAreNotChecked)
{
    STATIC_EXPECT_EQ(defined_later_capacity, 2u);
    STATIC_EXPECT_EQ((::scl::flags<defined_later, 2>::capacity()), 2u);
}

// ---------------------------------------------------------------------------------------------
// Member types
// ---------------------------------------------------------------------------------------------

TEST(FlagsMemberTypes, EnumTypeNamesTheEnumeration)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::enum_type, flag_number>));
}

TEST(FlagsMemberTypes, ValueTypeNamesTheEnumeration)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::value_type, flag_number>));
}

TEST(FlagsMemberTypes, SizeTypeNamesSizeT)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::size_type, ::std::size_t>));
}

TEST(FlagsMemberTypes, DifferenceTypeNamesPtrdiffT)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::difference_type, ::std::ptrdiff_t>));
}

TEST(FlagsMemberTypes, IteratorAndConstIteratorAreOneType)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::iterator, flag_numbers::const_iterator>));
}

TEST(FlagsMemberTypes, ReverseIteratorReversesTheConstIterator)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<
        flag_numbers::reverse_iterator, ::std::reverse_iterator<flag_numbers::const_iterator>>));
}

TEST(FlagsMemberTypes, ConstReverseIteratorIsTheReverseIterator)
{
    STATIC_EXPECT_TRUE(
        (::std::is_same_v<flag_numbers::const_reverse_iterator, flag_numbers::reverse_iterator>));
}

// ---------------------------------------------------------------------------------------------
// Bit of a value
// ---------------------------------------------------------------------------------------------

TEST(FlagsBitOfAValue, ValueOfTheEnumeratorNumbersItsBit)
{
    constexpr mask_flags held{mask_flag::Read, mask_flag::Write, mask_flag::Execute};

    STATIC_EXPECT_EQ(held.size(), 3u);
    STATIC_EXPECT_FALSE(held[static_cast<mask_flag>(0)]);
    STATIC_EXPECT_FALSE(held[static_cast<mask_flag>(3)]);
    STATIC_EXPECT_TRUE(held[static_cast<mask_flag>(4)]);
}

TEST(FlagsBitOfAValue, EnumeratorsOfEqualValueShareOneBit)
{
    constexpr alias_flags held{alias_flag::Second, alias_flag::Again};

    STATIC_EXPECT_EQ(held.size(), 1u);
    STATIC_EXPECT_TRUE(held[alias_flag::Again]);
}

TEST(FlagsBitOfAValue, AcceptsAValueWithoutAnEnumeratorInRange)
{
    constexpr flag_number unnamed = static_cast<flag_number>(5);
    constexpr flag_numbers held{unnamed};

    STATIC_EXPECT_TRUE(held.contains(unnamed));
    STATIC_EXPECT_EQ(held.size(), 1u);
}

TEST(FlagsBitOfAValue, AcceptsTheLastBitOfTheWidth)
{
    constexpr flag_numbers held{static_cast<flag_number>(31)};

    STATIC_EXPECT_TRUE(held.contains(static_cast<flag_number>(31)));
}

// ---------------------------------------------------------------------------------------------
// Value out of range
// ---------------------------------------------------------------------------------------------

namespace
{
    enum class signed_flag : int
    {
        Zero,
        One,
    };

    using signed_flags = ::scl::flags<signed_flag, 2>;

    enum class big_flag : ::std::int64_t
    {
        Low = 1,
    };

    using big_flags = ::scl::flags<big_flag>;

    constexpr big_flag beyond_thirty_two_bits = static_cast<big_flag>((::std::int64_t{1} << 32) | 1);
    constexpr big_flag negative_beyond_thirty_two_bits = static_cast<big_flag>(
        -(::std::int64_t{1} << 32) + 1);

#if defined(__SIZEOF_INT128__)
    __extension__ using int128_value = __int128;

    enum class huge_flag : int128_value
    {
        Low = 1,
    };

    using huge_flags = ::scl::flags<huge_flag>;

    constexpr huge_flag beyond_sixty_four_bits = static_cast<huge_flag>((int128_value{1} << 64) | 1);
    constexpr huge_flag negative_beyond_sixty_four_bits = static_cast<huge_flag>(
        -(int128_value{1} << 64) + 1);
#endif
} // namespace

TEST(FlagsValueOutOfRangeDeathTest, EveryMemberRejectsAValueEqualToTheWidth)
{
    expect_every_member_rejects(flag_pairs{flag_pair::One}, beyond_pair);
}

TEST(FlagsValueOutOfRangeDeathTest, EveryMemberRejectsAValueInTheLastWordBeyondTheWidth)
{
    expect_every_member_rejects(partial_flags{partial_flag::First}, static_cast<partial_flag>(13));
}

TEST(FlagsValueOutOfRangeDeathTest, EveryMemberOfASetOfSeveralWordsRejectsAValueEqualToTheWidth)
{
    expect_every_member_rejects(wide_flags{wide_flag::First}, static_cast<wide_flag>(130));
}

TEST(FlagsValueOutOfRangeDeathTest, EveryMemberRejectsANegativeValue)
{
    expect_every_member_rejects(signed_flags{signed_flag::One}, static_cast<signed_flag>(-1));
}

TEST(FlagsValueOutOfRangeDeathTest, EveryMemberRejectsAValueBeyondThirtyTwoBits)
{
    expect_every_member_rejects(big_flags{big_flag::Low}, beyond_thirty_two_bits);
}

TEST(FlagsValueOutOfRangeDeathTest, EveryMemberRejectsANegativeValueBeyondThirtyTwoBits)
{
    expect_every_member_rejects(big_flags{big_flag::Low}, negative_beyond_thirty_two_bits);
}

#if defined(__SIZEOF_INT128__)
TEST(FlagsValueOutOfRangeDeathTest, EveryMemberRejectsAValueBeyondSixtyFourBits)
{
    expect_every_member_rejects(huge_flags{huge_flag::Low}, beyond_sixty_four_bits);
}

TEST(FlagsValueOutOfRangeDeathTest, EveryMemberRejectsANegativeValueBeyondSixtyFourBits)
{
    expect_every_member_rejects(huge_flags{huge_flag::Low}, negative_beyond_sixty_four_bits);
}
#endif

TEST(FlagsValueOutOfRangeDeathTest, AllOfRejectsALaterValueAfterAnEarlierOneDecides)
{
    flag_pairs const held{flag_pair::One};

    expect_rejected("all_of", [&] { ::std::ignore = held.all_of(flag_pair::Two, beyond_pair); });
}

TEST(FlagsValueOutOfRangeDeathTest, AnyOfRejectsALaterValueAfterAnEarlierOneDecides)
{
    flag_pairs const held{flag_pair::One};

    expect_rejected("any_of", [&] { ::std::ignore = held.any_of(flag_pair::One, beyond_pair); });
}

TEST(FlagsValueOutOfRangeDeathTest, NoneOfRejectsALaterValueAfterAnEarlierOneDecides)
{
    flag_pairs const held{flag_pair::One};

    expect_rejected("none_of", [&] { ::std::ignore = held.none_of(flag_pair::One, beyond_pair); });
}

TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberAcceptsAValueInRange)
{
    expect_every_member_in_constant_evaluation<true, flag_pairs, flag_pair::Two>();
    expect_every_member_in_constant_evaluation<true, partial_flags, partial_flag::PartialEnd>();
    expect_every_member_in_constant_evaluation<true, wide_flags, wide_flag::Far>();
    expect_every_member_in_constant_evaluation<true, signed_flags, signed_flag::One>();
    expect_every_member_in_constant_evaluation<true, big_flags, big_flag::Low>();
#if defined(__SIZEOF_INT128__)
    expect_every_member_in_constant_evaluation<true, huge_flags, huge_flag::Low>();
#endif
}

TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberRejectsAValueEqualToTheWidth)
{
    expect_every_member_in_constant_evaluation<false, flag_pairs, beyond_pair>();
}

TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberRejectsAValueInTheLastWordBeyondTheWidth)
{
    expect_every_member_in_constant_evaluation<false, partial_flags, static_cast<partial_flag>(13)>();
}

TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberOfASetOfSeveralWordsRejectsAValueEqualToTheWidth)
{
    expect_every_member_in_constant_evaluation<false, wide_flags, static_cast<wide_flag>(130)>();
}

TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberRejectsANegativeValue)
{
    expect_every_member_in_constant_evaluation<false, signed_flags, static_cast<signed_flag>(-1)>();
}

TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberRejectsAValueBeyondThirtyTwoBits)
{
    expect_every_member_in_constant_evaluation<false, big_flags, beyond_thirty_two_bits>();
}

TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberRejectsANegativeValueBeyondThirtyTwoBits)
{
    expect_every_member_in_constant_evaluation<false, big_flags, negative_beyond_thirty_two_bits>();
}

#if defined(__SIZEOF_INT128__)
TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberRejectsAValueBeyondSixtyFourBits)
{
    expect_every_member_in_constant_evaluation<false, huge_flags, beyond_sixty_four_bits>();
}

TEST(FlagsValueOutOfRangeInConstantEvaluation, EveryMemberRejectsANegativeValueBeyondSixtyFourBits)
{
    expect_every_member_in_constant_evaluation<false, huge_flags, negative_beyond_sixty_four_bits>();
}
#endif

// ---------------------------------------------------------------------------------------------
// Construction
// ---------------------------------------------------------------------------------------------

TEST(FlagsDefaultConstructor, BuildsAnEmptySet) { STATIC_EXPECT_TRUE(flag_numbers().empty()); }

TEST(FlagsDefaultConstructor, EmptyBracesBuildAnEmptySet)
{
    STATIC_EXPECT_TRUE(flag_numbers{}.empty());
}

TEST(FlagsDefaultConstructor, IsNoexcept)
{
    STATIC_EXPECT_TRUE(::std::is_nothrow_default_constructible_v<flag_numbers>);
}

TEST(FlagsValueConstructor, BuildsTheSetOfTheGivenValues)
{
    constexpr flag_numbers held{flag_number::One, flag_number::Three};

    STATIC_EXPECT_TRUE(held.contains(flag_number::One));
    STATIC_EXPECT_FALSE(held.contains(flag_number::Two));
    STATIC_EXPECT_TRUE(held.contains(flag_number::Three));
}

TEST(FlagsValueConstructor, OrderOfTheValuesDoesNotMatter)
{
    STATIC_EXPECT_TRUE(
        flag_numbers(flag_number::One, flag_number::Two) ==
        flag_numbers(flag_number::Two, flag_number::One));
}

TEST(FlagsValueConstructor, RepeatedValueIsHeldOnce)
{
    STATIC_EXPECT_EQ(flag_numbers(flag_number::One, flag_number::One).size(), 1u);
}

TEST(FlagsValueConstructor, RejectsAnInteger)
{
    STATIC_EXPECT_FALSE((braced_from<flag_numbers, int>));
}

TEST(FlagsValueConstructor, RejectsAValueOfAnotherEnumeration)
{
    STATIC_EXPECT_FALSE((braced_from<flag_numbers, flag_pair>));
}

TEST(FlagsValueConstructor, DoesNotDeduceTheEnumeration)
{
    STATIC_EXPECT_FALSE(deduces_flags_from<flag_number>);
}

TEST(FlagsValueConstructor, ConvertsOneValueImplicitly)
{
    STATIC_EXPECT_TRUE((::std::is_convertible_v<flag_number, flag_numbers>));
}

TEST(FlagsValueConstructor, PipeOfUnscopedEnumeratorsYieldsAnIntegerNoSetTakes)
{
    STATIC_EXPECT_TRUE(::std::is_integral_v<decltype(PlainFirst | PlainSecond)>);
    STATIC_EXPECT_FALSE((braced_from<plain_flags, decltype(PlainFirst | PlainSecond)>));
}

TEST(FlagsValueConstructor, PipeOfTheCallerYieldsOneValue)
{
    constexpr mask_flags held{mask_flag::Read | mask_flag::Write};

    STATIC_EXPECT_EQ(held.size(), 1u);
    STATIC_EXPECT_TRUE(held.contains(static_cast<mask_flag>(3)));
}

TEST(FlagsValueConstructor, UnscopedEnumerationHoldsItsValues)
{
    constexpr plain_flags held{PlainFirst, PlainThird};

    STATIC_EXPECT_TRUE(held[PlainFirst]);
    STATIC_EXPECT_FALSE(held[PlainSecond]);
    STATIC_EXPECT_TRUE(held[PlainThird]);
}

// ---------------------------------------------------------------------------------------------
// Queries
// ---------------------------------------------------------------------------------------------

TEST(FlagsSubscript, ReturnsTrueForAHeldValue)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::One}[flag_number::One]);
}

TEST(FlagsSubscript, ReturnsFalseForAValueNotHeld)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One}[flag_number::Two]);
}

TEST(FlagsSubscript, TakesNoInteger)
{
    STATIC_EXPECT_TRUE((subscript_takes<plain_flags, plain_flag>));
    STATIC_EXPECT_FALSE((subscript_takes<plain_flags, int>));
}

TEST(FlagsContains, ReturnsTrueForAHeldValue)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::Three}.contains(flag_number::Three));
}

TEST(FlagsContains, ReturnsFalseForAValueNotHeld)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::Three}.contains(flag_number::Two));
}

TEST(FlagsAllOfValues, ReturnsTrueWhenEveryValueIsHeld)
{
    STATIC_EXPECT_TRUE(
        flag_numbers(flag_number::One, flag_number::Two).all_of(flag_number::One, flag_number::Two));
}

TEST(FlagsAllOfValues, ReturnsFalseWhenAValueIsNotHeld)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One}.all_of(flag_number::One, flag_number::Two));
}

TEST(FlagsAllOfValues, ReturnsTrueWithoutArguments) { STATIC_EXPECT_TRUE(flag_numbers{}.all_of()); }

TEST(FlagsAllOfValues, ReturnsTrueWhenTheLastValueOfTheWidthIsHeld)
{
    constexpr auto low = static_cast<bare_flag>(0);
    constexpr auto top32 = static_cast<bare_flag>(31);
    constexpr auto top64 = static_cast<bare_flag>(63);

    STATIC_EXPECT_TRUE((::scl::flags<bare_flag, 32>{low, top32}.all_of(low, top32)));
    STATIC_EXPECT_TRUE((::scl::flags<bare_flag, 64>{low, top64}.all_of(low, top64)));
}

TEST(FlagsAllOfValues, ReturnsFalseWhenTheLastValueOfTheWidthIsMissing)
{
    constexpr auto low = static_cast<bare_flag>(0);
    constexpr auto top32 = static_cast<bare_flag>(31);
    constexpr auto top64 = static_cast<bare_flag>(63);

    STATIC_EXPECT_FALSE((::scl::flags<bare_flag, 32>{low}.all_of(low, top32)));
    STATIC_EXPECT_FALSE((::scl::flags<bare_flag, 64>{low}.all_of(low, top64)));
}

TEST(FlagsAllOfValues, ReturnsTrueForValuesInSeveralWords)
{
    STATIC_EXPECT_TRUE(
        wide_flags(wide_flag::First, wide_flag::Far).all_of(wide_flag::First, wide_flag::Far));
}

TEST(FlagsAllOfValues, ReturnsFalseForAValueMissingInALaterWord)
{
    STATIC_EXPECT_FALSE(wide_flags{wide_flag::First}.all_of(wide_flag::First, wide_flag::Far));
}

TEST(FlagsAllOfValues, ReturnsFalseForAValueMissingInTheFirstWord)
{
    STATIC_EXPECT_FALSE(wide_flags{wide_flag::Far}.all_of(wide_flag::First, wide_flag::Far));
}

TEST(FlagsAnyOfValues, ReturnsTrueWhenOneValueIsHeld)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::One}.any_of(flag_number::Three, flag_number::One));
}

TEST(FlagsAnyOfValues, ReturnsFalseWhenNoValueIsHeld)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One}.any_of(flag_number::Two, flag_number::Three));
}

TEST(FlagsAnyOfValues, ReturnsFalseWithoutArguments)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One}.any_of());
}

TEST(FlagsAnyOfValues, ReturnsTrueWhenTheLastValueOfTheWidthIsHeld)
{
    constexpr auto low = static_cast<bare_flag>(0);
    constexpr auto top32 = static_cast<bare_flag>(31);
    constexpr auto top64 = static_cast<bare_flag>(63);

    STATIC_EXPECT_TRUE((::scl::flags<bare_flag, 32>{top32}.any_of(low, top32)));
    STATIC_EXPECT_TRUE((::scl::flags<bare_flag, 64>{top64}.any_of(low, top64)));
}

TEST(FlagsAnyOfValues, ReturnsFalseWhenTheLastValueOfTheWidthIsMissing)
{
    constexpr auto low = static_cast<bare_flag>(0);
    constexpr auto top32 = static_cast<bare_flag>(31);
    constexpr auto top64 = static_cast<bare_flag>(63);

    STATIC_EXPECT_FALSE((::scl::flags<bare_flag, 32>{low}.any_of(top32)));
    STATIC_EXPECT_FALSE((::scl::flags<bare_flag, 64>{low}.any_of(top64)));
}

TEST(FlagsAnyOfValues, ReturnsTrueForAValueInALaterWord)
{
    STATIC_EXPECT_TRUE(wide_flags{wide_flag::Far}.any_of(wide_flag::First, wide_flag::Far));
}

TEST(FlagsAnyOfValues, ReturnsTrueForAValueInTheFirstWord)
{
    STATIC_EXPECT_TRUE(wide_flags{wide_flag::First}.any_of(wide_flag::First, wide_flag::Far));
}

TEST(FlagsAnyOfValues, ReturnsFalseForValuesNotHeldInSeveralWords)
{
    STATIC_EXPECT_FALSE(wide_flags{wide_flag::WordStart}.any_of(wide_flag::First, wide_flag::Far));
}

TEST(FlagsNoneOfValues, ReturnsTrueWhenNoValueIsHeld)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::One}.none_of(flag_number::Two, flag_number::Three));
}

TEST(FlagsNoneOfValues, ReturnsFalseWhenOneValueIsHeld)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One}.none_of(flag_number::Three, flag_number::One));
}

TEST(FlagsNoneOfValues, ReturnsTrueWithoutArguments)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::One}.none_of());
}

TEST(FlagsAllOfSet, ReturnsTrueForAProperSubset)
{
    STATIC_EXPECT_TRUE(
        flag_numbers(flag_number::One, flag_number::Two).all_of(flag_numbers{flag_number::One}));
}

TEST(FlagsAllOfSet, ReturnsTrueForAnEqualSet)
{
    constexpr flag_numbers held{flag_number::One, flag_number::Two};

    STATIC_EXPECT_TRUE(held.all_of(held));
}

TEST(FlagsAllOfSet, ReturnsTrueForTheEmptySet)
{
    STATIC_EXPECT_TRUE(flag_numbers{}.all_of(flag_numbers{}));
}

TEST(FlagsAllOfSet, ReturnsFalseWhenTheOtherSetHoldsMore)
{
    STATIC_EXPECT_FALSE(
        flag_numbers{flag_number::One}.all_of(flag_numbers(flag_number::One, flag_number::Three)));
}

TEST(FlagsAllOfSet, ReturnsFalseForAValueMissingInALaterWord)
{
    STATIC_EXPECT_FALSE(wide_flags{wide_flag::First}.all_of(wide_flags(wide_flag::First, wide_flag::Far)));
}

TEST(FlagsAllOfSet, ReturnsTrueForASubsetSpanningSeveralWords)
{
    constexpr wide_flags held{wide_flag::First, wide_flag::WordStart, wide_flag::Far};

    STATIC_EXPECT_TRUE(held.all_of(wide_flags(wide_flag::First, wide_flag::Far)));
}

TEST(FlagsAllOfSet, ReturnsFalseForAValueMissingInTheFirstWord)
{
    STATIC_EXPECT_FALSE(wide_flags{wide_flag::Far}.all_of(wide_flags(wide_flag::First, wide_flag::Far)));
}

TEST(FlagsAllOfSet, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.all_of(flag_numbers{})));
}

TEST(FlagsAnyOfSet, ReturnsTrueForIntersectingSets)
{
    STATIC_EXPECT_TRUE(flag_numbers(flag_number::One, flag_number::Two)
            .any_of(flag_numbers(flag_number::Two, flag_number::Three)));
}

TEST(FlagsAnyOfSet, ReturnsFalseForDisjointSets)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One}.any_of(flag_numbers{flag_number::Three}));
}

TEST(FlagsAnyOfSet, ReturnsTrueForAnIntersectionInALaterWord)
{
    STATIC_EXPECT_TRUE(wide_flags(wide_flag::First, wide_flag::Far).any_of(wide_flags{wide_flag::Far}));
}

TEST(FlagsAnyOfSet, ReturnsFalseForSetsDisjointInEveryWord)
{
    STATIC_EXPECT_FALSE(wide_flags(wide_flag::First, wide_flag::Far)
            .any_of(wide_flags(wide_flag::HalfStart, wide_flag::WordStart)));
}

TEST(FlagsAnyOfSet, ReturnsTrueForAnIntersectionInTheFirstWord)
{
    STATIC_EXPECT_TRUE(wide_flags(wide_flag::First, wide_flag::Far).any_of(wide_flags{wide_flag::First}));
}

TEST(FlagsAnyOfSet, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.any_of(flag_numbers{})));
}

TEST(FlagsNoneOfSet, ReturnsTrueForDisjointSets)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::One}.none_of(flag_numbers{flag_number::Three}));
}

TEST(FlagsNoneOfSet, ReturnsFalseForIntersectingSets)
{
    STATIC_EXPECT_FALSE(flag_numbers(flag_number::One, flag_number::Two)
            .none_of(flag_numbers(flag_number::Two, flag_number::Three)));
}

TEST(FlagsNoneOfSet, ReturnsFalseForAnIntersectionInALaterWord)
{
    STATIC_EXPECT_FALSE(wide_flags(wide_flag::First, wide_flag::Far).none_of(wide_flags{wide_flag::Far}));
}

TEST(FlagsNoneOfSet, ReturnsFalseForAnIntersectionInTheFirstWord)
{
    STATIC_EXPECT_FALSE(wide_flags(wide_flag::First, wide_flag::Far).none_of(wide_flags{wide_flag::First}));
}

TEST(FlagsNoneOfSet, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.none_of(flag_numbers{})));
}

TEST(FlagsAny, ReturnsTrueForASetHoldingAValue)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::Two}.any());
}

TEST(FlagsAny, ReturnsFalseForTheEmptySet) { STATIC_EXPECT_FALSE(flag_numbers{}.any()); }

TEST(FlagsAny, ReturnsTrueForAValueBeyondTheFirstWord)
{
    STATIC_EXPECT_TRUE(wide_flags{wide_flag::Far}.any());
}

TEST(FlagsAny, IsNoexcept) { STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.any())); }

TEST(FlagsAny, ReturnsTrueForTheLastValueOfALongSet)
{
    STATIC_EXPECT_TRUE(long_flags{static_cast<wide_flag>(2099)}.any());
}

TEST(FlagsAny, ReturnsTrueForTheFirstValueOfALongSet)
{
    STATIC_EXPECT_TRUE(long_flags{static_cast<wide_flag>(0)}.any());
}

TEST(FlagsAny, ReturnsFalseForAnEmptyLongSet) { STATIC_EXPECT_FALSE(long_flags{}.any()); }

TEST(FlagsNone, ReturnsFalseForTheLastValueOfALongSet)
{
    STATIC_EXPECT_FALSE(long_flags{static_cast<wide_flag>(2099)}.none());
}

TEST(FlagsNone, ReturnsTrueForTheEmptySet) { STATIC_EXPECT_TRUE(flag_numbers{}.none()); }

TEST(FlagsNone, ReturnsFalseForASetHoldingAValue)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::Two}.none());
}

TEST(FlagsNone, IsNoexcept) { STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.none())); }

TEST(FlagsEmpty, ReturnsTrueForASetWhoseValuesWereRemoved)
{
    STATIC_EXPECT_TRUE((flag_numbers{flag_number::One} - flag_number::One).empty());
}

TEST(FlagsEmpty, ReturnsFalseForASetHoldingAValue)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One}.empty());
}

TEST(FlagsEmpty, IsNoexcept) { STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.empty())); }

TEST(FlagsOperatorBool, ConvertsASetHoldingAValueToTrue)
{
    STATIC_EXPECT_TRUE(static_cast<bool>(flag_numbers{flag_number::One}));
}

TEST(FlagsOperatorBool, ConvertsTheEmptySetToFalse)
{
    STATIC_EXPECT_FALSE(static_cast<bool>(flag_numbers{}));
}

TEST(FlagsOperatorBool, DoesNotConvertImplicitly)
{
    STATIC_EXPECT_FALSE((::std::is_convertible_v<flag_numbers, bool>));
}

TEST(FlagsOperatorBool, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(static_cast<bool>(flag_numbers{})));
}

TEST(FlagsSize, ReturnsZeroForTheEmptySet) { STATIC_EXPECT_EQ(flag_numbers{}.size(), 0u); }

TEST(FlagsSize, CountsTheHeldValues)
{
    STATIC_EXPECT_EQ(flag_numbers(flag_number::One, flag_number::Three).size(), 2u);
}

TEST(FlagsSize, CountsTheValuesOnEveryWordBoundary)
{
    constexpr wide_flags spread{wide_flag::First, wide_flag::HalfEnd, wide_flag::HalfStart,
        wide_flag::WordEnd, wide_flag::WordStart, wide_flag::Far};

    STATIC_EXPECT_EQ(spread.size(), 6u);
}

TEST(FlagsSize, CountsEveryBitOfAFullSet)
{
    STATIC_EXPECT_EQ(every_ordinal_of<wide_flags>().size(), 130u);
}

TEST(FlagsSize, CountsEveryBitOfALongSet)
{
    STATIC_EXPECT_EQ(every_ordinal_of<long_flags>().size(), 2100u);
}

TEST(FlagsSize, CountsEveryBitOfAPartialWord)
{
    STATIC_EXPECT_EQ(every_ordinal_of<partial_flags>().size(), 12u);
}

TEST(FlagsSize, ReturnsSizeType)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(flag_numbers{}.size()), flag_numbers::size_type>));
}

TEST(FlagsSize, IsNoexcept) { STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.size())); }

TEST(FlagsWidthZero, HoldsNoValue)
{
    STATIC_EXPECT_FALSE((::scl::flags<bare_flag, 0>{}.any()));
    STATIC_EXPECT_TRUE((::scl::flags<bare_flag, 0>{}.none()));
    STATIC_EXPECT_EQ((::scl::flags<bare_flag, 0>{}.size()), 0u);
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
namespace
{
    enum class gapped
    {
        First = 0,
        Second = 3,
        Again = 3,
        Last = 9,
    };

    using gapped_flags = ::scl::flags<gapped, 16>;
} // namespace

TEST(FlagsAll, HoldsTheValueOfEveryEnumerator)
{
    STATIC_EXPECT_TRUE(gapped_flags::all() == gapped_flags(gapped::First, gapped::Second, gapped::Last));
}

TEST(FlagsAll, EnumeratorsOfEqualValueShareOneBit)
{
    STATIC_EXPECT_EQ(gapped_flags::all().size(), 3u);
}

TEST(FlagsAll, HoldsNoValueWithoutAnEnumerator)
{
    STATIC_EXPECT_FALSE(gapped_flags::all()[static_cast<gapped>(5)]);
}

TEST(FlagsAll, IsNoexcept) { STATIC_EXPECT_TRUE(noexcept(gapped_flags::all())); }

TEST(FlagsComplement, HoldsTheEnumeratorsTheSetLacks)
{
    STATIC_EXPECT_TRUE(
        ~flag_numbers{flag_number::One} == flag_numbers(flag_number::Two, flag_number::Three));
}

TEST(FlagsComplement, OfTheEmptySetIsAll)
{
    STATIC_EXPECT_TRUE(~flag_numbers{} == flag_numbers::all());
}

TEST(FlagsComplement, OfAllIsTheEmptySet)
{
    STATIC_EXPECT_TRUE(~flag_numbers::all() == flag_numbers{});
}

TEST(FlagsComplement, HoldsNoValueWithoutAnEnumerator)
{
    STATIC_EXPECT_TRUE(~flag_numbers{static_cast<flag_number>(7)} == flag_numbers::all());
}

TEST(FlagsComplement, TwiceDropsAValueWithoutAnEnumerator)
{
    STATIC_EXPECT_TRUE(
        ~~flag_numbers(flag_number::One, static_cast<flag_number>(7)) == flag_numbers{flag_number::One});
}

TEST(FlagsComplement, HoldsNoValueInTheGapsBetweenEnumerators)
{
    STATIC_EXPECT_TRUE(~gapped_flags{gapped::First} == gapped_flags(gapped::Second, gapped::Last));
}

TEST(FlagsComplement, IsNoexcept) { STATIC_EXPECT_TRUE(noexcept(~flag_numbers{})); }
#endif

// ---------------------------------------------------------------------------------------------
// Set algebra
// ---------------------------------------------------------------------------------------------

TEST(FlagsUnion, HoldsTheValuesOfBothSets)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) | flag_numbers(flag_number::Two, flag_number::Three)) ==
        flag_numbers(flag_number::One, flag_number::Two, flag_number::Three));
}

TEST(FlagsUnion, AddsAValue)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers{flag_number::One} | flag_number::Three) ==
        flag_numbers(flag_number::One, flag_number::Three));
}

TEST(FlagsUnion, AddsAValueToASetOfSeveralWords)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::HalfStart, wide_flag::Far) | wide_flag::WordEnd) ==
        wide_flags(wide_flag::First, wide_flag::HalfStart, wide_flag::WordEnd, wide_flag::Far));
}

TEST(FlagsUnion, KeepsTheSetForAHeldValueOfASetOfSeveralWords)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::Far) | wide_flag::Far) ==
        wide_flags(wide_flag::First, wide_flag::Far));
}

TEST(FlagsUnion, IsNoexceptForSets)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{} | flag_numbers{}));
}

TEST(FlagsUnion, IsNotDeclaredForTwoScopedEnumerators)
{
    STATIC_EXPECT_FALSE((union_of<flag_number, flag_number>));
}

TEST(FlagsUnion, TakesNoValueAsTheLeftOperand)
{
    STATIC_EXPECT_FALSE((union_of<flag_number, flag_numbers>));
    STATIC_EXPECT_FALSE((union_of<plain_flag, plain_flags>));
}

TEST(FlagsIntersection, HoldsTheValuesOfBothSets)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) &
            flag_numbers(flag_number::Two, flag_number::Three)) == flag_numbers{flag_number::Two});
}

TEST(FlagsIntersection, KeepsAHeldValue)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) & flag_number::One) ==
        flag_numbers{flag_number::One});
}

TEST(FlagsIntersection, IsEmptyForAValueNotHeld)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) & flag_number::Three) == flag_numbers{});
}

TEST(FlagsIntersection, IsEmptyForAValueNotHeldInASetOfSeveralWords)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::Far) & wide_flag::WordStart) == wide_flags{});
}

TEST(FlagsIntersection, KeepsAHeldValueOfASetOfSeveralWords)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::HalfStart, wide_flag::WordEnd, wide_flag::Far) &
            wide_flag::WordEnd) == wide_flags{wide_flag::WordEnd});
}

TEST(FlagsIntersection, KeepsAHeldValueOfTheFirstWord)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::WordStart, wide_flag::Far) & wide_flag::First) ==
        wide_flags{wide_flag::First});
}

TEST(FlagsIntersection, KeepsAHeldValueOfTheLastWord)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::WordStart, wide_flag::Far) & wide_flag::Far) ==
        wide_flags{wide_flag::Far});
}

TEST(FlagsIntersection, IsNoexceptForSets)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{} & flag_numbers{}));
}

TEST(FlagsSymmetricDifference, HoldsTheValuesOfOneSetOnly)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) ^ flag_numbers(flag_number::Two, flag_number::Three)) ==
        flag_numbers(flag_number::One, flag_number::Three));
}

TEST(FlagsSymmetricDifference, TogglesAValue)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) ^ flag_number::One) ==
        flag_numbers{flag_number::Two});
}

TEST(FlagsSymmetricDifference, TogglesAValueOfASetOfSeveralWords)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::HalfStart, wide_flag::WordEnd) ^ wide_flag::WordEnd ^
            wide_flag::Far) == wide_flags(wide_flag::First, wide_flag::HalfStart, wide_flag::Far));
}

TEST(FlagsSymmetricDifference, IsNoexceptForSets)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{} ^ flag_numbers{}));
}

TEST(FlagsDifference, RemovesTheValuesOfTheOtherSet)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) -
            flag_numbers(flag_number::Two, flag_number::Three)) == flag_numbers{flag_number::One});
}

TEST(FlagsDifference, KeepsTheSetForADisjointSet)
{
    constexpr flag_numbers held{flag_number::One, flag_number::Two};

    STATIC_EXPECT_TRUE((held - flag_numbers{flag_number::Three}) == held);
}

TEST(FlagsDifference, OfASetAndItselfIsEmpty)
{
    constexpr flag_numbers held{flag_number::One, flag_number::Two};

    STATIC_EXPECT_TRUE((held - held) == flag_numbers{});
}

TEST(FlagsDifference, OfTheEmptySetIsEmpty)
{
    STATIC_EXPECT_TRUE((flag_numbers{} - flag_numbers{flag_number::One}) == flag_numbers{});
}

TEST(FlagsDifference, RemovesAValue)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) - flag_number::Two) ==
        flag_numbers{flag_number::One});
}

TEST(FlagsDifference, RemovesAValueFromASetOfSeveralWords)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::HalfStart, wide_flag::WordEnd, wide_flag::Far) -
            wide_flag::WordEnd) == wide_flags(wide_flag::First, wide_flag::HalfStart, wide_flag::Far));
}

TEST(FlagsDifference, RemovesAValueOfAMiddleWord)
{
    STATIC_EXPECT_TRUE(
        (wide_flags(wide_flag::First, wide_flag::WordStart, wide_flag::Far) - wide_flag::WordStart) ==
        wide_flags(wide_flag::First, wide_flag::Far));
}

TEST(FlagsDifference, KeepsTheSetForAValueNotHeld)
{
    STATIC_EXPECT_TRUE(
        (flag_numbers(flag_number::One, flag_number::Two) - flag_number::Three) ==
        flag_numbers(flag_number::One, flag_number::Two));
}

TEST(FlagsDifference, OfAllTheNamedValuesGivesTheComplement)
{
    constexpr flag_numbers every{flag_number::One, flag_number::Two, flag_number::Three};

    STATIC_EXPECT_TRUE(
        (every - flag_numbers{flag_number::Two}) == flag_numbers(flag_number::One, flag_number::Three));
}

TEST(FlagsDifference, IsNoexceptForSets)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{} - flag_numbers{}));
}

// ---------------------------------------------------------------------------------------------
// Modification
// ---------------------------------------------------------------------------------------------

TEST(FlagsCompoundUnion, AddsASet)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers{flag_number::One};
        held |= flag_numbers{flag_number::Two};
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers(flag_number::One, flag_number::Two));
}

TEST(FlagsCompoundUnion, AddsAValue)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers{flag_number::One};
        held |= flag_number::Three;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers(flag_number::One, flag_number::Three));
}

TEST(FlagsCompoundUnion, AddsAValueInALaterWord)
{
    constexpr auto result = [] {
        wide_flags held = wide_flags{wide_flag::First};
        held |= wide_flag::Far;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == wide_flags(wide_flag::First, wide_flag::Far));
}

TEST(FlagsCompoundUnion, ReturnsTheLeftOperandForASet)
{
    constexpr bool same = [] {
        flag_numbers held;
        return &(held |= flag_numbers{}) == &held;
    }();

    STATIC_EXPECT_TRUE(same);
}

TEST(FlagsCompoundUnion, ReturnsTheLeftOperandForAValue)
{
    constexpr bool same = [] {
        flag_numbers held;
        return &(held |= flag_number::One) == &held;
    }();

    STATIC_EXPECT_TRUE(same);
}

TEST(FlagsCompoundUnion, IsNoexceptForASet)
{
    STATIC_EXPECT_TRUE(noexcept(::std::declval<flag_numbers &>() |= flag_numbers{}));
}

TEST(FlagsCompoundIntersection, KeepsTheValuesOfASet)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers(flag_number::One, flag_number::Two);
        held &= flag_numbers(flag_number::Two, flag_number::Three);
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers{flag_number::Two});
}

TEST(FlagsCompoundIntersection, KeepsAValue)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers(flag_number::One, flag_number::Two);
        held &= flag_number::Two;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers{flag_number::Two});
}

TEST(FlagsCompoundIntersection, KeepsAValueInALaterWord)
{
    constexpr auto result = [] {
        wide_flags held = wide_flags(wide_flag::First, wide_flag::Far);
        held &= wide_flag::Far;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == wide_flags{wide_flag::Far});
}

TEST(FlagsCompoundIntersection, EmptiesTheSetForAValueNotHeld)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers(flag_number::One, flag_number::Two);
        held &= flag_number::Three;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers{});
}

TEST(FlagsCompoundIntersection, ReturnsTheLeftOperandForASet)
{
    constexpr bool same = [] {
        flag_numbers held;
        return &(held &= flag_numbers{}) == &held;
    }();

    STATIC_EXPECT_TRUE(same);
}

TEST(FlagsCompoundIntersection, ReturnsTheLeftOperandForAValue)
{
    constexpr bool same = [] {
        flag_numbers held;
        return &(held &= flag_number::One) == &held;
    }();

    STATIC_EXPECT_TRUE(same);
}

TEST(FlagsCompoundIntersection, IsNoexceptForASet)
{
    STATIC_EXPECT_TRUE(noexcept(::std::declval<flag_numbers &>() &= flag_numbers{}));
}

TEST(FlagsCompoundSymmetricDifference, TogglesTheValuesOfASet)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers(flag_number::One, flag_number::Two);
        held ^= flag_numbers(flag_number::Two, flag_number::Three);
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers(flag_number::One, flag_number::Three));
}

TEST(FlagsCompoundSymmetricDifference, TogglesAValue)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers(flag_number::One, flag_number::Two);
        held ^= flag_number::One;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers{flag_number::Two});
}

TEST(FlagsCompoundSymmetricDifference, TogglesAValueInALaterWord)
{
    constexpr auto result = [] {
        wide_flags held = wide_flags(wide_flag::First, wide_flag::Far);
        held ^= wide_flag::WordStart;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == wide_flags(wide_flag::First, wide_flag::WordStart, wide_flag::Far));
}

TEST(FlagsCompoundSymmetricDifference, ReturnsTheLeftOperandForASet)
{
    constexpr bool same = [] {
        flag_numbers held;
        return &(held ^= flag_numbers{}) == &held;
    }();

    STATIC_EXPECT_TRUE(same);
}

TEST(FlagsCompoundSymmetricDifference, ReturnsTheLeftOperandForAValue)
{
    constexpr bool same = [] {
        flag_numbers held;
        return &(held ^= flag_number::One) == &held;
    }();

    STATIC_EXPECT_TRUE(same);
}

TEST(FlagsCompoundSymmetricDifference, IsNoexceptForASet)
{
    STATIC_EXPECT_TRUE(noexcept(::std::declval<flag_numbers &>() ^= flag_numbers{}));
}

TEST(FlagsCompoundDifference, RemovesASet)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers(flag_number::One, flag_number::Two);
        held -= flag_numbers{flag_number::Two};
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers{flag_number::One});
}

TEST(FlagsCompoundDifference, RemovesAValue)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers(flag_number::One, flag_number::Two);
        held -= flag_number::One;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers{flag_number::Two});
}

TEST(FlagsCompoundDifference, RemovesAValueInALaterWord)
{
    constexpr auto result = [] {
        wide_flags held = wide_flags(wide_flag::First, wide_flag::Far);
        held -= wide_flag::Far;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == wide_flags{wide_flag::First});
}

TEST(FlagsCompoundDifference, KeepsTheSetForAValueNotHeld)
{
    constexpr auto result = [] {
        flag_numbers held = flag_numbers(flag_number::One, flag_number::Two);
        held -= flag_number::Three;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == flag_numbers(flag_number::One, flag_number::Two));
}

TEST(FlagsCompoundDifference, ReturnsTheLeftOperandForASet)
{
    constexpr bool same = [] {
        flag_numbers held;
        return &(held -= flag_numbers{}) == &held;
    }();

    STATIC_EXPECT_TRUE(same);
}

TEST(FlagsCompoundDifference, ReturnsTheLeftOperandForAValue)
{
    constexpr bool same = [] {
        flag_numbers held;
        return &(held -= flag_number::One) == &held;
    }();

    STATIC_EXPECT_TRUE(same);
}

TEST(FlagsCompoundDifference, IsNoexceptForASet)
{
    STATIC_EXPECT_TRUE(noexcept(::std::declval<flag_numbers &>() -= flag_numbers{}));
}

TEST(FlagsClear, RemovesEveryValue)
{
    constexpr auto cleared = [] {
        flag_numbers held{flag_number::One, flag_number::Two, flag_number::Three};
        held.clear();
        return held;
    }();

    STATIC_EXPECT_TRUE(cleared == flag_numbers{});
}

TEST(FlagsClear, RemovesTheValuesOfEveryWord)
{
    constexpr auto cleared = [] {
        wide_flags held{wide_flag::First, wide_flag::WordStart, wide_flag::Far};
        held.clear();
        return held;
    }();

    STATIC_EXPECT_TRUE(cleared == wide_flags{});
}

TEST(FlagsClear, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(::std::declval<flag_numbers &>().clear()));
}

// ---------------------------------------------------------------------------------------------
// Comparison
// ---------------------------------------------------------------------------------------------

TEST(FlagsEquality, HoldsForSetsOfTheSameValues)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::One} == flag_numbers{flag_number::One});
}

TEST(FlagsEquality, FailsForSetsOfDifferentValues)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One} == flag_numbers(flag_number::One, flag_number::Two));
}

TEST(FlagsEquality, NotEqualIsItsNegation)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::One} != flag_numbers{flag_number::Two});
}

TEST(FlagsEquality, NotEqualFailsForEqualSets)
{
    STATIC_EXPECT_FALSE(flag_numbers{flag_number::One} != flag_numbers{flag_number::One});
}

TEST(FlagsEquality, HoldsWithTheValueTheSetHoldsAlone)
{
    STATIC_EXPECT_TRUE(flag_numbers{flag_number::One} == flag_number::One);
}

TEST(FlagsEquality, FailsWithAValueBesideOthers)
{
    STATIC_EXPECT_FALSE(flag_numbers(flag_number::One, flag_number::Two) == flag_number::One);
}

TEST(FlagsEquality, IsNoexceptForSets)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{} == flag_numbers{}));
}

TEST(FlagsEquality, DeclaresNoThreeWayComparison)
{
    STATIC_EXPECT_FALSE(three_way_comparable<flag_numbers>);
}

TEST(FlagsEquality, DeclaresNoLessThan) { STATIC_EXPECT_FALSE(less_comparable<flag_numbers>); }

// ---------------------------------------------------------------------------------------------
// Iteration
// ---------------------------------------------------------------------------------------------

TEST(FlagsRange, IsABidirectionalRange)
{
    STATIC_EXPECT_TRUE(::std::ranges::bidirectional_range<flag_numbers>);
}

TEST(FlagsRange, IsASizedRange) { STATIC_EXPECT_TRUE(::std::ranges::sized_range<flag_numbers>); }

TEST(FlagsRange, DistanceIsTheSize)
{
    flag_numbers const held{flag_number::One, flag_number::Two, flag_number::Three};

    EXPECT_EQ(::std::ranges::distance(held), 3);
}

TEST(FlagsBeginEnd, YieldsTheValuesInAscendingOrder)
{
    ::std::vector<flag_number> const expected{flag_number::One, flag_number::Three};

    EXPECT_EQ(forward_values(flag_numbers(flag_number::Three, flag_number::One)), expected);
}

TEST(FlagsBeginEnd, EqualsEndForTheEmptySet)
{
    flag_numbers const empty;

    EXPECT_EQ(empty.begin(), empty.end());
}

TEST(FlagsBeginEnd, EqualsEndForAWideEmptySet)
{
    wide_flags const empty;

    EXPECT_EQ(empty.begin(), empty.end());
}

TEST(FlagsBeginEnd, CrossesTheWordBoundary)
{
    ::std::vector<wide_flag> const expected{wide_flag::WordEnd, wide_flag::WordStart};

    EXPECT_EQ(forward_values(wide_flags(wide_flag::WordEnd, wide_flag::WordStart)), expected);
}

TEST(FlagsBeginEnd, CrossesTheHalfWordBoundary)
{
    ::std::vector<wide_flag> const expected{wide_flag::HalfEnd, wide_flag::HalfStart};

    EXPECT_EQ(forward_values(wide_flags(wide_flag::HalfEnd, wide_flag::HalfStart)), expected);
}

TEST(FlagsBeginEnd, YieldsEveryValueOfAWideSet)
{
    ::std::vector<wide_flag> const expected{wide_flag::First, wide_flag::HalfEnd,
        wide_flag::HalfStart, wide_flag::WordEnd, wide_flag::WordStart, wide_flag::Far};

    EXPECT_EQ(
        forward_values(wide_flags(
            wide_flag::Far, wide_flag::WordStart, wide_flag::WordEnd, wide_flag::HalfStart,
            wide_flag::HalfEnd, wide_flag::First)),
        expected);
}

TEST(FlagsBeginEnd, SkipsWordsWithoutValues)
{
    ::std::vector<wide_flag> const expected{wide_flag::First, wide_flag::Far};

    EXPECT_EQ(forward_values(wide_flags(wide_flag::First, wide_flag::Far)), expected);
}

TEST(FlagsBeginEnd, StopsAtTheWidthOfAPartialWord)
{
    constexpr partial_flags full = every_ordinal_of<partial_flags>();

    EXPECT_EQ(*::std::prev(full.end()), partial_flag::PartialEnd);
}

TEST(FlagsBeginEnd, ReachesASingleValueAtTheEndOfAWord)
{
    wide_flags const held{wide_flag::WordEnd};

    EXPECT_EQ(*held.begin(), wide_flag::WordEnd);
    EXPECT_EQ(::std::next(held.begin()), held.end());
}

TEST(FlagsBeginEnd, ReachesASingleValueAtTheStartOfAWord)
{
    wide_flags const held{wide_flag::WordStart};

    EXPECT_EQ(*held.begin(), wide_flag::WordStart);
    EXPECT_EQ(::std::next(held.begin()), held.end());
}

TEST(FlagsBeginEnd, RunsInConstantEvaluation)
{
    constexpr auto walk = [] {
        constexpr wide_flags held{wide_flag::WordEnd, wide_flag::WordStart, wide_flag::Far};
        ::std::array<wide_flag, 3> seen{};
        ::std::size_t index = 0;
        for (wide_flag const value : held)
            seen[index++] = value;
        return seen;
    };

    constexpr ::std::array expected{wide_flag::WordEnd, wide_flag::WordStart, wide_flag::Far};
    STATIC_EXPECT_TRUE(walk() == expected);
}

TEST(FlagsBeginEnd, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.begin()));
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.end()));
}

TEST(FlagsCbeginCend, EqualsBegin)
{
    flag_numbers const held{flag_number::Two};

    EXPECT_EQ(held.cbegin(), held.begin());
}

TEST(FlagsCbeginCend, CendEqualsEnd)
{
    flag_numbers const held{flag_number::Two};

    EXPECT_EQ(held.cend(), held.end());
}

TEST(FlagsCbeginCend, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.cbegin()));
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.cend()));
}

TEST(FlagsRbeginRend, YieldsTheValuesInDescendingOrder)
{
    ::std::vector<flag_number> const expected{flag_number::Three, flag_number::One};

    EXPECT_EQ(reverse_values(flag_numbers(flag_number::One, flag_number::Three)), expected);
}

TEST(FlagsRbeginRend, EqualsRendForTheEmptySet)
{
    flag_numbers const empty;

    EXPECT_EQ(empty.rbegin(), empty.rend());
}

TEST(FlagsRbeginRend, CrossesTheWordBoundary)
{
    ::std::vector<wide_flag> const expected{wide_flag::WordStart, wide_flag::WordEnd};

    EXPECT_EQ(reverse_values(wide_flags(wide_flag::WordEnd, wide_flag::WordStart)), expected);
}

TEST(FlagsRbeginRend, CrossesTheHalfWordBoundary)
{
    ::std::vector<wide_flag> const expected{wide_flag::HalfStart, wide_flag::HalfEnd};

    EXPECT_EQ(reverse_values(wide_flags(wide_flag::HalfEnd, wide_flag::HalfStart)), expected);
}

TEST(FlagsRbeginRend, SkipsWordsWithoutValues)
{
    ::std::vector<wide_flag> const expected{wide_flag::Far, wide_flag::First};

    EXPECT_EQ(reverse_values(wide_flags(wide_flag::First, wide_flag::Far)), expected);
}

TEST(FlagsRbeginRend, YieldsEveryValueOfAWideSet)
{
    ::std::vector<wide_flag> const expected{wide_flag::Far, wide_flag::WordStart,
        wide_flag::WordEnd, wide_flag::HalfStart, wide_flag::HalfEnd, wide_flag::First};

    EXPECT_EQ(
        reverse_values(wide_flags(
            wide_flag::First, wide_flag::HalfEnd, wide_flag::HalfStart, wide_flag::WordEnd,
            wide_flag::WordStart, wide_flag::Far)),
        expected);
}

TEST(FlagsRbeginRend, ReachesASingleValueAtTheEndOfAWord)
{
    wide_flags const held{wide_flag::WordEnd};

    EXPECT_EQ(*held.rbegin(), wide_flag::WordEnd);
    EXPECT_EQ(::std::next(held.rbegin()), held.rend());
}

TEST(FlagsRbeginRend, ReachesASingleValueAtTheStartOfAWord)
{
    wide_flags const held{wide_flag::WordStart};

    EXPECT_EQ(*held.rbegin(), wide_flag::WordStart);
    EXPECT_EQ(::std::next(held.rbegin()), held.rend());
}

TEST(FlagsRbeginRend, ReachesTheLastValueOfTheWidth)
{
    constexpr auto low = static_cast<bare_flag>(0);
    constexpr auto top = static_cast<bare_flag>(31);
    constexpr ::scl::flags<bare_flag, 32> held{low, top};
    ::std::vector<bare_flag> const expected{top, low};

    STATIC_EXPECT_TRUE(*held.rbegin() == top);
    EXPECT_EQ(reverse_values(held), expected);
}

TEST(FlagsRbeginRend, RunsInConstantEvaluation)
{
    constexpr auto walk_back = [] {
        constexpr partial_flags held{partial_flag::First, partial_flag::Seven, partial_flag::Eight,
            partial_flag::PartialEnd};
        ::std::array<partial_flag, 4> seen{};
        ::std::size_t index = 0;
        for (auto it = held.rbegin(); it != held.rend(); ++it)
            seen[index++] = *it;
        return seen;
    };

    constexpr ::std::array expected{
        partial_flag::PartialEnd, partial_flag::Eight, partial_flag::Seven, partial_flag::First};
    STATIC_EXPECT_TRUE(walk_back() == expected);
}

TEST(FlagsRbeginRend, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.rbegin()));
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.rend()));
}

TEST(FlagsCrbeginCrend, EqualsRbegin)
{
    flag_numbers const held{flag_number::One, flag_number::Three};

    EXPECT_EQ(held.crbegin(), held.rbegin());
}

TEST(FlagsCrbeginCrend, CrendEqualsRend)
{
    flag_numbers const held{flag_number::One, flag_number::Three};

    EXPECT_EQ(held.crend(), held.rend());
}

TEST(FlagsCrbeginCrend, ReturnsTheConstReverseIterator)
{
    STATIC_EXPECT_TRUE((
        ::std::is_same_v<decltype(flag_numbers{}.crbegin()), flag_numbers::const_reverse_iterator>));
    STATIC_EXPECT_TRUE(
        (::std::is_same_v<decltype(flag_numbers{}.crend()), flag_numbers::const_reverse_iterator>));
}

TEST(FlagsCrbeginCrend, IsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.crbegin()));
    STATIC_EXPECT_TRUE(noexcept(flag_numbers{}.crend()));
}

TEST(FlagsConstIterator, IsABidirectionalIterator)
{
    STATIC_EXPECT_TRUE(::std::bidirectional_iterator<flag_numbers::const_iterator>);
}

TEST(FlagsConstIterator, IteratorConceptIsBidirectional)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<
        flag_numbers::const_iterator::iterator_concept, ::std::bidirectional_iterator_tag>));
}

TEST(FlagsConstIterator, IteratorCategoryIsBidirectional)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<
        flag_numbers::const_iterator::iterator_category, ::std::bidirectional_iterator_tag>));
}

TEST(FlagsConstIterator, ValueTypeNamesTheEnumeration)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::const_iterator::value_type, flag_number>));
}

TEST(FlagsConstIterator, ReferenceNamesTheEnumeration)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::const_iterator::reference, flag_number>));
}

TEST(FlagsConstIterator, PointerNamesVoid)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::const_iterator::pointer, void>));
}

TEST(FlagsConstIterator, DifferenceTypeNamesPtrdiffT)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<flag_numbers::const_iterator::difference_type, ::std::ptrdiff_t>));
}

TEST(FlagsConstIterator, DereferenceReturnsAValue)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(*flag_numbers{}.begin()), flag_number>));
}

TEST(FlagsConstIterator, DereferenceIsNoexcept)
{
    STATIC_EXPECT_TRUE(noexcept(*::std::declval<flag_numbers::const_iterator const &>()));
}

TEST(FlagsConstIterator, PreIncrementMovesToTheNextValue)
{
    flag_numbers const held{flag_number::One, flag_number::Three};
    auto it = held.begin();

    EXPECT_EQ(*++it, flag_number::Three);
}

TEST(FlagsConstIterator, PostIncrementReturnsThePreviousPosition)
{
    flag_numbers const held{flag_number::One, flag_number::Three};
    auto it = held.begin();

    EXPECT_EQ(*it++, flag_number::One);
    EXPECT_EQ(*it, flag_number::Three);
}

TEST(FlagsConstIterator, PostIncrementResultMayBeDiscarded)
{
    flag_numbers const held{flag_number::One, flag_number::Three};
    auto it = held.begin();

    it++;
    EXPECT_EQ(*it, flag_number::Three);
}

TEST(FlagsConstIterator, PreDecrementMovesToThePreviousValue)
{
    flag_numbers const held{flag_number::One, flag_number::Three};
    auto it = held.end();

    EXPECT_EQ(*--it, flag_number::Three);
}

TEST(FlagsConstIterator, PostDecrementReturnsThePreviousPosition)
{
    flag_numbers const held{flag_number::One, flag_number::Three};
    auto it = ::std::next(held.begin());

    EXPECT_EQ(*it--, flag_number::Three);
    EXPECT_EQ(*it, flag_number::One);
}

TEST(FlagsConstIterator, PostDecrementResultMayBeDiscarded)
{
    flag_numbers const held{flag_number::One, flag_number::Three};
    auto it = ::std::next(held.begin());

    it--;
    EXPECT_EQ(*it, flag_number::One);
}

TEST(FlagsConstIterator, PrevMovesBackFromTheEnd)
{
    flag_numbers const held{flag_number::One, flag_number::Two, flag_number::Three};

    EXPECT_EQ(*::std::prev(held.end()), flag_number::Three);
}

TEST(FlagsConstIterator, DefaultIteratorsCompareEqual)
{
    STATIC_EXPECT_TRUE(flag_numbers::const_iterator{} == flag_numbers::const_iterator{});
}
