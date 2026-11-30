// expect: BitCount must be at least 33
// requires: reflection
#include <scl/utility/flags.h>

enum class with_gap
{
    first = 0,
    last = 32,
};

scl::flags<with_gap> const narrow{};
