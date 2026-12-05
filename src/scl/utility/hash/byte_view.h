#pragma once

/**
 * @file byte_view.h
 * @brief View of a range of integers as the bytes the ScL hash functions take.
 * @ingroup scl_utility_hash
 */

#include <scl/utility/hash/concepts.h>

#include <cstddef>
#include <cstdint>
#include <iterator>
#include <ranges>
#include <type_traits>
#include <utility>

#include "detail/base.h"

namespace scl::hash
{
    namespace detail
    {
        template <::std::ranges::input_range Base>
            requires(::std::ranges::view<Base>) &&
            (::scl::hash::concepts::integer_element<::std::ranges::range_value_t<Base>>)
        class byte_range : public ::std::ranges::view_interface<byte_range<Base>>
        {
        private:
            using element_type = ::std::ranges::range_value_t<Base>;

            using source_type = ::std::conditional_t<
                ::scl::hash::detail::concepts::same_element_as_const<Base>, Base const, Base>;

            using bits_type = ::scl::hash::detail::element_bits_t<element_type>;

            class cursor
            {
            public:
                using value_type = ::std::uint8_t;
                using difference_type = ::std::ptrdiff_t;
                using iterator_concept = ::std::conditional_t<
                    ::std::ranges::forward_range<source_type>, ::std::forward_iterator_tag,
                    ::std::input_iterator_tag>;
                // The reference is a prvalue, which the legacy category cannot express.
                using iterator_category = ::std::input_iterator_tag;

            private:
                using iterator_type = ::std::ranges::iterator_t<source_type>;
                using sentinel_type = ::std::ranges::sentinel_t<source_type>;

            private:
                static constexpr bool nothrow_traversal = ::std::is_nothrow_move_constructible_v<iterator_type> &&
                    ::std::is_nothrow_move_constructible_v<sentinel_type> &&
                    noexcept(::std::declval<iterator_type &>() == ::std::declval<sentinel_type &>()) &&
                    noexcept(++::std::declval<iterator_type &>()) &&
                    noexcept(element_type(*::std::declval<iterator_type &>()));

                iterator_type m_position{};
                sentinel_type m_last{};
                bits_type m_remaining{};
                ::std::size_t m_index{0};

            public:
                cursor() = default;

                constexpr cursor(iterator_type position, sentinel_type last) /**/
                    noexcept(nothrow_traversal)
                    : m_position{::std::move(position)}
                    , m_last{::std::move(last)}
                {
                    if (!(m_position == m_last))
                        m_remaining = ::scl::hash::detail::element_bits(element_type(*m_position));
                }

                [[nodiscard]]
                constexpr value_type operator*() const noexcept
                {
                    return static_cast<value_type>(m_remaining & 0xFFU);
                }

                constexpr cursor & operator++() /**/
                    noexcept(nothrow_traversal)
                {
                    if (++m_index == byte_range::element_width)
                    {
                        m_index = 0;
                        ++m_position;
                        if (!(m_position == m_last))
                            m_remaining = ::scl::hash::detail::element_bits(element_type(*m_position));
                    }
                    else if constexpr (byte_range::element_width > 1)
                    {
                        m_remaining = static_cast<bits_type>(m_remaining >> 8U);
                    }
                    return *this;
                }

                constexpr void operator++(int) /**/
                    noexcept(nothrow_traversal)
                {
                    ++*this;
                }

                constexpr cursor operator++(int) /**/
                    noexcept(
                        nothrow_traversal && ::std::is_nothrow_copy_constructible_v<iterator_type> &&
                        ::std::is_nothrow_copy_constructible_v<sentinel_type>)
                    requires(::std::ranges::forward_range<source_type>)
                {
                    auto taken = *this;
                    ++*this;
                    return taken;
                }

                [[nodiscard]]
                friend constexpr bool operator==(cursor const & left, cursor const & right)
                    noexcept(noexcept(left.m_position == right.m_position))
                    requires(::std::equality_comparable<iterator_type>)
                {
                    return left.m_position == right.m_position && left.m_index == right.m_index;
                }

                [[nodiscard]]
                friend constexpr bool operator==(
                    cursor const & left, [[maybe_unused]] ::std::default_sentinel_t const sentinel)
                    noexcept(noexcept(left.m_position == left.m_last))
                {
                    return left.m_position == left.m_last;
                }
            };

