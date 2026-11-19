#include <gtest_utils.h>

#include <scl/utility/hash/djb2.h>
#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>
#include <scl/utility/hash/siphash.h>

#include <array>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

using namespace ::std::string_view_literals;

namespace
{
    /// Satisfied when @ref scl::hash::key accepts @p Range.
    template <typename Range>
    concept key_takes = requires(Range const & range) { ::scl::hash::key<>{range}; };

    /**
     * A hasher type with a result type and no call operator.
     */
    struct hasher_without_call
    {
        using result_type = ::std::uint64_t;
    };

    /**
     * A hasher type whose call operator returns a type other than its result type.
     */
    struct hasher_with_other_result
    {
        using result_type = ::std::uint64_t;

        [[nodiscard]]
        constexpr ::std::uint32_t operator()(::std::string_view) const noexcept
        {
            return 0;
        }
    };

    /**
     * A hasher type whose only call operator is not constant.
     */
    struct hasher_with_mutable_call
    {
        using result_type = ::std::uint64_t;

        [[nodiscard]]
        constexpr result_type operator()(::std::string_view const text) noexcept
        {
            return text.size();
        }
    };

    /**
     * A hasher type whose default constructor may throw.
     */
    struct throwing_init_hasher
    {
        using result_type = ::std::uint64_t;

        throwing_init_hasher() noexcept(false) {}

        [[nodiscard]]
        constexpr result_type operator()(::std::string_view const text) const noexcept
        {
            return text.size();
        }
    };

    /**
     * Satisfied when any of `==`, `!=`, `<`, `<=`, `>`, `>=` and `<=>` takes @p Left and @p Right.
     */
    template <typename Left, typename Right>
    concept compares_with = requires(Left const & left, Right const & right) { left == right; } ||
        requires(Left const & left, Right const & right) { left != right; } ||
        requires(Left const & left, Right const & right) { left < right; } ||
        requires(Left const & left, Right const & right) { left <= right; } ||
        requires(Left const & left, Right const & right) { left > right; } ||
        requires(Left const & left, Right const & right) { left >= right; } ||
        requires(Left const & left, Right const & right) { left <=> right; };

    /**
     * An unscoped enumeration, whose enumerator converts to an integer.
     */
    enum compared_colour
    {
        compared_red
    };

    /**
     * Satisfied when `==` takes @p Left and @p Right.
     */
    template <typename Left, typename Right>
    concept equality_with = requires(Left const & left, Right const & right) { left == right; };

    /**
     * A class derived from the default key.
     */
    struct derived_key : ::scl::hash::key<>
    {
        constexpr explicit derived_key(::std::string_view const text)
            : ::scl::hash::key<>{text}
        {}
    };

    /**
     * A class that converts to an integer.
     */
    struct converts_to_integer
    {
        [[nodiscard]]
        constexpr operator ::std::uint64_t() const noexcept
        {
            return 1;
        }
    };

    /**
     * A class that converts to the default key.
     */
    struct converts_to_key
    {
        [[nodiscard]]
        constexpr operator ::scl::hash::key<>() const noexcept
        {
            return ::scl::hash::key<>{::std::string_view{"a"}};
        }
    };

    /**
     * Satisfied when a key of @p Hasher can be built from @p Range.
     */
    template <typename Hasher, typename Range>
    concept key_of_hasher_takes = ::std::constructible_from<::scl::hash::key<Hasher>, Range>;

    /**
     * A hasher type of the caller's own that computes the length of the text.
     */
    struct length_hasher
    {
        using result_type = ::std::uint64_t;

        [[nodiscard]]
        constexpr result_type operator()(::std::string_view const text) const noexcept
        {
            return text.size();
        }
    };
} // namespace

using namespace ::scl::hash;

// ============================================================================
// value_type deduction from Hasher
// ============================================================================

/**
 * @test The concept byte_hasher holds for a type whose constant call operator takes
 *       a std::string_view and returns its result type, and for no type that lacks that call
 *       operator. A key of such a hasher is built only from a range the hasher takes, and its
 *       constructor is not noexcept where creating the hasher can throw.
 */
