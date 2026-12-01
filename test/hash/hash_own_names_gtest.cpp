#include <gtest_utils.h>

/**
 * @file
 * @brief Tests that every function, every function object, the view and the key of the hash
 *        group give the values of the bytes unchanged after the caller has declared namespaces
 *        named as those the headers use inside the namespaces of the module, nominated namespaces
 *        of its own and declared functions named as those of the group.
 */

// Each namespace declared here before the group is included takes the name of a namespace
// the headers use, so a name the headers write below it without the leading :: finds this
// namespace and breaks the build of this unit.
namespace scl
{
    namespace std
    {}

    namespace scl
    {}
} // namespace scl

namespace scl::detail
{
    namespace std
    {}

    namespace scl
    {}

    namespace detail
    {}

    namespace concepts
    {}

    namespace hash
    {}
} // namespace scl::detail

namespace scl::concepts
{
    namespace detail
    {}

    namespace concepts
    {}

    namespace hash
    {}
} // namespace scl::concepts

namespace scl::hash
{
    namespace std
    {}

    namespace scl
    {}

    namespace hash
    {}
} // namespace scl::hash

namespace scl::hash::detail
{
    namespace std
    {}

    namespace scl
    {}

    namespace detail
    {}

    namespace concepts
    {}

    namespace hash
    {}
} // namespace scl::hash::detail

namespace scl::hash::concepts
{
    namespace std
    {}

    namespace scl
    {}

    namespace detail
    {}

    namespace concepts
    {}

    namespace hash
    {}
} // namespace scl::hash::concepts

namespace own_names
{
    // A namespace named scl, nominated at global scope, makes a name written as scl:: outside
    // the namespace scl ambiguous.
    namespace scl
    {}

    namespace detail
    {}

    namespace hash
    {}

    // A name written as concepts:: at global scope finds these always-false concepts.
    namespace concepts
    {
        template <typename Type>
        concept byte_element = false;

        template <typename Type>
        concept integer_element = false;

        template <typename Range>
        concept hashable_range = false;

        template <typename Hasher>
        concept byte_hasher = false;
    } // namespace concepts
} // namespace own_names

using namespace own_names;

#include <scl/utility/hash.h>

#include <array>
#include <cstdint>
#include <string_view>
#include <vector>

// Types of the caller's own with functions named as those of the group, taking the types by
// an exact match, so a call the headers would write with no qualifier finds them by argument.
namespace own_names_adl
{
    enum class shade : unsigned char
    {
        dark = 'a',
        light = 'b'
    };

    enum class wide_shade : ::std::uint16_t
    {
        dark = 0x0201
    };

    /**
     * A text of the caller's own whose length gives bytes before the groups of four bytes, the
     * groups, a block of eight bytes and an overlapped tail.
     */
    using shade_text = ::std::array<shade, 14>;

    constexpr ::std::uint64_t fnv1a(shade_text const &, ::std::uint64_t = 0) { return 0; }

    constexpr ::std::uint64_t djb2(shade_text const &, ::std::uint64_t = 0) { return 0; }

    constexpr ::std::uint64_t sdbm(shade_text const &, ::std::uint64_t = 0) { return 0; }

    constexpr ::std::uint32_t jenkins_one_at_a_time(shade_text const &) { return 0; }

    constexpr ::std::uint64_t siphash(shade_text const &) { return 0; }

    constexpr ::std::uint64_t siphash(shade_text const &, ::scl::hash::siphash_key) { return 0; }

    constexpr ::std::uint8_t as_byte(shade) { return 0; }

    constexpr ::std::uint8_t as_byte(wide_shade) { return 0; }

    constexpr int byte_view(::std::vector<wide_shade> const &) { return 0; }

    constexpr int read_only(shade_text const &) { return 0; }

    constexpr int view_source(::std::vector<wide_shade> const &) { return 0; }

    template <typename Word>
    constexpr Word load_word(shade const *)
    {
        return 0;
    }

    template <auto Loop, typename Value, typename Step>
    constexpr Value fold_bytes(shade_text const &, Value, Step)
    {
        return 0;
    }
} // namespace own_names_adl

namespace
{
    /**
     * The text "ababababababab" as a range of an enumeration of the caller's own.
     */
    constexpr own_names_adl::shade_text shades{own_names_adl::shade::dark, own_names_adl::shade::light,
        own_names_adl::shade::dark, own_names_adl::shade::light, own_names_adl::shade::dark,
        own_names_adl::shade::light, own_names_adl::shade::dark, own_names_adl::shade::light,
        own_names_adl::shade::dark, own_names_adl::shade::light, own_names_adl::shade::dark,
        own_names_adl::shade::light, own_names_adl::shade::dark, own_names_adl::shade::light};

    /**
     * The text "ababa" as a range of an enumeration of the caller's own, whose length makes SipHash
     * read its tail as two words of four bytes.
     */
    constexpr ::std::array<own_names_adl::shade, 5> short_shades{own_names_adl::shade::dark,
        own_names_adl::shade::light, own_names_adl::shade::dark, own_names_adl::shade::light,
        own_names_adl::shade::dark};
} // namespace

