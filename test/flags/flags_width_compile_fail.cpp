// expect: BitCount leaves no room to round up to whole words
#include <scl/utility/flags.h>

#include <cstddef>

enum class single
{
    value,
};

scl::flags<single, static_cast<::std::size_t>(-63)> const too_wide{};