        private:
            static constexpr ::std::size_t element_width = sizeof(element_type);

            using traversed_type = ::scl::hash::detail::traversed_range_t<source_type>;

            static constexpr bool nothrow_start =
                noexcept(::std::ranges::begin(::std::declval<traversed_type &>())) &&
                noexcept(::std::ranges::end(::std::declval<traversed_type &>())) &&
                noexcept(cursor{::std::declval<::std::ranges::iterator_t<source_type>>(),
                    ::std::declval<::std::ranges::sentinel_t<source_type>>()});

            Base m_source{};

        public:
            byte_range() = default;

            constexpr explicit byte_range(Base source)
                noexcept(::std::is_nothrow_move_constructible_v<Base>)
                : m_source{::std::move(source)}
            {}

            [[nodiscard]]
            constexpr auto begin() noexcept(nothrow_start)
                requires(!::scl::hash::detail::concepts::same_element_as_const<Base>)
            {
                return cursor{::std::ranges::begin(m_source), ::std::ranges::end(m_source)};
            }

            [[nodiscard]]
            constexpr auto begin() const noexcept(nothrow_start)
                requires(::scl::hash::detail::concepts::same_element_as_const<Base>)
            {
                return cursor{::std::ranges::begin(m_source), ::std::ranges::end(m_source)};
            }

            [[nodiscard]]
            constexpr auto end() const noexcept
            {
                return ::std::default_sentinel;
            }

            [[nodiscard]]
            constexpr auto size() const /**/
                noexcept(noexcept(::std::ranges::size(m_source)))
                requires(::std::ranges::sized_range<Base const>)
            {
                return ::std::ranges::size(m_source) * element_width;
            }

            [[nodiscard]]
            constexpr auto size() /**/
                noexcept(noexcept(::std::ranges::size(m_source)))
                requires(::std::ranges::sized_range<Base>) && (!::std::ranges::sized_range<Base const>)
            {
                return ::std::ranges::size(m_source) * element_width;
            }
        };
    } // namespace detail

    /**
     * @brief Returns a view of @p range as the bytes of its elements, the least significant byte
     *        first.
     * @ingroup scl_utility_hash
     *
     * A hash function takes a range of one-byte elements only, so a range of wider elements passes
     * through this view to be hashed. Each element gives `sizeof(element)` bytes, the least
     * significant first, whatever byte order the platform uses, so two platforms hash one input
     * alike. A one-byte element passes through unchanged.
     *
     * @snippet hash/byte_view/hash_byte_view_example.cpp wide
     * @snippet hash/byte_view/hash_byte_view_example.cpp order
     *
     * The view reads its source lazily. A named container must outlive the view, because the view
     * refers to it. A named view is copied into the result, and a container passed as a temporary
     * is moved into it. The view is a forward range where the source is one, and an input range
     * otherwise. It is sized where the source is sized, and is iterated through a constant
     * reference where the source is. The function throws nothing where
     * `std::views::all(std::forward<Range>(range))` and moving its result throw nothing.
     *
     * @tparam Range  Type of the range, whose element satisfies the concept
     *                @ref scl::hash::concepts::integer_element and which is not a bounded array,
     *                for the reason the concept @ref scl::hash::concepts::hashable_range gives.
     * @param  range  Range to view. A view, or a container named or passed as a temporary.
     * @return A view whose elements are `std::uint8_t`.
     */
    template <::std::ranges::viewable_range Range>
    [[nodiscard]]
    constexpr auto byte_view(Range && range) /**/
#ifdef SCL_DOXYGEN
        noexcept(see below)
#else
        noexcept(noexcept(::scl::hash::detail::byte_range<::scl::hash::detail::viewed_source_t<Range>>{
            ::std::views::all(::scl::hash::detail::view_source(::std::forward<Range>(range)))}))
#endif
        requires(!::scl::concepts::bounded_array<::std::remove_cvref_t<Range>>) &&
        (::scl::hash::concepts::integer_element<::std::ranges::range_value_t<Range>>)
    {
        return ::scl::hash::detail::byte_range<::scl::hash::detail::viewed_source_t<Range>>{
            ::std::views::all(::scl::hash::detail::view_source(::std::forward<Range>(range)))};
    }

} // namespace scl::hash
