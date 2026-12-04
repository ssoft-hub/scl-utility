/**
 * @example hash_key_example.cpp
 * @brief Building scl::hash::key values, dispatching on them in a switch statement, keeping them in
 *        a standard container and computing them with a hasher of the caller's own.
 *
 * A key holds the hash value of the bytes it was built from, whatever type spells them. It converts
 * to its integer value implicitly, so a key stands as the condition of a switch statement, and
 * a key built at compile time stands as a case label. The specialisation std::hash for keys
 * returns the value a key holds.
 */

#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/key.h>

#include <array>
#include <cstdint>
#include <iostream>
#include <string_view>
#include <unordered_map>

using namespace std::string_view_literals;

//! [construct]
constexpr scl::hash::key<> by_default{"start"sv};
constexpr scl::hash::key<scl::hash::fnv1a_hasher> by_fnv1a{"start"sv};

constexpr std::array<char, 5> held{'s', 't', 'a', 'r', 't'};
static_assert(scl::hash::key<>{held} == by_default);
static_assert(scl::hash::key{"start"sv} == by_default);
static_assert(by_fnv1a.value == scl::hash::fnv1a("start"sv));
//! [construct]

//! [switch]
static int code_of(std::string_view const command)
{
    switch (scl::hash::key<>{command})
    {
    case scl::hash::key<>{"start"sv}:
        return 1;
    case scl::hash::key<>{"stop"sv}:
        return 2;
    default:
        return 0;
    }
}
//! [switch]

//! [container]
static std::unordered_map<scl::hash::key<>, int> registry()
{
    return {
        {scl::hash::key<>{"alpha"sv}, 1},
        { scl::hash::key<>{"beta"sv}, 2}
    };
}
//! [container]

//! [own_hasher]
struct length_hasher
{
    using result_type = std::uint64_t;

    constexpr result_type operator()(std::string_view const text) const noexcept
    {
        return text.size();
    }
};

static_assert(scl::hash::concepts::byte_hasher<length_hasher>);
static_assert(scl::hash::key<length_hasher>{"start"sv}.value == 5);
//! [own_hasher]

int main()
{
    std::cout << code_of("start") << code_of("stop") << code_of("pause") << '\n'; // 120
    std::cout << registry().at(scl::hash::key<>{"beta"sv}) << '\n';               // 2
}