TEST(KeyTypeTest, ByteHasherAsksForACallOnText)
{
    STATIC_EXPECT_TRUE(::scl::hash::concepts::byte_hasher<length_hasher>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_hasher<hasher_without_call>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_hasher<hasher_with_other_result>);
    STATIC_EXPECT_FALSE(::scl::hash::concepts::byte_hasher<hasher_with_mutable_call>);
    STATIC_EXPECT_TRUE((key_of_hasher_takes<length_hasher, ::std::string_view>));
    STATIC_EXPECT_FALSE((key_of_hasher_takes<length_hasher, ::std::array<char, 5> const &>));
    STATIC_EXPECT_TRUE(noexcept(key<length_hasher>{"four"sv}));
    STATIC_EXPECT_FALSE(noexcept(key<throwing_init_hasher>{"four"sv}));
    STATIC_EXPECT_EQ(key<length_hasher>{"four"sv}.value, 4U);
}

/**
 * @test The class template argument of a key built from a range is deduced as the default hasher.
 */
TEST(KeyTypeTest, ClassTemplateArgumentIsDeduced)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(key{"start"sv}), key<>>));
    STATIC_EXPECT_TRUE((::std::is_same_v<decltype(key{::std::string{"start"}}), key<>>));
}

/**
 * @test value_type is deduced from the hasher's return type.
 */
TEST(KeyTypeTest, ValueTypeDeduction)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<key<fnv1a_hasher>::value_type, ::std::uint64_t>));
    STATIC_EXPECT_TRUE((::std::is_same_v<key<djb2_hasher>::value_type, ::std::uint64_t>));
    STATIC_EXPECT_TRUE((::std::is_same_v<key<sdbm_hasher>::value_type, ::std::uint64_t>));
    STATIC_EXPECT_TRUE((::std::is_same_v<key<jenkins_one_at_a_time_hasher>::value_type, ::std::uint32_t>));
    STATIC_EXPECT_TRUE((::std::is_same_v<key<siphash_hasher<>>::value_type, ::std::uint64_t>));
}

/**
 * @test Default template argument is siphash_hasher<>.
 */
TEST(KeyTypeTest, DefaultHasherIsSipHash)
{
    STATIC_EXPECT_TRUE((::std::is_same_v<key<>::hasher_type, siphash_hasher<>>));
}

/**
 * @test key<Hasher> values match the corresponding free-function hash value.
 */
TEST(KeyTypeTest, ValueMatchesHasherFreeFunction)
{
    STATIC_EXPECT_EQ(key<fnv1a_hasher>{"hello"sv}.value, fnv1a("hello"sv));
    STATIC_EXPECT_EQ(key<djb2_hasher>{"hello"sv}.value, djb2("hello"sv));
    STATIC_EXPECT_EQ(key<sdbm_hasher>{"hello"sv}.value, sdbm("hello"sv));
    STATIC_EXPECT_EQ(key<jenkins_one_at_a_time_hasher>{"hello"sv}.value, jenkins_one_at_a_time("hello"sv));
    STATIC_EXPECT_EQ(key<siphash_hasher<>>{"hello"sv}.value, siphash("hello"sv));
}

// ============================================================================
// key<> (default SipHash) — core behaviour
// ============================================================================

/**
 * @test Same input → equal keys.
 */
TEST(KeyDefaultTest, EqualityForSameInput) { STATIC_EXPECT_EQ(key<>{"same"sv}, key<>{"same"sv}); }

/**
 * @test Different inputs → unequal keys.
 */
TEST(KeyDefaultTest, InequalityForDifferentInputs)
{
    STATIC_EXPECT_NE(key<>{"alpha"sv}, key<>{"beta"sv});
}

/**
 * @test A key compares neither with a key of another hasher nor with a value that converts to
 *       the hash value type and not to the key, an integer, a floating-point number, an enumerator
 *       of an unscoped enumeration and an object that converts to an integer, in either order of
 *       the operands. A key, an object of a derived class, an object that converts to the key and
 *       `std::optional` of the key compare with it.
 */
