#pragma once

/**
 * @file
 * @brief Strongly-typed hash value parameterized by a hash function.
 * @ingroup scl_utility_hash
 */

#include <scl/utility/hash/concepts.h>
#include <scl/utility/hash/siphash.h>

#include <concepts>
#include <cstddef>
#include <functional>
#include <string_view>
#include <type_traits>
#include <utility>

namespace scl::hash::concepts
{
    /**
     * @brief Satisfied when @p Hasher computes a hash value of type `Hasher::result_type` from text.
     * @ingroup scl_utility_hash
     *
     * An object of @p Hasher is created by default initialisation, and its constant call
     * operator takes a `std::string_view` and returns `Hasher::result_type`, an integer type.
     * The class template @ref scl::hash::key requires this of its hasher, so a type without such
     * a call operator is rejected where `key<Hasher>` is named rather than inside a constructor.
     *
     * @tparam Hasher  Type to check.
     */
    // clang-format off
    template <typename Hasher>
    concept byte_hasher = ::std::default_initializable<Hasher>
            && requires { typename Hasher::result_type; }
            && ::std::integral<typename Hasher::result_type>
            && requires(Hasher const & hasher, ::std::string_view const text) {
                   { hasher(text) } -> ::std::same_as<typename Hasher::result_type>;
               };
    // clang-format on
} // namespace scl::hash::concepts

namespace scl::hash
{
    /**
     * @brief Strongly-typed hash value parameterized by a hash function.
     * @ingroup scl_utility_hash
     *
     * Wraps the hash value produced by @p Hasher in a named type, preventing
     * accidental mixing of raw integers with hash values. The `value_type` and
     * width of the hash value are derived automatically from the hasher's return type:
     *
     * | Hasher                         | `value_type`    |
     * |--------------------------------|-----------------|
     * | `fnv1a_hasher`                 | `std::uint64_t` |
     * | `djb2_hasher`                  | `std::uint64_t` |
     * | `sdbm_hasher`                  | `std::uint64_t` |
     * | `siphash_hasher<Key>`          | `std::uint64_t` |
     * | `jenkins_one_at_a_time_hasher` | `std::uint32_t` |
     *
     * Key properties:
     * - **`constexpr`** — hash value computed at compile time.
     * - **Comparable** — `==`, `!=`, `<`, `<=`, `>`, `>=` via defaulted `<=>`.
     * - **`switch`/`case` label** — implicit conversion to `value_type` enables
     *   string-dispatching without `if`-`else` chains.
     * - **STL-compatible** — `std::hash<key<Hasher>>` is specialised for use in
     *   `std::unordered_map` / `std::unordered_set`.
     *
     * @tparam Hasher  A type satisfying @ref scl::hash::concepts::byte_hasher.
     *                 Defaults to `siphash_hasher<>`.
     *
     * @par Compile-time example (default key)
     * @code
     * #include <scl/utility/hash/key.h>
     *
     * #include <string_view>
     *
     * using namespace std::string_view_literals;
     *
     * constexpr scl::hash::key id{"my_event"sv};
     * static_assert(id == scl::hash::key{"my_event"sv});
     * static_assert(id != scl::hash::key{"other"sv});
     * @endcode
     *
     * @par Compile-time example (a caller's own key)
     * @code
     * #include <scl/utility/hash/key.h>
     *
     * #include <string_view>
     *
     * using namespace std::string_view_literals;
     *
     * constexpr scl::hash::siphash_key my_key{0xdeadbeefull, 0xcafebabeull};
     * using sip_key = scl::hash::key<scl::hash::siphash_hasher<my_key>>;
     * constexpr sip_key id{"my_event"sv};
     * @endcode
     *
     * @par Switch/case dispatching
     * @code
     * #include <scl/utility/hash/key.h>
     *
     * #include <string_view>
     *
     * using namespace std::string_view_literals;
     *
     * int handle(std::string_view command) {
     *     switch (scl::hash::key<>{command}) {
     *         case scl::hash::key<>{"start"sv}: return 1;
     *         case scl::hash::key<>{"stop"sv}:  return 2;
     *         default: return 0;
     *     }
     * }
     * @endcode
     *
     * @note A key holds the hash of the bytes it is given, whatever spells them, so a key
     *       built from `"start"sv` equals one built from a `std::string`, from a
     *       `std::array<char, 5>` or from a `std::span` over either. An array is refused;
     *       the concept @ref scl::hash::concepts::hashable_range gives the reason and what
     *       naming a partly filled buffer takes.
     */
    template <::scl::hash::concepts::byte_hasher Hasher = ::scl::hash::siphash_hasher<>>
    struct key
    {
        using hasher_type = Hasher;
        using value_type = Hasher::result_type;

        value_type value{};

        template <::scl::hash::concepts::hashable_range Range>
        explicit constexpr key(Range && range) /**/
            noexcept(noexcept(static_cast<Hasher const &>(Hasher{})(::std::declval<Range>())))
            requires(::std::invocable<Hasher const &, Range>) &&
            (::std::same_as<::std::invoke_result_t<Hasher const &, Range>, value_type>)
            : value{static_cast<Hasher const &>(Hasher{})(::std::forward<Range>(range))}
        {}

        [[nodiscard]]
        constexpr operator value_type() const noexcept
        {
            return value;
        }

        [[nodiscard]]
        friend constexpr auto operator<=>(key const &, key const &) noexcept = default;
    };

} // namespace scl::hash

/**
 * @brief `std::hash` partial specialisation for all `scl::hash::key<Hasher>`.
 * @ingroup scl_utility_hash
 */
template <typename Hasher>
// NOLINTNEXTLINE(bugprone-std-namespace-modification)
struct std::hash<::scl::hash::key<Hasher>>
{
    [[nodiscard]]
    constexpr ::std::size_t operator()(::scl::hash::key<Hasher> const & k) const noexcept
    {
        return ::std::hash<typename ::scl::hash::key<Hasher>::value_type>{}(k.value);
    }
};

// =============================================================================
// Documentation
// =============================================================================

/**
 * @typedef scl::hash::key::hasher_type
 * @brief The hasher type used to produce this hash value.
 */

/**
 * @typedef scl::hash::key::value_type
 * @brief Underlying integer type — deduced from the hasher's `result_type`.
 */

/**
 * @var scl::hash::key::value
 * @brief The hash value itself.
 */

/**
 * @fn scl::hash::key::key(Range && range)
 * @brief Constructs the hash value by hashing @p range with @p Hasher.
 *
 * @tparam Range  Any type satisfying @ref scl::hash::concepts::hashable_range - a range of
 *                trivially copyable non-empty elements one byte wide that is not a bounded
 *                array.
 * @param  range  Input range (e.g. `std::string`, `std::span<std::byte>`, `"text"sv`).
 */

/**
 * @fn scl::hash::key::operator value_type() const
 * @brief Implicit conversion to the raw integer hash value.
 * @return The hash value `Hasher` produced for the range this key was built from, which
 *         is what lets a key stand where an integer is expected.
 */

/**
 * @fn scl::hash::key::operator<=>(key const &, key const &)
 * @brief Three-way comparison (generates ==, !=, <, <=, >, >=).
 */

/**
 * @fn std::hash< ::scl::hash::key< Hasher > >::operator()(::scl::hash::key< Hasher > const & k) const
 * @brief Returns the hash value already held by @p k, narrowed to `std::size_t`.
 *
 * The stored value is the hash: `key` is produced by a hasher, so rehashing it would
 * only cost work without adding distribution.
 *
 * @param  k  Key whose hash value is returned.
 * @return The stored hash value as `std::size_t`.
 */
