#pragma once

/**
 * @file
 * @brief Hash value of a range of bytes, typed by the hasher that computed it.
 * @ingroup scl_utility_hash
 */

#include <scl/utility/hash/concepts.h>
#include <scl/utility/hash/siphash.h>

#include <compare>
#include <concepts>
#include <cstddef>
#include <functional>
#include <string_view>
#include <type_traits>
#include <utility>

namespace scl::hash::concepts
{
    /**
     * @brief Satisfied when @p Hasher computes a hash value of type `Hasher::result_type` from
     *        text.
     * @ingroup scl_utility_hash
     *
     * An object of @p Hasher can be default-initialised, and its constant call operator takes
     * a `std::string_view` and returns `Hasher::result_type`, an integer type. The class template
     * @ref scl::hash::key requires this of its hasher, so a type without such a call operator is
     * rejected where `key<Hasher>` is named rather than inside a constructor.
     *
     * @snippet hash/key/hash_key_example.cpp own_hasher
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
     * @brief Hash value of a range of bytes, typed by the hasher that computed it.
     * @ingroup scl_utility_hash
     *
     * The constructor hashes a range with @p Hasher, and the key holds the result in the data
     * member `value`. A key is built in constant evaluation where the range is a constant and
     * creating `Hasher{}` and calling it on the range are constant expressions, as they are for
     * every hasher of the group. A hasher of the group reads the bytes, whatever type spells them,
     * so a key built from `"start"sv` equals one built from a `std::string` or
     * a `std::array<char, 5>` holding the same characters.
     *
     * @snippet hash/key/hash_key_example.cpp construct
     *
     * A key converts to its value implicitly, so it stands as the condition of a switch statement,
     * and a key built in constant evaluation stands as a case label. The operator `<=>` is
     * defaulted, so keys of one type compare by their values.
     *
     * @snippet hash/key/hash_key_example.cpp switch
     *
     * The specialisation `std::hash<scl::hash::key<Hasher>>` returns the value of a key, so a key
     * serves as the key of `std::unordered_map` and `std::unordered_set`.
     *
     * @snippet hash/key/hash_key_example.cpp container
     *
     * A key is a structural type, so it serves as a template argument.
     *
     * @snippet hash/key_nttp/hash_key_nttp_example.cpp tag
     *
     * @tparam Hasher  Type of the hasher, satisfying the concept
     *                 @ref scl::hash::concepts::byte_hasher, by default
     *                 @ref scl::hash::siphash_hasher with the default key.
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

    /**
     * @brief Deduces the type `key<>` of a key built from a range, such as `key{"start"sv}`.
     * @ingroup scl_utility_hash
     *
     * @snippet hash/key/hash_key_example.cpp construct
     *
     * @tparam Range  Type of the range, satisfying the concept
     *                @ref scl::hash::concepts::hashable_range.
     */
    template <::scl::hash::concepts::hashable_range Range>
    key(Range &&) -> key<>;

    /**
     * @brief Refuses to compare a key with a key of another hasher or with a value that converts to
     *        the hash value type and not to the key, such as an integer, a floating-point number or
     *        an enumerator of an unscoped enumeration.
     * @ingroup scl_utility_hash
     *
     * A hash value has a meaning only beside the values of its own hasher. A key of another hasher
     * holds the value of another hasher, and an integer holds the value of no known hasher, so such
     * a comparison would answer nothing a caller asks. A key converts to its value implicitly, so
     * without this operator the comparison would compare two integers. An object that converts to
     * the key, such as an object of a derived class, compares with it as a key. An operand that
     * does not convert to the hash value type, such as `std::optional<key>`, keeps its own
     * comparison, and so does a comparison declared for the key type itself.
     *
     * @snippet hash/key/hash_key_example.cpp refused
     *
     * @tparam Hasher  Type of the hasher of the key.
     * @tparam Other   Type of the other operand, on either side, that converts to the hash value
     *                 type and not to the key.
     */
    template <typename Hasher, typename Other>
    constexpr bool operator==(::scl::hash::key<Hasher> const &, Other const &)
        requires(!::std::convertible_to<Other const &, ::scl::hash::key<Hasher> const &>) &&
        (::std::convertible_to<Other const &, typename ::scl::hash::key<Hasher>::value_type>)
    = delete;

    /**
     * @brief Refuses to order a key against a key of another hasher or a value that converts to
     *        the hash value type and not to the key, for the reason the deleted operator `==`
     *        beside it gives.
     * @ingroup scl_utility_hash
     *
     * @snippet hash/key/hash_key_example.cpp refused
     *
     * @tparam Hasher  Type of the hasher of the key.
     * @tparam Other   Type of the other operand, on either side, that converts to the hash value
     *                 type and not to the key.
     */
    template <typename Hasher, typename Other>
    constexpr ::std::strong_ordering operator<=>(::scl::hash::key<Hasher> const &, Other const &)
        requires(!::std::convertible_to<Other const &, ::scl::hash::key<Hasher> const &>) &&
        (::std::convertible_to<Other const &, typename ::scl::hash::key<Hasher>::value_type>)
    = delete;

} // namespace scl::hash

/**
 * @brief Specialisation of `std::hash` for every @ref scl::hash::key.
 * @ingroup scl_utility_hash
 *
 * @snippet hash/key/hash_key_example.cpp container
 *
 * @tparam Hasher  Type of the hasher of the key.
 */
template <typename Hasher>
// NOLINTNEXTLINE(bugprone-std-namespace-modification)
struct std::hash<::scl::hash::key<Hasher>>
{
    [[nodiscard]]
    constexpr ::std::size_t operator()(::scl::hash::key<Hasher> const & k) const noexcept
    {
        return static_cast<::std::size_t>(k.value);
    }
};

// =============================================================================
// Documentation
// =============================================================================

/**
 * @typedef scl::hash::key::hasher_type
 * @brief Type of the hasher, `Hasher`.
 */

/**
 * @typedef scl::hash::key::value_type
 * @brief Type of the hash value, `Hasher::result_type`.
 */

/**
 * @var scl::hash::key::value
 * @brief Hash value of the range the key was built from.
 */

/**
 * @fn scl::hash::key::key(Range && range)
 * @brief Hashes @p range with the constant object `Hasher{}`.
 *
 * The constructor takes a range only where the constant call operator of `Hasher` takes it and
 * returns `value_type`. The constructor throws nothing where creating `Hasher{}` and that call
 * throw nothing.
 *
 * @snippet hash/key/hash_key_example.cpp construct
 *
 * @tparam Range  Type of the range, satisfying the concept
 *                @ref scl::hash::concepts::hashable_range.
 * @param  range  Range of bytes to hash.
 */

/**
 * @fn scl::hash::key::operator value_type() const
 * @brief Converts the key to its hash value implicitly.
 *
 * @snippet hash/key/hash_key_example.cpp switch
 *
 * @return The data member `value`.
 */

/**
 * @fn scl::hash::key::operator<=>(key const &, key const &)
 * @brief Compares two keys of one type by their hash values.
 *
 * @snippet hash/key/hash_key_example.cpp construct
 *
 * @return The result of comparing the data members `value`.
 */

/**
 * @fn std::hash< ::scl::hash::key< Hasher > >::operator()(::scl::hash::key< Hasher > const & k) const
 * @brief Returns the hash value @p k holds, converted to `std::size_t`.
 *
 * The value is converted without being hashed once more, so the buckets of a container receive
 * the bits of the value of the hasher.
 *
 * @snippet hash/key/hash_key_example.cpp container
 *
 * @param  k  Key whose hash value is returned.
 * @return The hash value of @p k as `std::size_t`.
 */