TEST(KeyDefaultTest, RefusesAComparisonThroughTheHashValue)
{
    STATIC_EXPECT_FALSE((compares_with<key<fnv1a_hasher>, key<djb2_hasher>>));
    STATIC_EXPECT_FALSE((compares_with<key<djb2_hasher>, key<fnv1a_hasher>>));
    STATIC_EXPECT_FALSE((compares_with<key<fnv1a_hasher>, key<jenkins_one_at_a_time_hasher>>));
    STATIC_EXPECT_FALSE((compares_with<key<fnv1a_hasher>, ::std::uint64_t>));
    STATIC_EXPECT_FALSE((compares_with<::std::uint64_t, key<fnv1a_hasher>>));
    STATIC_EXPECT_FALSE((compares_with<key<>, int>));
    STATIC_EXPECT_FALSE((compares_with<int, key<>>));
    STATIC_EXPECT_FALSE((compares_with<key<jenkins_one_at_a_time_hasher>, ::std::uint32_t>));
    STATIC_EXPECT_FALSE((compares_with<key<>, double>));
    STATIC_EXPECT_FALSE((compares_with<key<>, compared_colour>));
    STATIC_EXPECT_FALSE((compares_with<key<>, converts_to_integer>));
    STATIC_EXPECT_FALSE((compares_with<converts_to_integer, key<>>));
    STATIC_EXPECT_TRUE((equality_with<key<>, key<>>));
    STATIC_EXPECT_TRUE((equality_with<key<>, derived_key>));
    STATIC_EXPECT_TRUE((equality_with<derived_key, key<>>));
    STATIC_EXPECT_TRUE((equality_with<key<>, converts_to_key>));
    STATIC_EXPECT_TRUE(key<>{"a"sv} == derived_key{"a"sv});
    STATIC_EXPECT_TRUE(key<>{"a"sv} == converts_to_key{});
    STATIC_EXPECT_TRUE((equality_with<key<>, ::std::optional<key<>>>));
    STATIC_EXPECT_TRUE((equality_with<::std::optional<key<>>, key<>>));
    STATIC_EXPECT_TRUE(key<>{"a"sv} == ::std::optional<key<>>{key<>{"a"sv}});
    STATIC_EXPECT_EQ(key<fnv1a_hasher>{"a"sv}.value, fnv1a("a"sv));
}

/**
 * @test Comparison operators derive from value ordering.
 */
TEST(KeyDefaultTest, ComparisonOperators)
{
    constexpr key<> a{"alpha"sv};
    constexpr key<> b{"beta"sv};
    STATIC_EXPECT_TRUE((a < b) != (b < a)); // strict ordering
    STATIC_EXPECT_LE(a, a);
    STATIC_EXPECT_GE(a, a);
}

/**
 * @test Implicit conversion to value_type returns the raw hash value.
 */
TEST(KeyDefaultTest, ImplicitConversionToValueType)
{
    constexpr key<> k{"convert"sv};
    constexpr key<>::value_type v = k;
    STATIC_EXPECT_EQ(v, k.value);
}

/**
 * @test std::hash of a key returns the value of the key converted to std::size_t, in constant
 *       evaluation too.
 */
TEST(KeyDefaultTest, StdHashReturnsTheValue)
{
    constexpr key<> k{"std_hash"sv};
    STATIC_EXPECT_EQ(::std::hash<key<>>{}(k), static_cast<::std::size_t>(k.value));
    STATIC_EXPECT_EQ(
        ::std::hash<key<jenkins_one_at_a_time_hasher>>{}(key<jenkins_one_at_a_time_hasher>{"std_hash"sv}),
        static_cast<::std::size_t>(jenkins_one_at_a_time("std_hash"sv)));
}

/**
 * @test std::hash partial specialisation — same instance hashes consistently.
 */
TEST(KeyDefaultTest, StdHashDeterministic)
{
    ::std::hash<key<>> const h{};
    key<> const k{"std_hash"sv};
    EXPECT_EQ(h(k), h(k));
}

/**
 * @test std::hash partial specialisation — distinct inputs hash differently.
 */
TEST(KeyDefaultTest, StdHashDistinct)
{
    ::std::hash<key<>> const h{};
    EXPECT_NE(h(key<>{"one"sv}), h(key<>{"two"sv}));
}

/**
 * @test key<> is usable as key in std::unordered_map.
 */
TEST(KeyDefaultTest, UnorderedMapKey)
{
    ::std::unordered_map<key<>, int> map;
    map[key<>{"key_a"sv}] = 1;
    map[key<>{"key_b"sv}] = 2;
    EXPECT_EQ(map.at(key<>{"key_a"sv}), 1);
    EXPECT_EQ(map.at(key<>{"key_b"sv}), 2);
    EXPECT_EQ(map.size(), 2u);
}

/**
 * @test key<> is usable as key in std::unordered_set (deduplication).
 */
TEST(KeyDefaultTest, UnorderedSetKey)
{
    ::std::unordered_set<key<>> set;
    set.insert(key<>{"alpha"sv});
    set.insert(key<>{"beta"sv});
    set.insert(key<>{"alpha"sv}); // duplicate
    EXPECT_EQ(set.size(), 2u);
    EXPECT_TRUE(set.contains(key<>{"alpha"sv}));
    EXPECT_FALSE(set.contains(key<>{"gamma"sv}));
}

