// expect: an enumerator of Enum exceeds every width
// requires: reflection
#include <scl/utility/flags.h>

#include <cstdint>

enum class with_top : std::uint64_t
{
    top = static_cast<std::uint64_t>(-1),
};

scl::flags<with_top> const beyond{};
