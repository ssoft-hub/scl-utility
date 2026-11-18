/**
 * @example hash_key_nttp_example.cpp
 * @brief scl::hash::key as a non-type template parameter: a type tagged by a string,
 *        a specialisation selected by a string, and dispatch on a string known at compile time.
 *
 * A key is a structural type, because every data member of it is public and of an integer type,
 * so C++20 admits a key as a template argument. Two keys with one hash value are one template
 * argument, whatever bytes they were built from, and keys with different values are different ones.
 */

#include <scl/utility/hash/key.h>

#include <iostream>
#include <string_view>
#include <type_traits>

using namespace std::string_view_literals;

//! [tag]
template <scl::hash::key<> Tag>
struct event
{
    static constexpr scl::hash::key<> id = Tag;
};

using start_event = event<scl::hash::key<>{"start"sv}>;
using stop_event = event<scl::hash::key<>{"stop"sv}>;

static_assert(!std::is_same_v<start_event, stop_event>);
static_assert(std::is_same_v<start_event, event<scl::hash::key<>{"start"sv}>>);
//! [tag]

//! [specialise]
template <scl::hash::key<> Command>
struct handler
{
    static void execute() { std::cout << "unknown\n"; }
};

template <>
struct handler<scl::hash::key<>{"start"sv}>
{
    static void execute() { std::cout << "starting\n"; }
};

template <>
struct handler<scl::hash::key<>{"stop"sv}>
{
    static void execute() { std::cout << "stopping\n"; }
};
//! [specialise]

//! [dispatch]
template <scl::hash::key<> Command>
void dispatch()
{
    handler<Command>::execute();
}
//! [dispatch]

int main()
{
    dispatch<scl::hash::key<>{"start"sv}>();  // starting
    dispatch<scl::hash::key<>{"stop"sv}>();   // stopping
    dispatch<scl::hash::key<>{"reboot"sv}>(); // unknown
}
