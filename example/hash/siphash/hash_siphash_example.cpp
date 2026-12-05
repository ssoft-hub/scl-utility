/**
 * @example hash_siphash_example.cpp
 * @brief Hashing with scl::hash::siphash under the default key, a fixed key and a random key.
 *
 * SipHash-2-4 takes a 128-bit secret key besides the bytes. A fixed key serves identifiers computed
 * at compile time. A key drawn at run time keeps a caller who does not know it from choosing inputs
 * that collide in a hash table. The hasher scl::hash::siphash_hasher carries its key as a template
 * argument, so hashers with different keys are different types.
 */

#include <scl/utility/hash/siphash.h>

#include <cstdint>
#include <iostream>
#include <random>
#include <string>
#include <string_view>
#include <type_traits>

using namespace std::string_view_literals;

//! [fixed]
constexpr scl::hash::siphash_key fixed_key{.k0 = 0x0123456789abcdefULL, .k1 = 0xfedcba9876543210ULL};

constexpr std::uint64_t by_default = scl::hash::siphash("start"sv);
constexpr std::uint64_t by_fixed = scl::hash::siphash("start"sv, fixed_key);

static_assert(by_default != by_fixed);
//! [fixed]

//! [random]
static scl::hash::siphash_key random_key()
{
    std::random_device device;
    std::uniform_int_distribution<std::uint64_t> distribution;
    return {.k0 = distribution(device), .k1 = distribution(device)};
}

static std::uint64_t bucket_of(
    std::string const & text, scl::hash::siphash_key const key, std::uint64_t const buckets)
{
    return scl::hash::siphash(text, key) % buckets;
}
//! [random]

//! [hasher]
constexpr scl::hash::siphash_key program_key{.k0 = 0x1122334455667788ULL, .k1 = 0x99aabbccddeeff00ULL};

using default_hasher = scl::hash::siphash_hasher<>;
using program_hasher = scl::hash::siphash_hasher<program_key>;

static_assert(!std::is_same_v<default_hasher, program_hasher>);
static_assert(program_hasher{}("start"sv) == scl::hash::siphash("start"sv, program_key));
//! [hasher]

int main()
{
    scl::hash::siphash_key const key = random_key();
    std::cout << (bucket_of("start", key, 16) < 16) << '\n'; // 1
}
