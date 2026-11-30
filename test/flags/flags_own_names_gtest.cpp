#include <gtest_utils.h>

// Each namespace declared here before the group is included takes the name of a namespace the
// headers use, so a name the headers write below it without the leading :: finds this namespace
// and breaks the build of this unit: std:: and scl:: anywhere under scl, and detail:: and
// concepts:: inside scl::detail and scl::concepts.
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
} // namespace scl::detail

namespace scl::concepts
{
    namespace std
    {}

    namespace scl
    {}

    namespace detail
    {}

    namespace concepts
    {}
} // namespace scl::concepts

// A namespace named scl, nominated at global scope, makes a name written as scl:: outside the
// namespace scl ambiguous.
namespace own_names
{
    namespace scl
    {}

    namespace detail
    {}

    // A concept here, always false, answers for a name written as concepts:: at global scope.
    namespace concepts
    {
        template <typename Type>
        concept enum_type = false;
    } // namespace concepts
} // namespace own_names

using namespace own_names;

#include <scl/utility/flags.h>

#include <iterator>
#include <tuple>

namespace own_caller
{
    enum class permission
    {
        read,
        write,
        execute,
    };

    using permissions = ::scl::flags<permission>;
} // namespace own_caller

TEST(FlagsOwnNames, ConstructsBesideTheNamesOfTheCaller)
{
    STATIC_EXPECT_TRUE(
        own_caller::permissions{own_caller::permission::read}.contains(own_caller::permission::read));
}

TEST(FlagsOwnNames, QueriesBesideTheNamesOfTheCaller)
{
    constexpr own_caller::permissions held{own_caller::permission::read, own_caller::permission::write};

    STATIC_EXPECT_TRUE(held[own_caller::permission::write]);
    STATIC_EXPECT_TRUE(held.all_of(own_caller::permission::read, own_caller::permission::write));
    STATIC_EXPECT_TRUE(held.any_of(own_caller::permission::write));
    STATIC_EXPECT_TRUE(held.none_of(own_caller::permission::execute));
    STATIC_EXPECT_TRUE(held.all_of(own_caller::permissions{own_caller::permission::read}));
    STATIC_EXPECT_TRUE(held.any_of(own_caller::permissions{own_caller::permission::read}));
    STATIC_EXPECT_TRUE(held.none_of(own_caller::permissions{own_caller::permission::execute}));
    STATIC_EXPECT_TRUE(held.any());
    STATIC_EXPECT_FALSE(held.none());
    STATIC_EXPECT_FALSE(held.empty());
    STATIC_EXPECT_TRUE(static_cast<bool>(held));
    STATIC_EXPECT_EQ(held.size(), 2u);
    STATIC_EXPECT_EQ(own_caller::permissions::capacity(), 32u);
}

TEST(FlagsOwnNames, CombinesBesideTheNamesOfTheCaller)
{
    constexpr own_caller::permissions read{own_caller::permission::read};
    constexpr own_caller::permissions write{own_caller::permission::write};

    STATIC_EXPECT_EQ((read | write).size(), 2u);
    STATIC_EXPECT_TRUE((read & write).empty());
    STATIC_EXPECT_EQ((read ^ write).size(), 2u);
    STATIC_EXPECT_TRUE((read - read).empty());
    STATIC_EXPECT_EQ((read | own_caller::permission::write).size(), 2u);
    STATIC_EXPECT_TRUE((read & own_caller::permission::write).empty());
    STATIC_EXPECT_EQ((read ^ own_caller::permission::write).size(), 2u);
    STATIC_EXPECT_TRUE((read - own_caller::permission::read).empty());
    STATIC_EXPECT_TRUE(read != write);
}

TEST(FlagsOwnNames, ModifiesBesideTheNamesOfTheCaller)
{
    constexpr auto result = [] {
        own_caller::permissions held;
        held |= own_caller::permissions{own_caller::permission::read};
        held |= own_caller::permission::write;
        held &= own_caller::permissions{own_caller::permission::read, own_caller::permission::write};
        held &= own_caller::permission::read;
        held ^= own_caller::permissions{own_caller::permission::write};
        held ^= own_caller::permission::execute;
        held -= own_caller::permissions{own_caller::permission::write};
        held -= own_caller::permission::execute;
        return held;
    }();

    STATIC_EXPECT_TRUE(result == own_caller::permission::read);
}

TEST(FlagsOwnNames, ClearsBesideTheNamesOfTheCaller)
{
    constexpr auto result = [] {
        own_caller::permissions held{own_caller::permission::read};
        held.clear();
        return held;
    }();

    STATIC_EXPECT_TRUE(result.empty());
}

TEST(FlagsOwnNames, IteratesForwardBesideTheNamesOfTheCaller)
{
    static constexpr own_caller::permissions held{
        own_caller::permission::read, own_caller::permission::execute};
    constexpr auto second = [] {
        auto it = held.cbegin();
        ::std::ignore = it++;
        return *it;
    }();

    STATIC_EXPECT_TRUE(*held.begin() == own_caller::permission::read);
    STATIC_EXPECT_TRUE(second == own_caller::permission::execute);
    STATIC_EXPECT_TRUE(::std::next(held.begin(), 2) == held.end());
}

TEST(FlagsOwnNames, IteratesBackwardBesideTheNamesOfTheCaller)
{
    static constexpr own_caller::permissions held{
        own_caller::permission::read, own_caller::permission::execute};
    constexpr auto first = [] {
        auto it = held.cend();
        ::std::ignore = it--;
        --it;
        return *it;
    }();

    STATIC_EXPECT_TRUE(first == own_caller::permission::read);
    STATIC_EXPECT_TRUE(*held.rbegin() == own_caller::permission::execute);
    STATIC_EXPECT_TRUE(*held.crbegin() == own_caller::permission::execute);
    STATIC_EXPECT_TRUE(::std::next(held.crbegin(), 2) == held.crend());
}

#if SCL_HAS_FLAGS_ALL
TEST(FlagsOwnNames, AllAndComplementBesideTheNamesOfTheCaller)
{
    STATIC_EXPECT_EQ(own_caller::permissions::all().size(), 3u);
    STATIC_EXPECT_TRUE(~own_caller::permissions::all() == own_caller::permissions{});
}
#endif
