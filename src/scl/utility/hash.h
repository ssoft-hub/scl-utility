#pragma once

/**
 * @file hash.h
 * @brief ScL non-cryptographic hash utilities.
 * @details This header aggregates all ScL hash utilities.
 */

/**
 * @defgroup scl_utility_hash ScL Hash Utilities
 * @brief Hash functions over ranges of bytes and a typed hash value.
 * @{
 */

#include <scl/utility/hash/byte_view.h>
#include <scl/utility/hash/concepts.h>
#include <scl/utility/hash/djb2.h>
#include <scl/utility/hash/fnv1a.h>
#include <scl/utility/hash/jenkins_one_at_a_time.h>
#include <scl/utility/hash/key.h>
#include <scl/utility/hash/sdbm.h>
#include <scl/utility/hash/siphash.h>

/** @} */ // end of group scl_utility_hash
