#pragma once

/**
 * @file
 * @brief Element types and ranges the tests of the hash group pass to its functions, the ranges
 *        that may throw at one operation of a traversal and the containers with unusual traversals
 *        among them.
 */

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <ranges>
#include <string_view>
#include <type_traits>

namespace hash_test
{
    /**
     * The text whose prefixes the tests hash, longer than several groups of 4 bytes.
     */
    constexpr ::std::string_view reference_text = "0123456789abcdefghij";

    /**
     * Returns the first @p length bytes of the reference text.
     */
    constexpr ::std::string_view reference_prefix(::std::size_t const length) noexcept
    {
        return reference_text.substr(0, length);
    }

    /**
     * Returns the first @p length bytes of the reference text as a range whose elements do not lie
     * in one block of memory.
     */
    constexpr auto scattered_prefix(::std::size_t const length) noexcept
    {
        return reference_prefix(length) | ::std::views::transform([](char const c) noexcept {
            return c;
        });
    }

    /**
     * An enumeration of one byte.
     */
    enum class byte_enum : unsigned char
    {
        value = 7
    };

    /**
     * The one operation of a traversal that a range below lets throw.
     */
    enum class throwing_operation : ::std::uint8_t
    {
        none,
        begin,
        end,
        compare,
        increment,
        dereference,
        conversion,
        size
    };

    /**
     * A reference read without throwing, whose conversion to the element type throws.
     */
    struct throwing_reference
    {
        char c;

        operator char() const { return c; }
    };

    /**
     * An input iterator over characters that may throw at @p Operation.
     */
    template <throwing_operation Operation>
    struct throwing_iterator
    {
        using value_type = char;
        using difference_type = ::std::ptrdiff_t;
        using reference_type =
            ::std::conditional_t<Operation == throwing_operation::conversion, throwing_reference, char>;

        char const * position = nullptr;

        reference_type operator*() const /**/
            noexcept(Operation != throwing_operation::dereference)
        {
            return {*position};
        }

        throwing_iterator & operator++() /**/
            noexcept(Operation != throwing_operation::increment)
        {
            ++position;
            return *this;
        }

        void operator++(int) /**/
            noexcept(Operation != throwing_operation::increment)
        {
            ++position;
        }

        bool operator==(throwing_iterator const & other) const
            noexcept(Operation != throwing_operation::compare)
        {
            return position == other.position;
        }
    };

    /**
     * A range of three characters whose traversal may throw at @p Operation.
     */
    template <throwing_operation Operation>
    struct throwing_range : public ::std::ranges::view_interface<throwing_range<Operation>>
    {
        char const * first = "abc";

        throwing_iterator<Operation> begin() const /**/
            noexcept(Operation != throwing_operation::begin)
        {
            return {first};
        }

        throwing_iterator<Operation> end() const /**/
            noexcept(Operation != throwing_operation::end)
        {
            return {first + 3};
        }
    };

    /**
     * A range whose reported size is the only operation that can throw.
     */
    template <throwing_operation Operation>
    struct sized_throwing_range : public ::std::ranges::view_interface<sized_throwing_range<Operation>>
    {
        char const * first = "abc";

        char const * begin() const noexcept { return first; }

        char const * end() const noexcept { return first + 3; }

        ::std::size_t size() const /**/
            noexcept(Operation != throwing_operation::size)
        {
            return 3;
        }
    };

    /**
     * A container that counts the calls of its member function `begin` through a reference to
     * a non-constant, where a container whose copies share a buffer would separate it.
     */
    struct shared_buffer
    {
        /**
         * The characters and the count of the calls, shared by the copies of the container.
         */
        struct state
        {
            ::std::array<char, 3> chars{'a', 'b', 'c'};
            int mutable_reads = 0;
        };

        ::std::shared_ptr<state> held = ::std::make_shared<state>();

        char * begin()
        {
            ++held->mutable_reads;
            return held->chars.data();
        }

        char * end() { return held->chars.data() + held->chars.size(); }

        char const * begin() const noexcept { return held->chars.data(); }

        char const * end() const noexcept { return held->chars.data() + held->chars.size(); }
    };

    /**
     * A range whose constant traversal answers a wider element than its mutable one.
     */
    struct widening_range
    {
        static constexpr char narrow[]{'a', 'b', 'c'};
        static constexpr wchar_t wide[]{L'x', L'y', L'z'};

        char const * begin() noexcept { return narrow; }
        char const * end() noexcept { return narrow + 3; }
        wchar_t const * begin() const noexcept { return wide; }
        wchar_t const * end() const noexcept { return wide + 3; }
    };

    /**
     * The traversal of @ref throwing_range, offered only through a non-constant reference.
     */
    template <throwing_operation Operation>
    struct mutable_throwing_range : public ::std::ranges::view_interface<mutable_throwing_range<Operation>>
    {
        char const * first = "abc";

        throwing_iterator<Operation> begin() /**/
            noexcept(Operation != throwing_operation::begin)
        {
            return {first};
        }

        throwing_iterator<Operation> end() /**/
            noexcept(Operation != throwing_operation::end)
        {
            return {first + 3};
        }
    };

    /**
     * An iterator whose move construction and move assignment may throw.
     */
    struct move_throwing_iterator
    {
        using value_type = char;
        using difference_type = ::std::ptrdiff_t;

        char const * position = nullptr;

        move_throwing_iterator() = default;

        explicit move_throwing_iterator(char const * const at) noexcept
            : position{at}
        {}

