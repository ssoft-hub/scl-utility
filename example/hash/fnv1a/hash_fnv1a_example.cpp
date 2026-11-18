/**
 * @example hash_fnv1a_example.cpp
 * @brief Hashing text and bytes with scl::hash::fnv1a, chaining two ranges into one value and
 *        building a key with scl::hash::fnv1a_hasher.
 *
 * The function computes the FNV-1a hash value of a range of bytes, both at run time and at compile
 * time. A text spelled as "start"sv, a std::string or a std::span over its characters gives one
 * value. The second argument continues a previous value, so two ranges hashed one after the other
 * give the value of the two joined. The function object scl::hash::fnv1a_hasher computes the same
 * value for scl::hash::key.
 */

#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/key.h>

#include <cstdint>
#include <iostream>
#include <span>
#include <string>
#include <string_view>

using namespace std::string_view_literals;

//! [hash]
constexpr std::uint64_t start_id = scl::hash::fnv1a("start"sv);

static bool is_start(std::string const & command) { return scl::hash::fnv1a(command) == start_id; }
//! [hash]

//! [chain]
static_assert(scl::hash::fnv1a("bar"sv, scl::hash::fnv1a("foo"sv)) == scl::hash::fnv1a("foobar"sv));
static_assert(scl::hash::fnv1a(""sv) == 14695981039346656037ull);
//! [chain]

//! [hasher]
constexpr scl::hash::key<scl::hash::fnv1a_hasher> start_key{"start"sv};

static_assert(scl::hash::fnv1a_hasher{}("start"sv) == scl::hash::fnv1a("start"sv));
static_assert(start_key.value == scl::hash::fnv1a("start"sv));
//! [hasher]

int main()
{
    std::string const command{"start"};
    std::cout << is_start(command) << is_start("stop") << '\n'; // 10

    char const bytes[]{'s', 't', 'a', 'r', 't'};
    std::cout << (scl::hash::fnv1a(std::span{bytes}) == start_id) << '\n'; // 1
}
