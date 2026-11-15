// expect: BitCount leaves no room to round up to whole bytes
#include <scl/utility/flags.h>

#include <cstddef>

enum class single
{
    value,
};

scl::flags<single, static_cast<::std::size_t>(-7)> const too_wide{};