/**
 * @test The function template scl::hash::fnv1a gives the value of the bytes of a range of
 *       the caller's own type beside the names of the caller.
 */
TEST(HashOwnNamesTest, Fnv1aGivesTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(::scl::hash::fnv1a(shades), ::scl::hash::fnv1a(::std::string_view{"ababababababab"}));
}

/**
 * @test The function template scl::hash::djb2 gives the value of the bytes of a range of
 *       the caller's own type beside the names of the caller.
 */
TEST(HashOwnNamesTest, Djb2GivesTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(::scl::hash::djb2(shades), ::scl::hash::djb2(::std::string_view{"ababababababab"}));
}

/**
 * @test The function template scl::hash::sdbm gives the value of the bytes of a range of
 *       the caller's own type beside the names of the caller.
 */
TEST(HashOwnNamesTest, SdbmGivesTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(::scl::hash::sdbm(shades), ::scl::hash::sdbm(::std::string_view{"ababababababab"}));
}

/**
 * @test The function template scl::hash::jenkins_one_at_a_time gives the value of the bytes of
 *       a range of the caller's own type beside the names of the caller.
 */
TEST(HashOwnNamesTest, JenkinsOneAtATimeGivesTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(
        ::scl::hash::jenkins_one_at_a_time(shades),
        ::scl::hash::jenkins_one_at_a_time(::std::string_view{"ababababababab"}));
}

/**
 * @test The function template scl::hash::siphash gives the value of the bytes of a range of
 *       the caller's own type beside the names of the caller, at compile time and at run time.
 */
TEST(HashOwnNamesTest, SiphashGivesTheValueBesideTheNamesOfTheCaller)
{
    STATIC_EXPECT_EQ(
        ::scl::hash::siphash(shades), ::scl::hash::siphash(::std::string_view{"ababababababab"}));
}

/**
 * @test The function template scl::hash::siphash gives the value of the bytes of a range of
 *       the caller's own type of five elements beside the names of the caller, at compile time
 *       and at run time.
 */
TEST(HashOwnNamesTest, SiphashGivesTheValueOfFiveElementsBesideTheNamesOfTheCaller)
{
    STATIC_EXPECT_EQ(::scl::hash::siphash(short_shades), ::scl::hash::siphash(::std::string_view{"ababa"}));
}

/**
 * @test The function template scl::hash::byte_view gives the bytes of a range of the caller's own
 *       type beside the names of the caller.
 */
TEST(HashOwnNamesTest, ByteViewGivesTheValueBesideTheNamesOfTheCaller)
{
    ::std::vector<own_names_adl::wide_shade> const wide{own_names_adl::wide_shade::dark};

    EXPECT_EQ(
        ::scl::hash::fnv1a(::scl::hash::byte_view(wide)),
        ::scl::hash::fnv1a(::std::string_view{"\x01\x02", 2}));
}

/**
 * @test The class template scl::hash::key holds the value of its hasher for a range of the caller's
 *       own type beside the names of the caller.
 */
TEST(HashOwnNamesTest, KeyGivesTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(
        ::scl::hash::key<::scl::hash::fnv1a_hasher>{shades}.value,
        ::scl::hash::fnv1a(::std::string_view{"ababababababab"}));
}

/**
 * @test A key of scl::hash::djb2_hasher holds the value of scl::hash::djb2 for a range of
 *       the caller's own type beside the names of the caller.
 */
TEST(HashOwnNamesTest, AKeyOfDjb2HasherHoldsTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(
        ::scl::hash::key<::scl::hash::djb2_hasher>{shades}.value,
        ::scl::hash::djb2(::std::string_view{"ababababababab"}));
}

/**
 * @test A key of scl::hash::sdbm_hasher holds the value of scl::hash::sdbm for a range of
 *       the caller's own type beside the names of the caller.
 */
TEST(HashOwnNamesTest, AKeyOfSdbmHasherHoldsTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(
        ::scl::hash::key<::scl::hash::sdbm_hasher>{shades}.value,
        ::scl::hash::sdbm(::std::string_view{"ababababababab"}));
}

/**
 * @test A key of scl::hash::jenkins_one_at_a_time_hasher holds the value of
 *       scl::hash::jenkins_one_at_a_time for a range of the caller's own type beside the names of
 *       the caller.
 */
TEST(HashOwnNamesTest, AKeyOfJenkinsOneAtATimeHasherHoldsTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(
        ::scl::hash::key<::scl::hash::jenkins_one_at_a_time_hasher>{shades}.value,
        ::scl::hash::jenkins_one_at_a_time(::std::string_view{"ababababababab"}));
}

/**
 * @test A key of scl::hash::siphash_hasher holds the value of scl::hash::siphash for a range
 *       of the caller's own type beside the names of the caller.
 */
TEST(HashOwnNamesTest, AKeyOfSiphashHasherHoldsTheValueBesideTheNamesOfTheCaller)
{
    EXPECT_EQ(::scl::hash::key<>{shades}.value, ::scl::hash::siphash(::std::string_view{"ababababababab"}));
}
