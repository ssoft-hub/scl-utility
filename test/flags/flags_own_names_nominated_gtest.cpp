#include <gtest_utils.h>

// This unit declares no namespace std inside scl, since such a declaration is found first and
// hides the nominated one.

// A namespace holding std, nominated inside the namespace scl, makes a name written as std::
// there ambiguous.
namespace own_names
{
    namespace std
    {}

    namespace scl
    {}

    namespace detail
    {}

    namespace concepts
    {}
} // namespace own_names

namespace scl
{
    using namespace ::own_names;
} // namespace scl

#include <scl/utility/flags.h>

#include <iterator>
#include <tuple>

namespace nominating_caller
{
    enum class permission
    {
        read,
        write,
        execute,
    };

    using permissions = ::scl::flags<permission>;
} // namespace nominating_caller

TEST(FlagsOwnNamesNominatedInScl, ConstructsBesideTheNamesOfTheCaller)
{
    STATIC_EXPECT_TRUE(
        nominating_caller::permissions{nominating_caller::permission::read}.contains(
            nominating_caller::permission::read));
}

TEST(FlagsOwnNamesNominatedInScl, QueriesBesideTheNamesOfTheCaller)
{
    constexpr nominating_caller::permissions held{
        nominating_caller::permission::read, nominating_caller::permission::write};

    STATIC_EXPECT_TRUE(held[nominating_caller::permission::write]);
    STATIC_EXPECT_TRUE(
        held.all_of(nominating_caller::permission::read, nominating_caller::permission::write));
    STATIC_EXPECT_TRUE(held.any_of(nominating_caller::permission::write));
    STATIC_EXPECT_TRUE(held.none_of(nominating_caller::permission::execute));
    STATIC_EXPECT_TRUE(held.all_of(nominating_caller::permissions{nominating_caller::permission::read}));
    STATIC_EXPECT_TRUE(held.any_of(nominating_caller::permissions{nominating_caller::permission::read}));
    STATIC_EXPECT_TRUE(
        held.none_of(nominating_caller::permissions{nominating_caller::permission::execute}));
    STATIC_EXPECT_TRUE(held.any());
    STATIC_EXPECT_FALSE(held.none());
    STATIC_EXPECT_FALSE(held.empty());
    STATIC_EXPECT_TRUE(static_cast<bool>(held));
    STATIC_EXPECT_EQ(held.size(), 2u);
    STATIC_EXPECT_EQ(nominating_caller::permissions::capacity(), 32u);
}

TEST(FlagsOwnNamesNominatedInScl, CombinesBesideTheNamesOfTheCaller)
{
    constexpr nominating_caller::permissions read{nominating_caller::permission::read};
    constexpr nominating_caller::permissions write{nominating_caller::permission::write};

    STATIC_EXPECT_EQ((read | write).size(), 2u);
    STATIC_EXPECT_TRUE((read & write).empty());
    STATIC_EXPECT_EQ((read ^ write).size(), 2u);
    STATIC_EXPECT_TRUE((read - read).empty());
    STATIC_EXPECT_EQ((read | nominating_caller::permission::write).size(), 2u);
    STATIC_EXPECT_TRUE((read & nominating_caller::permission::write).empty());
    STATIC_EXPECT_EQ((read ^ nominating_caller::permission::write).size(), 2u);
    STATIC_EXPECT_TRUE((read - nominating_caller::permission::read).empty());
    STATIC_EXPECT_TRUE(read != write);
}

TEST(FlagsOwnNamesNominatedInScl, ModifiesBesideTheNamesOfTheCaller)
{
    constexpr auto result = [] {
        nominating_caller::permissions held;
        held |= nominating_caller::permissions{nominating_caller::permission::read};
        held |= nominating_caller::permission::write;
        held &= nominating_caller::permissions{
            nominating_caller::permission::read, nominating_caller::permission::write};
        held &= nominating_caller::permission::read;
        held ^= nominating_caller::permissions{nominating_caller::permission::write};
        held ^= nominating_caller::permission::execute;
        held -= nominating_caller::permissions{nominating_caller::permission::write};
        held -= nominating_caller::permission::execute;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == nominating_caller::permission::read);
}

TEST(FlagsOwnNamesNominatedInScl, ClearsBesideTheNamesOfTheCaller)
{
    constexpr auto result = [] {
        nominating_caller::permissions held{nominating_caller::permission::read};
        held.clear();
        return held;
    }();

    STATIC_EXPECT_TRUE(result.empty());
}

TEST(FlagsOwnNamesNominatedInScl, IteratesForwardBesideTheNamesOfTheCaller)
{
    static constexpr nominating_caller::permissions held{
        nominating_caller::permission::read, nominating_caller::permission::execute};
    constexpr auto second = [] {
        auto it = held.cbegin();
        ::std::ignore = it++;
        return *it;
    }();

    STATIC_EXPECT_TRUE(*held.begin() == nominating_caller::permission::read);
    STATIC_EXPECT_TRUE(second == nominating_caller::permission::execute);
    STATIC_EXPECT_TRUE(::std::next(held.begin(), 2) == held.end());
}

TEST(FlagsOwnNamesNominatedInScl, IteratesBackwardBesideTheNamesOfTheCaller)
{
    static constexpr nominating_caller::permissions held{
        nominating_caller::permission::read, nominating_caller::permission::execute};
    constexpr auto first = [] {
        auto it = held.cend();
        ::std::ignore = it--;
        --it;
        return *it;
    }();

    STATIC_EXPECT_TRUE(first == nominating_caller::permission::read);
    STATIC_EXPECT_TRUE(*held.rbegin() == nominating_caller::permission::execute);
    STATIC_EXPECT_TRUE(*held.crbegin() == nominating_caller::permission::execute);
    STATIC_EXPECT_TRUE(::std::next(held.crbegin(), 2) == held.crend());
}

#if SCL_HAS_FLAGS_ALL
TEST(FlagsOwnNamesNominatedInScl, AllAndComplementBesideTheNamesOfTheCaller)
{
    STATIC_EXPECT_EQ(nominating_caller::permissions::all().size(), 3u);
    STATIC_EXPECT_TRUE(~nominating_caller::permissions::all() == nominating_caller::permissions{});
}
#endif
