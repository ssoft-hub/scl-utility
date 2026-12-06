#pragma once

#include <scl/utility/meta/type_key.h>

/**
 * @brief Keys that type_key_cross_tu_provider_gtest.cpp reads in its own translation unit, for
 *        type_key_cross_tu_gtest.cpp to compare with the keys of its own types.
 */
::scl::type_key const & cross_tu_provider_duck_key() noexcept;
::scl::type_key const & cross_tu_provider_goose_key() noexcept;
::scl::type_key const & cross_tu_provider_arrow_copy() noexcept;
::scl::type_key const & cross_tu_provider_arrow_key() noexcept;
::scl::type_key const & cross_tu_provider_member_key() noexcept;
::scl::type_key const & cross_tu_provider_nested_duck_key() noexcept;