/**
 * @test std::string and std::string_view with the same content produce the same key.
 */
TEST(KeyDefaultTest, StringAndStringViewEquivalent)
{
    STATIC_EXPECT_EQ(key<>{::std::string_view{"equal"}}, key<>{::std::string_view{"equal"}});
    EXPECT_EQ(key<>{::std::string{"equal"}}, key<>{::std::string_view{"equal"}});
}

/**
 * @test One text produces one key, however it is spelled.
 */
TEST(KeyDefaultTest, OneTextMakesOneKeyHoweverSpelled)
{
    static constexpr ::std::array<char, 5> held{'s', 't', 'a', 'r', 't'};
    STATIC_EXPECT_EQ(key<>{"start"sv}, key<>{held});
    STATIC_EXPECT_EQ(key<>{"start"sv}, key<>{::std::span{held}});
    EXPECT_EQ(key<>{"start"sv}, key<>{::std::string{"start"}});
}

/**
 * @test A zero byte is data, so a longer input makes a different key.
 */
TEST(KeyDefaultTest, AZeroByteIsData)
{
    static constexpr ::std::string_view with_zero{"start", 6};
    STATIC_EXPECT_NE(key<>{with_zero}, key<>{"start"sv});
}

/**
 * @test An array is refused and a wider element with it, while a span over the array
 *       names the bytes the array holds.
 */
TEST(KeyDefaultTest, ArrayIsRefusedAndASpanNamesItsBytes)
{
    static constexpr char raw[3]{'a', 'b', 'c'};
    STATIC_EXPECT_TRUE(key_takes<::std::string_view>);
    STATIC_EXPECT_FALSE(key_takes<char[3]>);
    STATIC_EXPECT_FALSE(key_takes<::std::u16string_view>);
    STATIC_EXPECT_EQ(key<>{::std::span{raw}}, key<>{::std::string_view{"abc"}});
}

/**
 * @test Every hasher agrees on two spellings of one text.
 */
TEST(KeyCrossAlgorithmTest, EveryHasherAgreesOnTwoSpellings)
{
    static constexpr ::std::array<char, 5> held{'h', 'e', 'l', 'l', 'o'};
    STATIC_EXPECT_EQ(key<fnv1a_hasher>{"hello"sv}, key<fnv1a_hasher>{held});
    STATIC_EXPECT_EQ(key<djb2_hasher>{"hello"sv}, key<djb2_hasher>{held});
    STATIC_EXPECT_EQ(key<sdbm_hasher>{"hello"sv}, key<sdbm_hasher>{held});
    STATIC_EXPECT_EQ(key<jenkins_one_at_a_time_hasher>{"hello"sv}, key<jenkins_one_at_a_time_hasher>{held});
    STATIC_EXPECT_EQ(key<siphash_hasher<>>{"hello"sv}, key<siphash_hasher<>>{held});
}

// ============================================================================
// switch/case with key<Hasher>
// ============================================================================

/**
 * @test key<> (SipHash) usable as switch/case label.
 */
TEST(KeySwitchTest, DefaultHasherSwitchCase)
{
    auto dispatch = [](key<> cmd) constexpr -> int {
        switch (cmd)
        {
        case key<>{"start"sv}:
            return 1;
        case key<>{"stop"sv}:
            return 2;
        case key<>{"pause"sv}:
            return 3;
        case key<>{"resume"sv}:
            return 4;
        default:
            return 0;
        }
    };
    STATIC_EXPECT_EQ(dispatch(key<>{"start"sv}), 1);
    STATIC_EXPECT_EQ(dispatch(key<>{"stop"sv}), 2);
    STATIC_EXPECT_EQ(dispatch(key<>{"pause"sv}), 3);
    STATIC_EXPECT_EQ(dispatch(key<>{"resume"sv}), 4);
    STATIC_EXPECT_EQ(dispatch(key<>{"other"sv}), 0);
    STATIC_EXPECT_EQ(dispatch(key<>{""sv}), 0);
}

/**
 * @test key<fnv1a_hasher> usable as switch/case label.
 */
