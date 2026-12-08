#include <meta/type_key_boundary_shared.h>
#include <meta/type_key_shared_type.h>

#include <scl/utility/meta/type_key.h>

/**
 * @brief Same-named TU-local type as in type_key_boundary_gtest.cpp, on the
 *        shared-library side of the module boundary.
 */
namespace
{
    struct BoundaryDuck
    {};
} // namespace

::scl::type_key const & boundary_shared_duck_key() noexcept
{
    return ::scl::type_key_of<BoundaryDuck>();
}

::scl::type_key const & boundary_shared_goose_key() noexcept
{
    return ::scl::type_key_of<TypeKeyShared::Goose>();
}
