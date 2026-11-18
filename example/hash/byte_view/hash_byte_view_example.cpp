/**
 * @example hash_byte_view_example.cpp
 * @brief Hashing a range whose elements are wider than a byte through scl::hash::byte_view.
 *
 * The hash functions read one byte per element, so they take a range of one-byte elements only.
 * Each code unit of a std::u16string_view carries two bytes, and a hash function given one does not
 * compile. The function template scl::hash::byte_view states which bytes are hashed: every byte of
 * every element, the least significant first.
 */

#include <scl/utility/hash/byte_view.h>
#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/key.h>

#include <cstdint>
#include <iostream>
#include <span>
#include <string_view>
#include <vector>

using namespace std::string_view_literals;

//! [wide]
constexpr std::uint64_t wide_start = scl::hash::fnv1a(scl::hash::byte_view(u"start"sv));

static_assert(wide_start != scl::hash::fnv1a("start"sv));
static_assert(
    scl::hash::fnv1a(scl::hash::byte_view(u"\u0100"sv)) !=
    scl::hash::fnv1a(scl::hash::byte_view(u"\u0200"sv)));
//! [wide]

//! [order]
constexpr std::uint32_t numbers[]{0x04030201U};

static_assert(
    scl::hash::fnv1a(scl::hash::byte_view(std::span{numbers})) == scl::hash::fnv1a("\x01\x02\x03\x04"sv));
//! [order]

//! [narrow]
static_assert(scl::hash::fnv1a(scl::hash::byte_view("start"sv)) == scl::hash::fnv1a("start"sv));
//! [narrow]

//! [switch]
static int code_of(std::u16string_view const command)
{
    switch (scl::hash::key<>{scl::hash::byte_view(command)})
    {
    case scl::hash::key<>{scl::hash::byte_view(u"start"sv)}:
        return 1;
    case scl::hash::key<>{scl::hash::byte_view(u"stop"sv)}:
        return 2;
    default:
        return 0;
    }
}
//! [switch]

int main()
{
    std::cout << code_of(u"start") << code_of(u"stop") << code_of(u"pause") << '\n'; // 120

    std::vector<std::uint32_t> const identifiers{1U, 2U, 3U};
    std::cout << (scl::hash::fnv1a(scl::hash::byte_view(identifiers)) != 0) << '\n'; // 1
}
