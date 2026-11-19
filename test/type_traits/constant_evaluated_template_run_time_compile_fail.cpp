// expect: constant expression
#include <scl/utility/type_traits/constant_evaluated.h>

template <typename Value>
constexpr Value twice(Value const value)
{
    return (value * 2) | scl::constant_evaluated;
}

int caller(int const value) { return twice(value); }
