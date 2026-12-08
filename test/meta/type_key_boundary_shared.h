#pragma once

#include <scl/utility/meta/type_key.h>

// CMake defines utility_meta_shared_EXPORTS while it builds the shared library of these tests.
#if defined(_WIN32) && defined(utility_meta_shared_EXPORTS)
#define SCL_TEST_BOUNDARY_API __declspec(dllexport)
#elif defined(_WIN32)
#define SCL_TEST_BOUNDARY_API __declspec(dllimport)
#else
#define SCL_TEST_BOUNDARY_API
#endif

/**
 * @brief Keys that the shared library of these tests reads on its side of the module boundary.
 */
SCL_TEST_BOUNDARY_API ::scl::type_key const & boundary_shared_duck_key() noexcept;
SCL_TEST_BOUNDARY_API ::scl::type_key const & boundary_shared_goose_key() noexcept;
