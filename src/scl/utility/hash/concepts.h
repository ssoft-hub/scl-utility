#pragma once

/**
 * @file concepts.h
 * @brief Concepts of the element and of the range the ScL hash functions take.
 * @ingroup scl_utility_hash
 */

#include <scl/utility/concepts/type_category.h>

#include <concepts>
#include <ranges>
#include <type_traits>

namespace scl::hash::concepts
{
    /**
     * @brief Satisfied when a value of @p Type is one byte of data.
     * @ingroup scl_utility_hash
     *
     * A hash function reads one byte per element, so every bit of an element reaches the hash value
     * only when the element is one byte. The concept refuses a wider type such as `char16_t` or
     * `int`, because hashing its low byte alone would give two values that differ above that byte
     * one hash value. The concept also refuses an empty type, because its byte holds no value.
     * The function template @ref scl::hash::byte_view presents every byte of a wider element to
     * a hash function.
     *
     * @snippet hash/concepts/hash_concepts_example.cpp elements
     *
     * @tparam Type  Type of the element.
     */
    // clang-format off
    template <typename Type>
    concept byte_element = sizeof(Type) == 1
            && ::scl::concepts::trivially_copyable<Type>
            && !::scl::concepts::empty<Type>;
    // clang-format on

    /**
     * @brief Satisfied when @p Type is an integer type or an enumeration, whose bytes
     *        @ref scl::hash::byte_view reads.
     * @ingroup scl_utility_hash
     *
     * The concept refuses a floating-point type, because its bytes differ for values that compare
     * equal, such as `0.0` and `-0.0`, so a hash value of those bytes would not follow
     * the comparison. The width of `wchar_t`, `int`, `long` and `std::size_t` depends on
     * the platform, so a hash value over such elements is comparable only between platforms that
     * give the type one width. `char16_t` and `char32_t` are 16 and 32 bits wide on every platform
     * the module supports, so a text spelled in them gives one hash value on each of them.
     *
     * @snippet hash/concepts/hash_concepts_example.cpp elements
     *
     * @tparam Type  Type of the element.
     */
    template <typename Type>
    concept integer_element = ::std::integral<Type> || ::scl::concepts::enum_type<Type>;

    /**
     * @brief Satisfied when @p Range is a range of one-byte elements and not a bounded array.
     * @ingroup scl_utility_hash
     *
     * Every hash function of the group states this concept in its signature. The type of a bounded
     * array gives the size of its storage, not the length of the data a caller put in it. An array
     * `char buffer[64]` holding three characters has 64 elements for its type, and a string literal
     * `"hello"` has the type `char const[6]`, whose last element is a terminating zero the text
     * does not contain. The type of a literal and the type of a declared buffer are alike, so
     * the concept refuses both.
     *
     * A caller names the bytes of a buffer with the length it knows, through
     * `std::string_view{buffer, length}` or `std::span{buffer, length}`. `std::string_view{buffer}`
     * stops at the first zero byte, which a buffer of bytes rather than text need not carry.
     * The concept refuses only the array itself, so `std::array` and a view over an array, such as
     * `std::views::all(buffer)`, are taken and cover the whole bound.
     *
     * @snippet hash/concepts/hash_concepts_example.cpp array
     *
     * A hash function of the caller's own refuses an array the same way when it states this
     * concept.
     *
     * @snippet hash/concepts/hash_concepts_example.cpp constrain
     *
     * @tparam Range  Type of the range.
     */
    template <typename Range>
    concept hashable_range = ::std::ranges::range<Range> &&
        !::scl::concepts::bounded_array<::std::remove_cvref_t<Range>> &&
        ::scl::hash::concepts::byte_element<::std::ranges::range_value_t<Range>>;

} // namespace scl::hash::concepts
