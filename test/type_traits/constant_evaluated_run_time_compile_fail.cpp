// expect: constant expression
#include <scl/utility/type_traits/constant_evaluated.h>

int caller(int const value) { return value | scl::constant_evaluated; }
