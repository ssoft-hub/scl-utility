// expect: an enumerator of Enum has a negative value
// requires: reflection
#include <scl/utility/flags.h>

enum class with_invalid
{
    invalid = -1,
    read,
};

scl::flags<with_invalid> const negative{};