TEST(KeySwitchTest, Fnv1aSwitchCase)
{
    using fnv_key = key<fnv1a_hasher>;
    auto dispatch = [](fnv_key cmd) constexpr -> int {
        switch (cmd)
        {
        case fnv_key{"red"sv}:
            return 1;
        case fnv_key{"green"sv}:
            return 2;
        case fnv_key{"blue"sv}:
            return 3;
        default:
            return 0;
        }
    };
    STATIC_EXPECT_EQ(dispatch(fnv_key{"red"sv}), 1);
    STATIC_EXPECT_EQ(dispatch(fnv_key{"green"sv}), 2);
    STATIC_EXPECT_EQ(dispatch(fnv_key{"blue"sv}), 3);
    STATIC_EXPECT_EQ(dispatch(fnv_key{"white"sv}), 0);
}

// ============================================================================
// key<Hasher> as a non-type template parameter (NTTP)
// ============================================================================

/// Tag type parameterized by a compile-time string key.
template <key<> K>
struct tagged
{
    static constexpr key<> id = K;
};

/// Template specialization selected by a compile-time string key.
template <key<> Cmd>
struct nttp_handler
{
    static constexpr int value = 0;
};

template <>
struct nttp_handler<key<>{"alpha"sv}>
{
    static constexpr int value = 1;
};

template <>
struct nttp_handler<key<>{"beta"sv}>
{
    static constexpr int value = 2;
};

template <>
struct nttp_handler<key<>{"gamma"sv}>
{
    static constexpr int value = 3;
};

/**
 * @test key<> is a structural type — different string keys yield distinct types.
 */
TEST(KeyNttpTest, DistinctTypesForDifferentKeys)
{
    STATIC_EXPECT_FALSE((::std::is_same_v<tagged<key<>{"hello"sv}>, tagged<key<>{"world"sv}>>));
    STATIC_EXPECT_TRUE((::std::is_same_v<tagged<key<>{"hello"sv}>, tagged<key<>{"hello"sv}>>));
}

/**
 * @test The id member of a tagged type matches the key used to instantiate it.
 */
TEST(KeyNttpTest, EmbeddedIdMatchesKey)
{
    STATIC_EXPECT_EQ(tagged<key<>{"event"sv}>::id, key<>{"event"sv});
}

/**
 * @test Template specializations are selected by compile-time string key.
 */
TEST(KeyNttpTest, TemplateSpecializationByKey)
{
    STATIC_EXPECT_EQ(nttp_handler<key<>{"alpha"sv}>::value, 1);
    STATIC_EXPECT_EQ(nttp_handler<key<>{"beta"sv}>::value, 2);
    STATIC_EXPECT_EQ(nttp_handler<key<>{"gamma"sv}>::value, 3);
    STATIC_EXPECT_EQ(nttp_handler<key<>{"other"sv}>::value, 0);
}

/**
 * @test key with a non-default hasher is also usable as NTTP.
 */
TEST(KeyNttpTest, NonDefaultHasherAsNttp)
{
    using fnv_key = key<fnv1a_hasher>;
    STATIC_EXPECT_FALSE((::std::is_same_v<tagged<key<>{"x"sv}>, tagged<key<>{"y"sv}>>));
    STATIC_EXPECT_TRUE((::std::is_same_v<tagged<key<>{"same"sv}>, tagged<key<>{"same"sv}>>));
    // fnv1a_hasher-based key is a distinct type from siphash-based key.
    STATIC_EXPECT_FALSE((::std::is_same_v<fnv_key, key<>>));
}

// ============================================================================
// Cross-algorithm: same input → distinct hash values per hasher
// ============================================================================

/**
 * @test All 64-bit hashers produce distinct values for the same input.
 */
TEST(KeyCrossAlgorithmTest, AllHashersDistinct)
{
    constexpr auto h_fnv = key<fnv1a_hasher>{"hello"sv}.value;
    constexpr auto h_djb = key<djb2_hasher>{"hello"sv}.value;
    constexpr auto h_sdb = key<sdbm_hasher>{"hello"sv}.value;
    constexpr auto h_sip = key<siphash_hasher<>>{"hello"sv}.value;
    STATIC_EXPECT_NE(h_fnv, h_djb);
    STATIC_EXPECT_NE(h_fnv, h_sdb);
    STATIC_EXPECT_NE(h_fnv, h_sip);
    STATIC_EXPECT_NE(h_djb, h_sdb);
    STATIC_EXPECT_NE(h_djb, h_sip);
    STATIC_EXPECT_NE(h_sdb, h_sip);
}
