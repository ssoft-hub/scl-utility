/**
 * @example flags_common_example.cpp
 * @brief Keeping a set of permissions in scl::flags, combining and querying sets, iterating one.
 *
 * The set of all permissions is `constexpr`, so the build fails once an enumerator beyond
 * the width of the set joins it. Two sets combine through the operators of set algebra, a set
 * tells whether it holds values or the values of another set, and iteration yields the values
 * a set holds.
 */

#include <scl/utility/flags.h>

#include <iostream>

//! [declare]
enum class permission
{
    read,
    write,
    execute,
    remove,
};

using permissions = scl::flags<permission>;
//! [declare]

//! [universe]
constexpr permissions all_permissions{
    permission::read, permission::write, permission::execute, permission::remove};
//! [universe]

//! [width]
using small_permissions = scl::flags<permission, 4>;

static_assert(small_permissions::capacity() == 4);
static_assert(permissions::capacity() == 32);
//! [width]

//! [membership]
constexpr permissions granted{permission::read, permission::write};

static_assert(granted[permission::read]);
static_assert(granted.all_of(permission::read, permission::write));
static_assert(granted.any_of(permission::write, permission::execute));
static_assert(granted.none_of(permission::remove));

static_assert(granted.all_of(permissions{permission::read}));
static_assert(granted.any_of(permissions{permission::write}));
static_assert(granted.none_of(permissions{permission::remove}));

static_assert(granted.any());
static_assert(!granted.none());
static_assert(!granted.all_of(all_permissions));
static_assert(granted.size() == 2);
//! [membership]

//! [convert]
constexpr bool allows(permissions held, permissions required) { return held.all_of(required); }

static_assert(allows(granted, permission::read));
static_assert(permissions{permission::read} == permission::read);
static_assert(granted != permission::read);
//! [convert]

//! [algebra]
constexpr permissions required{permission::read, permission::execute};

constexpr permissions granted_or_required{permission::read, permission::write, permission::execute};

static_assert((granted | required) == granted_or_required);
static_assert((granted & required) == permissions{permission::read});
static_assert((granted ^ required) == permissions{permission::write, permission::execute});
static_assert((granted - required) == permissions{permission::write});
static_assert((granted | permission::remove).size() == 3);

static_assert((all_permissions - granted) == permissions{permission::execute, permission::remove});

constexpr permissions effective = [] {
    permissions result{permission::read};
    result |= permission::write;
    result -= permission::read;
    return result;
}();
static_assert(effective == permissions{permission::write});
//! [algebra]

//! [all]
#if SCL_HAS_FLAGS_ALL
static_assert(permissions::all() == all_permissions);
static_assert(~granted == permissions{permission::execute, permission::remove});
#endif
//! [all]

//! [iteration]
static void print(permissions const & set)
{
    for (permission const value : set)
        std::cout << ' ' << static_cast<int>(value);
    std::cout << " |";

    for (auto it = set.rbegin(); it != set.rend(); ++it)
        std::cout << ' ' << static_cast<int>(*it);

    std::cout << " (" << set.size() << " of " << permissions::capacity() << ")\n";
}
//! [iteration]

int main(int, char **)
{
    std::cout << "granted: ";
    print(granted); // 0 1 | 1 0 (2 of 32)

    std::cout << "missing: ";
    print(required - granted); // 2 | 2 (1 of 32)

    std::cout << "unheld:  ";
    print(all_permissions - granted); // 2 3 | 3 2 (2 of 32)

    return {};
}
