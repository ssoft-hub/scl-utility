/**
 * @example hash_sdbm_example.cpp
 * @brief Hashing text and bytes with scl::hash::sdbm, chaining two ranges into one value and
 *        building a key with scl::hash::sdbm_hasher.
 *
 * The function computes the SDBM hash value of a range of bytes, both at run time and at compile
 * time. A text spelled as "start"sv, a std::string or a std::span over its characters gives one
 * value. The second argument continues a previous value, so two ranges hashed one after the other
 * give the value of the two joined. The function object scl::hash::sdbm_hasher computes the same
 * value for scl::hash::key.
 */

#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>

#include <cstdint>
#include <iostream>
#include <span>
#include <string>
#include <string_view>

using namespace std::string_view_literals;

//! [hash]
constexpr std::uint64_t start_id = scl::hash::sdbm("start"sv);

static bool is_start(std::string const & command) { return scl::hash::sdbm(command) == start_id; }
//! [hash]

//! [chain]
static_assert(scl::hash::sdbm("bar"sv, scl::hash::sdbm("foo"sv)) == scl::hash::sdbm("foobar"sv));
static_assert(scl::hash::sdbm(""sv) == 0ull);
//! [chain]

//! [hasher]
constexpr scl::hash::key<scl::hash::sdbm_hasher> start_key{"start"sv};

static_assert(scl::hash::sdbm_hasher{}("start"sv) == scl::hash::sdbm("start"sv));
static_assert(start_key.value == scl::hash::sdbm("start"sv));
//! [hasher]

int main()
{
    std::string const command{"start"};
    std::cout << is_start(command) << is_start("stop") << '\n'; // 10

    char const bytes[]{'s', 't', 'a', 'r', 't'};
    std::cout << (scl::hash::sdbm(std::span{bytes}) == start_id) << '\n'; // 1
}
