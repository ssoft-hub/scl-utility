/**
 * @example hash_concepts_example.cpp
 * @brief The element and the range the hash functions take, and a hash function of the caller's own
 *        constrained the way the library constrains its own.
 *
 * A hash function reads one byte per element, so its element is one byte of data. A bounded array
 * is refused, because its type gives the size of its storage rather than the length of the data in
 * it, and the caller names the bytes with a std::string_view or a std::span.
 */

#include <scl/utility/hash/concepts.h>
#include <scl/utility/hash/fnv1a.h>

#include <cstddef>
#include <cstdint>
#include <iostream>
#include <span>
#include <string_view>

//! [elements]
static_assert(scl::hash::concepts::byte_element<char>);
static_assert(scl::hash::concepts::byte_element<std::byte>);
static_assert(!scl::hash::concepts::byte_element<char16_t>);

static_assert(scl::hash::concepts::integer_element<char16_t>);
static_assert(!scl::hash::concepts::integer_element<double>);
//! [elements]

//! [array]
static_assert(scl::hash::concepts::hashable_range<std::string_view>);
static_assert(scl::hash::concepts::hashable_range<std::span<char const>>);
static_assert(!scl::hash::concepts::hashable_range<char const (&)[6]>);

static std::uint64_t hash_of_received(char const (&buffer)[64], std::size_t const length)
{
    return scl::hash::fnv1a(std::string_view{buffer, length});
}
//! [array]

//! [constrain]
template <scl::hash::concepts::hashable_range Range>
constexpr std::uint64_t rolling(Range && range)
{
    std::uint64_t value = 0;
    for (auto const element : range)
        value = (value * 31U) + static_cast<std::uint8_t>(element);
    return value;
}

static_assert(rolling(std::string_view{"ab"}) == (97U * 31U) + 98U);
//! [constrain]

int main()
{
    char buffer[64]{'a', 'b', 'c'};
    std::cout << (hash_of_received(buffer, 3) == scl::hash::fnv1a(std::string_view{"abc"})) << '\n'; // 1
}
