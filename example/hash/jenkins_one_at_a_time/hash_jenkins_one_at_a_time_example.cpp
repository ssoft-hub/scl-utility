/**
 * @example hash_jenkins_one_at_a_time_example.cpp
 * @brief Hashing text into 32 bits with scl::hash::jenkins_one_at_a_time, and building a key with
 *        scl::hash::jenkins_one_at_a_time_hasher.
 *
 * The function computes the 32-bit hash value of Bob Jenkins' one-at-a-time algorithm, both at run
 * time and at compile time. The algorithm ends with a final mixing step, and the function takes
 * no initial value. The function object scl::hash::jenkins_one_at_a_time_hasher computes the same
 * value for scl::hash::key.
 */

#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>

#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

using namespace std::string_view_literals;

//! [hash]
constexpr std::uint32_t start_id = scl::hash::jenkins_one_at_a_time("start"sv);

static bool is_start(std::string const & command)
{
    return scl::hash::jenkins_one_at_a_time(command) == start_id;
}
//! [hash]

//! [hasher]
constexpr scl::hash::key<scl::hash::jenkins_one_at_a_time_hasher> start_key{"start"sv};

static_assert(
    scl::hash::jenkins_one_at_a_time_hasher{}("start"sv) == scl::hash::jenkins_one_at_a_time("start"sv));
static_assert(start_key.value == scl::hash::jenkins_one_at_a_time("start"sv));
//! [hasher]

int main()
{
    std::string const command{"start"};
    std::cout << is_start(command) << is_start("stop") << '\n'; // 10
}
