/**
 * @example type_traits_constant_evaluated_example.cpp
 * @brief Computing the value of a constexpr function during compilation in a context that is not
 *        constant, while the same function still runs at run time.
 *
 * The expression `expr | scl::constant_evaluated` is a constant evaluation, so a compiler computes
 * its value while the program compiles, whatever the optimisation. The function called in `expr`
 * stays constexpr and is called at run time with values known only then.
 */

#include <scl/utility/type_traits/constant_evaluated.h>

#include <cstdint>
#include <iostream>
#include <string_view>
#include <type_traits>

//! [function]
constexpr std::uint32_t ipv4(std::string_view const text) noexcept
{
    std::uint32_t address = 0;
    std::uint32_t octet = 0;
    for (char const c : text)
    {
        if (c == '.')
        {
            address = (address << 8U) | octet;
            octet = 0;
        }
        else
        {
            octet = (octet * 10U) + static_cast<std::uint32_t>(c - '0');
        }
    }
    return (address << 8U) | octet;
}
//! [function]

//! [value]
static bool is_gateway(std::string_view const text)
{
    return ipv4(text) == (ipv4("192.168.0.1") | scl::constant_evaluated);
}
//! [value]

//! [call]
namespace
{
    struct pipe_source
    {
        std::uint32_t value;
    };

    // An operator | for any right operand, as a library of pipes declares it.
    template <typename Right>
    constexpr auto operator|(pipe_source const left, [[maybe_unused]] Right const & right) noexcept
    {
        return left.value;
    }
} // namespace

constexpr pipe_source local_host() noexcept { return {ipv4("127.0.0.1")}; }

// local_host() | scl::constant_evaluated would be ambiguous, and the call form is not.
static std::uint32_t local_address() { return scl::constant_evaluated(local_host()).value; }
//! [call]

//! [check]
constexpr bool computed_during_compilation() noexcept { return std::is_constant_evaluated(); }

static bool checked_at_run_time()
{
    return computed_during_compilation() | scl::constant_evaluated;
}
//! [check]

int main()
{
    std::cout << is_gateway("192.168.0.1") << is_gateway("10.0.0.1") << '\n';    // 10
    std::cout << checked_at_run_time() << computed_during_compilation() << '\n'; // 10
    std::cout << (local_address() == ipv4("127.0.0.1")) << '\n';                 // 1
}