        move_throwing_iterator(move_throwing_iterator const &) = default;

        move_throwing_iterator(move_throwing_iterator && other) /**/
            noexcept(false)
            : position{other.position}
        {}

        ~move_throwing_iterator() = default;

        move_throwing_iterator & operator=(move_throwing_iterator const &) = default;

        move_throwing_iterator & operator=(move_throwing_iterator && other) /**/
            noexcept(false)
        {
            position = other.position;
            return *this;
        }

        char operator*() const noexcept { return *position; }

        move_throwing_iterator & operator++() noexcept
        {
            ++position;
            return *this;
        }

        void operator++(int) noexcept { ++position; }

        bool operator==(move_throwing_iterator const & other) const noexcept
        {
            return position == other.position;
        }
    };

    /**
     * A sentinel of its own type, telling it without throwing.
     */
    struct plain_sentinel
    {
        char const * last = nullptr;

        friend bool operator==(move_throwing_iterator const & position, plain_sentinel const & sentinel) noexcept
        {
            return position.position == sentinel.last;
        }
    };

    /**
     * A range whose iterator may throw when it is moved.
     */
    struct move_throwing_iterator_range : public ::std::ranges::view_interface<move_throwing_iterator_range>
    {
        char const * first = "abc";

        move_throwing_iterator begin() const noexcept { return move_throwing_iterator{first}; }

        plain_sentinel end() const noexcept { return plain_sentinel{first + 3}; }
    };

    /**
     * A sentinel whose move construction and move assignment may throw.
     */
    struct move_throwing_sentinel
    {
        char const * last = nullptr;

        move_throwing_sentinel() = default;

        explicit move_throwing_sentinel(char const * const at) noexcept
            : last{at}
        {}

        move_throwing_sentinel(move_throwing_sentinel const &) = default;

        move_throwing_sentinel(move_throwing_sentinel && other) /**/
            noexcept(false)
            : last{other.last}
        {}

        ~move_throwing_sentinel() = default;

        move_throwing_sentinel & operator=(move_throwing_sentinel const &) = default;

        move_throwing_sentinel & operator=(move_throwing_sentinel && other) /**/
            noexcept(false)
        {
            last = other.last;
            return *this;
        }

        friend bool operator==(char const * const position, move_throwing_sentinel const & sentinel) noexcept
        {
            return position == sentinel.last;
        }
    };

    /**
     * A range whose sentinel may throw when it is moved.
     */
    struct move_throwing_sentinel_range : public ::std::ranges::view_interface<move_throwing_sentinel_range>
    {
        char const * first = "abc";

        char const * begin() const noexcept { return first; }

        move_throwing_sentinel end() const noexcept { return move_throwing_sentinel{first + 3}; }
    };

    /**
     * A sentinel whose comparison with the iterator is the only operation that can throw.
     */
    struct compare_throwing_sentinel
    {
        char const * last = nullptr;

        friend bool operator==(char const * const position, compare_throwing_sentinel const & sentinel) /**/
            noexcept(false)
        {
            return position == sentinel.last;
        }
    };

    /**
     * A range whose sentinel is compared with the iterator through an operation that may throw.
     */
    struct distinct_sentinel_range : public ::std::ranges::view_interface<distinct_sentinel_range>
    {
        char const * first = "abc";

        char const * begin() const noexcept { return first; }

        compare_throwing_sentinel end() const noexcept
        {
            return compare_throwing_sentinel{first + 3};
        }
    };

    /**
     * A container whose buffer reports how many owners it has.
     */
    struct counted_buffer
    {
        ::std::shared_ptr<::std::array<char16_t, 3>> held;

        char16_t const * begin() const noexcept { return held->data(); }

        char16_t const * end() const noexcept { return held->data() + held->size(); }
    };

    /**
     * A trivially copyable class of two bytes.
     */
    struct two_bytes
    {
        char low;
        char high;
    };

    /**
     * A range whose move construction and move assignment may throw.
     */
    struct move_throwing_range : public ::std::ranges::view_interface<move_throwing_range>
    {
        char const * first = "abc";

        move_throwing_range() = default;
        move_throwing_range(move_throwing_range const &) = default;

        move_throwing_range(move_throwing_range && other) /**/
            noexcept(false)
            : first{other.first}
        {}

        ~move_throwing_range() = default;

        move_throwing_range & operator=(move_throwing_range const &) = default;

        move_throwing_range & operator=(move_throwing_range && other) /**/
            noexcept(false)
        {
            first = other.first;
            return *this;
        }

        char const * begin() const noexcept { return first; }

        char const * end() const noexcept { return first + 3; }
    };

    /**
     * A trivially copyable class of one byte.
     */
    struct one_byte
    {
        char c;
    };

    /**
     * A class of one byte that is not trivially copyable.
     */
    struct counted_byte
    {
        char c;

        counted_byte(counted_byte const & other) noexcept
            : c{other.c}
        {}
    };

    /**
     * An enumeration of two bytes.
     */
    enum class wide_enum : ::std::uint16_t
    {
        value = 0x0201
    };

    /**
     * A function object whose call operator is not constant, so a view that transforms a range with
     * it is traversed only through a reference to a non-constant.
     */
    struct mutable_identity
    {
        int calls = 0;

        constexpr char operator()(char const c) noexcept
        {
            ++calls;
            return c;
        }
    };

    /**
     * An empty class.
     */
    struct empty
    {};
} // namespace hash_test
