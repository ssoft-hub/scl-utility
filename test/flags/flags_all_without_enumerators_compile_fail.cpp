// expect: all\(\) needs the enumerators of Enum
// requires: reflection
#include <scl/utility/flags.h>

enum class opaque : int;

auto const every = scl::flags<opaque>::all();
