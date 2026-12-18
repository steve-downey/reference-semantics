// beman/expected/expected.hpp                                        -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef BEMAN_EXPECTED_EXPECTED_HPP
#define BEMAN_EXPECTED_EXPECTED_HPP

#include <beman/expected/unexpected.hpp>
#include <beman/expected/bad_expected_access.hpp>

#ifndef BEMAN_EXPECTED_INCLUDED_FROM_INTERFACE_UNIT
    #include <concepts>
    #include <cstdlib>
    #include <functional>
    #include <initializer_list>
    #include <memory>
    #include <ranges>
    #include <type_traits>
    #include <utility>
#endif

#if defined(_MSC_VER)
    #define BEMAN_EXPECTED_TRAP() __debugbreak()
#elif defined(__has_builtin) && __has_builtin(__builtin_trap)
    #define BEMAN_EXPECTED_TRAP() __builtin_trap()
#else
    #define BEMAN_EXPECTED_TRAP() std::abort()
#endif

// \rSec2[expected.general]{General}

//! Subclause \ref{expected} describes the class template `expected` that
//! represents expected objects. An `expected<T, E>` object holds an object of
//! type `T` or an object of type `E` and manages the lifetime of the contained
//! objects.

// \rSec2[expected.syn]{Header `<expected>` synopsis}

//! \verbatim-synopsis
//! // mostly freestanding
//! namespace std {
//!   // \ref{expected.unexpected}, class template \tcode{unexpected}
//!   template<class E> class unexpected;
//!
//!   // \ref{expected.un.ref}, partial specialization of \tcode{unexpected} for lvalue reference types
//!   template<class E> class unexpected<E&>;
//!
//!   // \ref{expected.bad}, class template \tcode{bad_expected_access}
//!   template<class E> class bad_expected_access;
//!
//!   // \ref{expected.bad.void}, specialization for \tcode{void}
//!   template<> class bad_expected_access<void>;
//!
//!   // in-place construction of unexpected values
//!   struct unexpect_t {
//!     explicit unexpect_t() = default;
//!   };
//!   inline constexpr unexpect_t unexpect{};
//!
//!   // \ref{expected.expected}, class template \tcode{expected}
//!   template<class T, class E> class expected;                                // partially freestanding
//!
//!   // \ref{expected.void}, partial specialization of \tcode{expected} for \tcode{void} types
//!   template<class T, class E> requires is_void_v<T> class expected<T, E>;    // partially freestanding
//!
//!   // \ref{expected.ref}, partial specialization of \tcode{expected} for lvalue reference types
//!   template<class T, class E> class expected<T&, E>;                         // partially freestanding
//! }

/// END [expected.syn]

namespace beman {
namespace expected {

namespace detail {

//! \expos
template <class T>
struct is_expected_specialization : std::false_type {};

// forward-declared in primary template below; specializations added after class definition

// [expected.object.assign] reinit_expected helper
//! \expos
template <class NewVal, class CurVal, class... Args>
constexpr void reinit_expected(NewVal& newval, CurVal& oldval, Args&&... args) {
    if constexpr (std::is_nothrow_constructible_v<NewVal, Args...>) {
        std::destroy_at(std::addressof(oldval));
        std::construct_at(std::addressof(newval), std::forward<Args>(args)...);
    } else if constexpr (std::is_nothrow_move_constructible_v<NewVal>) {
        NewVal tmp(std::forward<Args>(args)...);
        std::destroy_at(std::addressof(oldval));
        std::construct_at(std::addressof(newval), std::move(tmp));
    } else {
        CurVal tmp(std::move(oldval));
        std::destroy_at(std::addressof(oldval));
        try {
            std::construct_at(std::addressof(newval), std::forward<Args>(args)...);
        } catch (...) {
            std::construct_at(std::addressof(oldval), std::move(tmp));
            throw;
        }
    }
}

// reference_constructs_from_temporary_v / reference_converts_from_temporary_v now live in
// unexpected.hpp's detail namespace (beman::expected::detail), since unexpected<E&> needs them
// too and unexpected.hpp must not depend on expected.hpp.

// unexpect_dangles_v<E, Args...>: true iff constructing expected's error in place from Args...
// would bind a reference E to a temporary. False whenever E is not a reference, or arity != 1
// (a reference can only ever bind from a single argument), so it never affects the value-E path.
//! \expos
template <class E, class... Args>
inline constexpr bool unexpect_dangles_v = false;

template <class E, class G>
inline constexpr bool unexpect_dangles_v<E, G> = std::is_reference_v<E> && reference_constructs_from_temporary_v<E, G>;

// binds_temporary_v<X, S>: true iff X is a reference type that initializing from an S would bind
// to a temporary. False for an object type X, which is initialized from S and binds nothing. This
// is the test a lent alternative makes of its source, one alternative at a time.
//! \expos
template <class X, class S>
inline constexpr bool binds_temporary_v = std::is_reference_v<X> && reference_constructs_from_temporary_v<X, S>;

} // namespace detail

template <class T, class E>
class expected;

namespace detail {
template <class T, class E>
struct is_expected_specialization<expected<T, E>> : std::true_type {};

//! \expos
template <class T, class W>
constexpr bool converts_from_any_cvref = std::disjunction_v<std::is_constructible<T, W&>,
                                                            std::is_convertible<W&, T>,
                                                            std::is_constructible<T, W>,
                                                            std::is_convertible<W, T>,
                                                            std::is_constructible<T, const W&>,
                                                            std::is_convertible<const W&, T>,
                                                            std::is_constructible<T, const W>,
                                                            std::is_convertible<const W, T>>;
} // namespace detail

namespace detail {
template <class X>
struct lends_impl : std::bool_constant<std::is_pointer_v<X> || std::ranges::enable_borrowed_range<X>> {};
template <class V, class G>
struct lends_impl<expected<V&, G>> : std::true_type {};
template <class G>
struct lends_impl<unexpected<G&>> : std::true_type {};

//! \expos
//! `true` if `X` declares that it lends for its principal read: `X` is a
//! pointer type, a type for which `ranges::enable_borrowed_range` is `true`,
//! a specialization `expected<V&, G>`, or a specialization `unexpected<G&>`.
template <class X>
constexpr bool lends = lends_impl<std::remove_cv_t<X>>::value;

template <class X>
struct lends_error_impl : std::false_type {};
template <class V, class G>
struct lends_error_impl<expected<V, G&>> : std::true_type {};

//! \expos
//! `true` if `X` is a specialization `expected<V, G&>`, whose error is lent.
template <class X>
constexpr bool lends_error = lends_error_impl<std::remove_cv_t<X>>::value;

//! \expos
//! `true` if a result of type `X` keeps a loan that is refused from an
//! rvalue: `X` is an lvalue reference type, or `remove_reference_t<X>` is not
//! a pointer type and `lends<remove_reference_t<X>>` is `true`. A pointer
//! lends, but a pointer result is not refused: pointers are too common to
//! refuse, and are left to convention.
template <class X>
constexpr bool keeps_loan = std::is_lvalue_reference_v<X> ||
                            (!std::is_pointer_v<std::remove_reference_t<X>> && lends<std::remove_reference_t<X>>);

//! \expos
//! `true` unless an operation on an rvalue `expected` whose element is of
//! type `Elem` would return a result that keeps a loan, `Keeps` is `true`,
//! from an element that is neither a reference nor a lender.
template <class Elem, bool Keeps>
constexpr bool may_keep_from_rvalue = !Keeps || std::is_reference_v<Elem> || lends<std::remove_reference_t<Elem>>;

//! \expos
//! `true` unless a result of type `R` that keeps a loan would be made from a
//! fallback `U` that is an rvalue of class type and does not lend.
template <class R, class U>
constexpr bool may_return_fallback = !keeps_loan<R> || std::is_lvalue_reference_v<U> ||
                                     !std::is_class_v<std::remove_cvref_t<U>> || lends<std::remove_cvref_t<U>>;
} // namespace detail

namespace detail {

// error_holder<E>: how expected stores its error. An E when E is an object
// type, a pointer when E is an lvalue reference type, so that the error can be
// a union member either way. It is private to expected: unexpected<E> is the
// type a caller injects an error with, and is not what expected keeps.
//
// The one accessor, error(), is deep for an object and shallow for a
// reference. On an rvalue holder it yields E&& for an owned E, so that the
// error can be given away, and E& for a lent one, whose referent is not the
// holder's to give. Everything in expected that reads the error goes through
// it, which is what keeps a referenced error from being moved from.
// \rSec2[expected.holder]{Exposition-only class template `error-holder`}
//! \expos
//! \at expected.holder
//! The class template `error-holder` is how an `expected` object stores its
//! error. An object of type `error-holder<E>` contains an object of type `E`.
//! \synopsis-here
//! A program that instantiates the definition of `error-holder` for a type
//! that is not a valid template argument for `unexpected` is ill-formed.
//! \covers mandates is_same_v<E, remove_cv_t<E>>
//! \covers mandates !is-unexpected-specialization<E>::value
template <class E>
class error_holder {
    // What makes E a valid template argument for unexpected; the draft
    // requires that of expected's E.
    static_assert(std::is_same_v<E, std::remove_cv_t<E>>, "unexpected<E>: E must not be cv-qualified");
    static_assert(!is_unexpected_specialization<E>::value,
                  "unexpected<E>: E must not be a specialization of unexpected");

  public:
    //! \at expected.holder
    //! \omit noexcept
    //! \constraints
    //! \item `is_same_v<remove_cvref_t<Err>, error-holder>` is `false`; and
    //! \item `is_same_v<remove_cvref_t<Err>, in_place_t>` is `false`; and
    //! \item `is_constructible_v<E, Err>` is `true`.
    //! \effects Direct-non-list-initializes the contained object with
    //! `std::forward<Err>(e)`.
    template <class Err = E>
        requires(!std::is_same_v<std::remove_cvref_t<Err>, error_holder> &&
                 !std::is_same_v<std::remove_cvref_t<Err>, std::in_place_t> && std::is_constructible_v<E, Err>)
    constexpr explicit error_holder(Err&& e) noexcept(std::is_nothrow_constructible_v<E, Err>)
        : unex_(std::forward<Err>(e)) {}

    //! \at expected.holder
    //! \omit noexcept
    //! \constraints `is_constructible_v<E, Args...>` is `true`.
    //! \effects Direct-non-list-initializes the contained object with
    //! `std::forward<Args>(args)...`.
    template <class... Args>
        requires std::is_constructible_v<E, Args...>
    constexpr explicit error_holder(std::in_place_t,
                                    Args&&... args) noexcept(std::is_nothrow_constructible_v<E, Args...>)
        : unex_(std::forward<Args>(args)...) {}

    //! \at expected.holder
    //! \omit noexcept
    //! \constraints `is_constructible_v<E, initializer_list<U>&, Args...>` is
    //! `true`.
    //! \effects Direct-non-list-initializes the contained object with `il,
    //! std::forward<Args>(args)...`.
    template <class U, class... Args>
        requires std::is_constructible_v<E, std::initializer_list<U>&, Args...>
    constexpr explicit error_holder(std::in_place_t, std::initializer_list<U> il, Args&&... args) noexcept(
        std::is_nothrow_constructible_v<E, std::initializer_list<U>&, Args...>)
        : unex_(il, std::forward<Args>(args)...) {}

    //! \at expected.holder
    //! \group holder-error
    //! \returns The contained object.
    constexpr const E& error() const& noexcept { return unex_; }
    //! \at expected.holder
    //! \also holder-error
    constexpr E& error() & noexcept { return unex_; }
    //! \at expected.holder
    //! \group holder-error-rvalue
    //! \returns `std::move` of the contained object.
    constexpr const E&& error() const&& noexcept { return std::move(unex_); }
    //! \at expected.holder
    //! \also holder-error-rvalue
    constexpr E&& error() && noexcept { return std::move(unex_); }

    //! \at expected.holder
    //! \constraints `is_swappable_v<E>` is `true`.
    //! \effects Swaps the contained objects of `x` and `y`.
    friend constexpr void swap(error_holder& x, error_holder& y) noexcept(std::is_nothrow_swappable_v<E>)
        requires std::is_swappable_v<E>
    {
        using std::swap;
        swap(x.unex_, y.unex_);
    }

  private:
    E unex_;
};

// A lent error. Copying, assigning and swapping rebind the pointer; none of
// them reaches the referent.
//! \at expected.holder
//! An object of type `error-holder<E&>` holds a pointer to an object of type
//! `E`, which it does not own. Copying, assigning and swapping it change
//! which object it refers to, and do not access that object.
//! \covers mandates !is-unexpected-specialization<remove_cv_t<E>>::value
template <class E>
class error_holder<E&> {
    static_assert(!is_unexpected_specialization<std::remove_cv_t<E>>::value,
                  "unexpected<E&>: referenced type must not be a specialization of unexpected");

  public:
    //! \at expected.holder
    //! \constraints
    //! \item `is_same_v<remove_cvref_t<G>, error-holder>` is `false`; and
    //! \item `is_same_v<remove_cvref_t<G>, in_place_t>` is `false`; and
    //! \item `is_constructible_v<E&, G>` is `true`; and
    //! \item `reference_constructs_from_temporary_v<E&, G>` is `false`.
    //! \effects The holder refers to the object that `static_cast<E&>(
    //! std::forward<G>(e))` refers to.
    template <class G>
        requires(!std::is_same_v<std::remove_cvref_t<G>, error_holder> &&
                 !std::is_same_v<std::remove_cvref_t<G>, std::in_place_t> && std::is_constructible_v<E&, G&&> &&
                 !reference_constructs_from_temporary_v<E&, G>)
    constexpr explicit error_holder(G&& e) noexcept : ptr_(std::addressof(static_cast<E&>(std::forward<G>(e)))) {}

    //! \at expected.holder
    //! \constraints `is_constructible_v<E&, G>` is `true` and
    //! `reference_constructs_from_temporary_v<E&, G>` is `false`.
    //! \effects The holder refers to the object that `static_cast<E&>(
    //! std::forward<G>(e))` refers to.
    template <class G>
        requires(std::is_constructible_v<E&, G&&> && !reference_constructs_from_temporary_v<E&, G>)
    constexpr explicit error_holder(std::in_place_t, G&& e) noexcept
        : ptr_(std::addressof(static_cast<E&>(std::forward<G>(e)))) {}

    //! \at expected.holder
    //! \returns A reference to the object the holder refers to.
    constexpr E& error() const noexcept { return *ptr_; }

    //! \at expected.holder
    //! \effects Exchanges which objects `x` and `y` refer to.
    friend constexpr void swap(error_holder& x, error_holder& y) noexcept { std::swap(x.ptr_, y.ptr_); }

  private:
    E* ptr_;
};

} // namespace detail

// \rSec2[expected.expected]{Class template `expected`}
// \rSec3[expected.object.general]{General}
//! Any object of type `expected<T, E>` either contains a value of type `T` or
//! a value of type `E` nested within\iref{intro.object} it. Member `has_val`
//! indicates whether the `expected<T, E>` object contains an object of type
//! `T`.
//!
//! When `has_value()` is `false`, the error is `unex.error()`. The error is
//! held in an `error-holder<E>`\iref{expected.holder}, and not as an `E`, so
//! that `E` may be an lvalue reference type: an `E&` cannot be a union member,
//! whereas `error-holder<E&>` holds a pointer to an external object.
//!
//! A type `T` is a \term{valid value type for `expected`}, if
//! `remove_cv_t<T>` is `void` or a complete non-array object type that is not
//! `in_place_t`, `unexpect_t`, or a specialization of `unexpected`, or if `T`
//! is an lvalue reference to an object type that is not an array
//! type\iref{expected.ref.general}. A program which instantiates class
//! template `expected<T, E>` with an argument `T` that is not a valid value
//! type for `expected` is ill-formed. A program that instantiates the
//! definition of the template `expected<T, E>` with a type for the `E`
//! parameter that is not a valid template argument for `unexpected` is
//! ill-formed.
//! \covers mandates !is_reference_v<T>
//! \covers mandates !is_rvalue_reference_v<E>
//! \covers mandates !is_void_v<remove_reference_t<E>>
//! \covers mandates !is_same_v<remove_cv_t<T>, in_place_t>
//! \covers mandates !is_same_v<remove_cv_t<T>, unexpect_t>
//! \covers mandates !is_array_v<T>
//! \covers mandates !is-unexpected-specialization<remove_cv_t<T>>::value
//! \covers mandates !is_array_v<remove_reference_t<E>>
//! \covers mandates is_object_v<remove_reference_t<E>>
//!
//! When `T` is not \cv{} `void`, it shall meet the \oldconcept{Destructible}
//! requirements (\tref{cpp17.destructible}). If `E` is not an lvalue reference
//! type, `E` shall meet the \oldconcept{Destructible} requirements.
template <class T, class E>
class expected {
    static_assert(!std::is_reference_v<T>, "T must not be a reference (use expected<T&,E> specialization)");
    static_assert(!std::is_rvalue_reference_v<E>, "E must not be an rvalue reference");
    static_assert(!std::is_void_v<std::remove_reference_t<E>>, "E must not be void");
    static_assert(!std::is_same_v<std::remove_cv_t<T>, std::in_place_t>, "T must not be in_place_t");
    static_assert(!std::is_same_v<std::remove_cv_t<T>, unexpect_t>, "T must not be unexpect_t");
    static_assert(!std::is_array_v<T>, "T must not be an array type");
    static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<T>>::value,
                  "T must not be a specialization of unexpected");
    static_assert(!std::is_array_v<std::remove_reference_t<E>>, "E must not be an array type");
    static_assert(std::is_object_v<std::remove_reference_t<E>>, "E must be an object type");

  private:
    //! \expos
    using error_value_type = std::remove_cv_t<std::remove_reference_t<E>>;

  public:
    using value_type      = T;
    using error_type      = E;
    using unexpected_type = unexpected<E>;

    template <class U>
    using rebind = expected<U, error_type>;

    // \ref{expected.object.cons}, constructors

    // Default constructor: value-initializes T
    constexpr expected() noexcept(std::is_nothrow_default_constructible_v<T>)
        requires std::is_default_constructible_v<T>;

    // Copy constructor (trivial path). Unconstrained on purpose: this is the
    // sole declaration when T or E is not copy constructible at all (it is
    // then implicitly defined as deleted), and the more-constrained
    // non-trivial-path overload below is selected over it by constraint
    // subsumption whenever it is viable.
    //! \merge
    constexpr expected(const expected&) = default;

    // Copy constructor (non-trivial path)
    constexpr expected(const expected& rhs) noexcept(std::is_nothrow_copy_constructible_v<T> &&
                                                     std::is_nothrow_copy_constructible_v<E>)
        requires(std::is_copy_constructible_v<T> && std::is_copy_constructible_v<E> &&
                 !(std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_constructible_v<E>));

    // Move constructor (trivial path). Unconstrained; see the copy
    // constructor above for why. No explicit noexcept: let the compiler
    // deduce it, so a non-movable-at-all E deletes rather than mismatches.
    //! \merge
    constexpr expected(expected&&) = default;

    // Move constructor (non-trivial path)
    constexpr expected(expected&& rhs) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                                std::is_nothrow_move_constructible_v<E>)
        requires(std::is_move_constructible_v<T> && std::is_move_constructible_v<E> &&
                 !(std::is_trivially_move_constructible_v<T> && std::is_trivially_move_constructible_v<E>));

    // Converting copy constructor from expected<U, G> — value-E path
    template <class U, class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<T, const U&> &&
                 std::is_constructible_v<E, const G&> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 !std::is_constructible_v<unexpected<E>, expected<U, G>&> &&
                 !std::is_constructible_v<unexpected<E>, expected<U, G>&&> &&
                 !std::is_constructible_v<unexpected<E>, const expected<U, G>&> &&
                 !std::is_constructible_v<unexpected<E>, const expected<U, G>&&>)
    constexpr explicit(!std::is_convertible_v<const U&, T> || !std::is_convertible_v<const G&, E>)
        expected(const expected<U, G>& rhs);

    // Converting move constructor from expected<U, G> — value-E path
    template <class U, class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<T, U> && std::is_constructible_v<E, G> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 !std::is_constructible_v<unexpected<E>, expected<U, G>&> &&
                 !std::is_constructible_v<unexpected<E>, expected<U, G>&&> &&
                 !std::is_constructible_v<unexpected<E>, const expected<U, G>&> &&
                 !std::is_constructible_v<unexpected<E>, const expected<U, G>&&>)
    constexpr explicit(!std::is_convertible_v<U, T> || !std::is_convertible_v<G, E>) expected(expected<U, G>&& rhs);

    // Converting constructors from expected<U, G>, one for each value category of the
    // source. A lent alternative binds to what the source's accessor yields; an owned one is
    // initialized from it. Each has a deleted twin for the source whose alternative would be
    // a temporary.
    template <class U, class G>
        requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
                 std::is_constructible_v<T, U&> && std::is_constructible_v<E, G&> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 !detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr explicit(!std::is_convertible_v<U&, T> || !std::is_convertible_v<G&, E>)
        expected(expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<T, U&> &&
                                               std::is_nothrow_constructible_v<E, G&>);

    //! \merge
    template <class U, class G>
        requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
                 std::is_constructible_v<T, U&> && std::is_constructible_v<E, G&> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr expected(expected<U, G>&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T,E&>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
                 std::is_constructible_v<T, const U&> && std::is_constructible_v<E, const G&> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 !detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const U&, T> || !std::is_convertible_v<const G&, E>)
        expected(const expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<T, const U&> &&
                                                     std::is_nothrow_constructible_v<E, const G&>);

    //! \merge
    template <class U, class G>
        requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
                 std::is_constructible_v<T, const U&> && std::is_constructible_v<E, const G&> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr expected(const expected<U, G>&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T,E&>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
                 std::is_constructible_v<T, U> && std::is_constructible_v<E, G> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 !detail::reference_constructs_from_temporary_v<E, G>)
    constexpr explicit(!std::is_convertible_v<U, T> || !std::is_convertible_v<G, E>)
        expected(expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<T, U> &&
                                                std::is_nothrow_constructible_v<E, G>);

    //! \merge
    template <class U, class G>
        requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
                 std::is_constructible_v<T, U> && std::is_constructible_v<E, G> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 detail::reference_constructs_from_temporary_v<E, G>)
    constexpr expected(expected<U, G>&&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T,E&>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
                 std::is_constructible_v<T, const U> && std::is_constructible_v<E, const G> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 !detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr explicit(!std::is_convertible_v<const U, T> || !std::is_convertible_v<const G, E>)
        expected(const expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<T, const U> &&
                                                      std::is_nothrow_constructible_v<E, const G>);

    //! \merge
    template <class U, class G>
        requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
                 std::is_constructible_v<T, const U> && std::is_constructible_v<E, const G> &&
                 (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
                 detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr expected(const expected<U, G>&&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T,E&>: the source's value or error would be a temporary that dangles");

    // Constructor from value U&&
    template <class U = std::remove_cv_t<T>>
        requires(!std::is_same_v<std::remove_cvref_t<U>, std::in_place_t> &&
                 !std::is_same_v<std::remove_cvref_t<U>, unexpect_t> &&
                 !std::is_same_v<std::remove_cvref_t<U>, expected<T, E>> && std::is_constructible_v<T, U> &&
                 !detail::is_unexpected_specialization<std::remove_cvref_t<U>>::value &&
                 (!std::is_same_v<bool, std::remove_cv_t<T>> ||
                  !detail::is_expected_specialization<std::remove_cvref_t<U>>::value))
    constexpr explicit(!std::is_convertible_v<U, T>) expected(U&& v);

    // Constructor from unexpected<G> const& / && — value-E path
    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const G&, E>) expected(const unexpected<G>& e);

    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, G>)
    constexpr explicit(!std::is_convertible_v<G, E>) expected(unexpected<G>&& e);

    // Constructors from unexpected<G> for a reference E, one for each value category of the
    // source. E binds to what the source's error() yields. An unexpected<G> that owns its G
    // lends it as an lvalue and not as an rvalue; one that holds a reference lends it either way.
    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
                 !detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr explicit(!std::is_convertible_v<G&, E>) expected(unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G&> && !detail::reference_constructs_from_temporary_v<E, G&>))
    constexpr expected(unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
                 !detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const G&, E>) expected(const unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> && !(std::is_constructible_v<E, const G&> &&
                                             !detail::reference_constructs_from_temporary_v<E, const G&>))
    constexpr expected(const unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
                 !detail::reference_constructs_from_temporary_v<E, G>)
    constexpr explicit(!std::is_convertible_v<G, E>) expected(unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G> && !detail::reference_constructs_from_temporary_v<E, G>))
    constexpr expected(unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
                 !detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr explicit(!std::is_convertible_v<const G, E>) expected(const unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, const G> && !detail::reference_constructs_from_temporary_v<E, const G>))
    constexpr expected(const unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    // In-place constructor for value
    template <class... Args>
        requires std::is_constructible_v<T, Args...>
    constexpr explicit expected(std::in_place_t, Args&&... args);

    // In-place constructor for value with initializer_list
    template <class U, class... Args>
        requires std::is_constructible_v<T, std::initializer_list<U>&, Args...>
    constexpr explicit expected(std::in_place_t, std::initializer_list<U> il, Args&&... args);

    // In-place constructor for error
    template <class... Args>
        requires(std::is_constructible_v<E, Args...> && !detail::unexpect_dangles_v<E, Args...>)
    constexpr explicit expected(unexpect_t, Args&&... args);

    // Deleted: single argument would bind E& to a temporary — dangling prevention
    //! \group unexpect-ctor-deleted
    //! \remarks When `E` is a reference type, an overload with the same
    //! parameter types is defined as deleted if the single argument would
    //! bind `E&` to a temporary, or if it is otherwise not usable to
    //! construct `E`.
    template <class... Args>
        requires(detail::unexpect_dangles_v<E, Args...>)
    constexpr expected(unexpect_t, Args&&...) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: unexpect argument would bind a temporary that dangles; pass an lvalue reference");

    // Deleted catch-all: reference E, argument neither constructible nor a dangling case
    // (e.g. binding a non-const E& from a const lvalue).
    //! \also unexpect-ctor-deleted
    template <class... Args>
        requires(std::is_reference_v<E> && !std::is_constructible_v<E, Args...> &&
                 !detail::unexpect_dangles_v<E, Args...>)
    constexpr expected(unexpect_t, Args&&...) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T,E&>: no viable conversion from the given argument(s) to E&");

    // In-place constructor for error with initializer_list
    template <class U, class... Args>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, std::initializer_list<U>&, Args...>)
    constexpr explicit expected(unexpect_t, std::initializer_list<U> il, Args&&... args);

    //! \remarks An overload with the same parameter types is defined as
    //! deleted when `E` is an lvalue reference type. An initializer list
    //! cannot provide the required long-lived error referent.
    template <class U, class... Args>
        requires std::is_reference_v<E>
    constexpr expected(unexpect_t, std::initializer_list<U>, Args&&...) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: initializer-list error construction cannot bind a reference; pass an lvalue reference");

    // \ref{expected.object.dtor}, destructor

    //! \merge
    constexpr ~expected()
        requires(std::is_trivially_destructible_v<T> && std::is_trivially_destructible_v<E>)
    = default;

    constexpr ~expected()
        requires(!(std::is_trivially_destructible_v<T> && std::is_trivially_destructible_v<E>));

    // \ref{expected.object.assign}, assignment

    // Copy assignment (trivial path)
    //! \merge
    constexpr expected& operator=(const expected&)
        requires(std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T> &&
                 std::is_trivially_destructible_v<T> && std::is_trivially_copy_constructible_v<E> &&
                 (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                 std::is_trivially_destructible_v<E>)
    = default;

    // Copy assignment (non-trivial path)
    constexpr expected& operator=(const expected& rhs) noexcept(
        std::is_nothrow_copy_constructible_v<T> && std::is_nothrow_copy_assignable_v<T> &&
        (std::is_reference_v<E> || (std::is_nothrow_copy_constructible_v<E> && std::is_nothrow_copy_assignable_v<E>)))
        requires(std::is_copy_constructible_v<T> && std::is_copy_assignable_v<T> &&
                 (std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)) &&
                 (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>) &&
                 !(std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T> &&
                   std::is_trivially_destructible_v<T> && std::is_trivially_copy_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>));

    // This deleted copy assignment is satisfied exactly when neither the
    // trivial nor the non-trivial path above is, so some candidate always is.
    // It is here for clang. Clang (17 through at least 24) treats a class
    // whose copy-assignment candidates all have unsatisfied constraints as not
    // trivially copyable, although none of them is eligible ([special]) and
    // [class.prop] counts only eligible ones; gcc gets it right. Without it,
    // expected<int, MoveOnly> is trivially copyable under gcc and not under
    // clang, while libstdc++'s std::expected is under both. A deleted
    // candidate is not eligible either, so the triviality it restores is the
    // one the standard gives. It is copy assignment only: a satisfied deleted
    // move assignment would win overload resolution for an rvalue and stop it
    // falling back to copy assignment. expected<void, E> and expected<T&, E>
    // carry the same overload for the same reason. It is not wording, so it
    // is `\omit`ted.
    //! \omit
    constexpr expected& operator=(const expected&)
        requires(!(std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T> &&
                   std::is_trivially_destructible_v<T> && std::is_trivially_copy_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>) &&
                 !(std::is_copy_constructible_v<T> && std::is_copy_assignable_v<T> &&
                   (std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)) &&
                   (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>)))
    = delete;

    // Move assignment (trivial path)
    //! \merge
    constexpr expected& operator=(expected&&) noexcept
        requires(std::is_trivially_move_constructible_v<T> && std::is_trivially_move_assignable_v<T> &&
                 std::is_trivially_destructible_v<T> && std::is_trivially_move_constructible_v<E> &&
                 (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
                 std::is_trivially_destructible_v<E>)
    = default;

    // Move assignment (non-trivial path)
    constexpr expected& operator=(expected&& rhs) noexcept(
        std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T> &&
        (std::is_reference_v<E> || (std::is_nothrow_move_constructible_v<E> && std::is_nothrow_move_assignable_v<E>)))
        requires(std::is_move_constructible_v<T> && std::is_move_assignable_v<T> &&
                 (std::is_reference_v<E> || (std::is_move_constructible_v<E> && std::is_move_assignable_v<E>)) &&
                 (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>) &&
                 !(std::is_trivially_move_constructible_v<T> && std::is_trivially_move_assignable_v<T> &&
                   std::is_trivially_destructible_v<T> && std::is_trivially_move_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>));

    // Assignment from value U&&
    template <class U = std::remove_cv_t<T>>
        requires(!std::is_same_v<expected<T, E>, std::remove_cvref_t<U>> &&
                 !detail::is_unexpected_specialization<std::remove_cvref_t<U>>::value &&
                 std::is_constructible_v<T, U> && std::is_assignable_v<T&, U> &&
                 (std::is_nothrow_constructible_v<T, U> || std::is_nothrow_move_constructible_v<T> ||
                  std::is_nothrow_move_constructible_v<E>))
    constexpr expected& operator=(U&& v);

    // Assignment from unexpected<G> — value-E path
    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
                 std::is_assignable_v<E&, const G&> &&
                 (std::is_nothrow_constructible_v<E, const G&> || std::is_nothrow_move_constructible_v<T> ||
                  std::is_nothrow_move_constructible_v<E>))
    constexpr expected& operator=(const unexpected<G>& e);

    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, G> && std::is_assignable_v<E&, G> &&
                 (std::is_nothrow_constructible_v<E, G> || std::is_nothrow_move_constructible_v<T> ||
                  std::is_nothrow_move_constructible_v<E>))
    constexpr expected& operator=(unexpected<G>&& e);

    // Rebinding assignment from unexpected<G> for a reference E, one for each value category of the
    // source. E binds to what the source's error() yields. An unexpected<G> that owns its G
    // lends it as an lvalue and not as an rvalue; one that holds a reference lends it either way.
    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
                 !detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr expected& operator=(unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G&> && !detail::reference_constructs_from_temporary_v<E, G&>))
    constexpr expected& operator=(unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
                 !detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr expected& operator=(const unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> && !(std::is_constructible_v<E, const G&> &&
                                             !detail::reference_constructs_from_temporary_v<E, const G&>))
    constexpr expected& operator=(const unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
                 !detail::reference_constructs_from_temporary_v<E, G>)
    constexpr expected& operator=(unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G> && !detail::reference_constructs_from_temporary_v<E, G>))
    constexpr expected& operator=(unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
                 !detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr expected& operator=(const unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, const G> && !detail::reference_constructs_from_temporary_v<E, const G>))
    constexpr expected& operator=(const unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T,E&>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    // Emplace: destroy current value/error, construct value in-place
    template <class... Args>
        requires std::is_nothrow_constructible_v<T, Args...>
    constexpr T& emplace(Args&&... args) noexcept;

    template <class U, class... Args>
        requires std::is_nothrow_constructible_v<T, std::initializer_list<U>&, Args...>
    constexpr T& emplace(std::initializer_list<U> il, Args&&... args) noexcept;

    // \ref{expected.object.swap}, swap

    constexpr void swap(expected& rhs) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                                std::is_nothrow_swappable_v<T> &&
                                                std::is_nothrow_move_constructible_v<E> &&
                                                (std::is_reference_v<E> || std::is_nothrow_swappable_v<E>))
        requires(std::is_swappable_v<T> && (std::is_reference_v<E> || std::is_swappable_v<E>) &&
                 std::is_move_constructible_v<T> && std::is_move_constructible_v<E> &&
                 (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>));

    //! \effects Equivalent to `x.swap(y)`.
    friend constexpr void swap(expected& x, expected& y) noexcept(noexcept(x.swap(y)))
        requires(std::is_swappable_v<T> && (std::is_reference_v<E> || std::is_swappable_v<E>) &&
                 std::is_move_constructible_v<T> && std::is_move_constructible_v<E> &&
                 (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>))
    {
        x.swap(y);
    }

    // \ref{expected.object.obs}, observers

    constexpr const T* operator->() const noexcept;
    constexpr T*       operator->() noexcept;

    constexpr const T&  operator*() const& noexcept;
    constexpr T&        operator*() & noexcept;
    constexpr const T&& operator*() const&& noexcept;
    constexpr T&&       operator*() && noexcept;

    constexpr explicit operator bool() const noexcept;
    constexpr bool     has_value() const noexcept;

    constexpr const T&  value() const&;
    constexpr T&        value() &;
    constexpr const T&& value() const&&;
    constexpr T&&       value() &&;

    constexpr const E&  error() const& noexcept;
    constexpr E&        error() & noexcept;
    constexpr const E&& error() const&& noexcept;
    constexpr E&&       error() && noexcept;

    template <class U = std::remove_cv_t<T>>
    constexpr T value_or(U&& def) const&;

    template <class U = std::remove_cv_t<T>>
    constexpr T value_or(U&& def) &&;

    template <class G = error_value_type>
        requires(std::is_copy_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
                 std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
    constexpr error_value_type error_or(G&& def) const&;

    template <class G = error_value_type>
        requires(std::is_move_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
                 std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
    constexpr error_value_type error_or(G&& def) &&;

    // \ref{expected.object.monadic}, monadic operations

    template <class F>
        requires std::is_constructible_v<E, E&>
    constexpr auto and_then(F&& f) &;
    template <class F>
        requires std::is_constructible_v<E, E&&>
    constexpr auto and_then(F&& f) &&;
    template <class F>
        requires std::is_constructible_v<E, const E&>
    constexpr auto and_then(F&& f) const&;
    template <class F>
        requires std::is_constructible_v<E, const E&&>
    constexpr auto and_then(F&& f) const&&;

    template <class F>
        requires std::is_constructible_v<T, T&>
    constexpr auto or_else(F&& f) &;
    template <class F>
        requires std::is_constructible_v<T, T&&>
    constexpr auto or_else(F&& f) &&;
    template <class F>
        requires std::is_constructible_v<T, const T&>
    constexpr auto or_else(F&& f) const&;
    template <class F>
        requires std::is_constructible_v<T, const T&&>
    constexpr auto or_else(F&& f) const&&;

    template <class F>
        requires std::is_constructible_v<E, E&>
    constexpr auto transform(F&& f) &;
    template <class F>
        requires std::is_constructible_v<E, E&&>
    constexpr auto transform(F&& f) &&;
    template <class F>
        requires std::is_constructible_v<E, const E&>
    constexpr auto transform(F&& f) const&;
    template <class F>
        requires std::is_constructible_v<E, const E&&>
    constexpr auto transform(F&& f) const&&;

    template <class F>
        requires std::is_constructible_v<T, T&>
    constexpr auto transform_error(F&& f) &;
    template <class F>
        requires std::is_constructible_v<T, T&&>
    constexpr auto transform_error(F&& f) &&;
    template <class F>
        requires std::is_constructible_v<T, const T&>
    constexpr auto transform_error(F&& f) const&;
    template <class F>
        requires std::is_constructible_v<T, const T&&>
    constexpr auto transform_error(F&& f) const&&;

    // \ref{expected.object.eq}, equality operators

    //! \constraints-in-decl
    //! \constraints The expressions `*x == *y` and `x.error() == y.error()`
    //! are well-formed and their results are convertible to `bool`.
    //! \returns If `x.has_value() != y.has_value()`, `false`; otherwise, if
    //! `x.has_value()` is `true`, `*x == *y`; otherwise `x.error() ==
    //! y.error()`.
    template <class T2, class E2>
        requires(!std::is_void_v<T2>) && requires(const expected& x, const expected<T2, E2>& y) {
            { *x == *y } -> std::convertible_to<bool>;
            { x.error() == y.error() } -> std::convertible_to<bool>;
        }
    friend constexpr bool operator==(const expected& x, const expected<T2, E2>& y) {
        if (x.has_value() != y.has_value())
            return false;
        if (x.has_value())
            return *x == *y;
        return x.error() == y.error();
    }

    //! \constraints `T2` is not a specialization of `expected`. The expression
    //! `*x == val` is well-formed and its result is convertible to `bool`.
    //! \returns `x.has_value() && static_cast<bool>(*x == val)`.
    template <class T2, std::same_as<T> T1, T* = nullptr>
        requires(!detail::is_expected_specialization<T2>::value) && requires(const expected<T1, E>& x, const T2& val) {
            { *x == val } -> std::convertible_to<bool>;
        }
    friend constexpr bool operator==(const expected<T1, E>& x, const T2& val) {
        // The first parameter is deduced, and constrained to be this class.
        // Were it `const expected&`, an argument that converts to `expected`
        // would reach this operator, and checking `*x == val` for a `T2` that
        // has `expected` as an associated class would then ask for the
        // constraints of this same specialization: `T == T2` finds this
        // operator again, through the conversion from `T`. A test framework's
        // expression wrapper is such a `T2`.
        //
        // The unnamed pointer parameter puts T in the template head itself.
        // Without it the friends of expected<X, E> and expected<const X, E>
        // differ only in the constraint on T1, which is enough by the rules,
        // and MSVC reports the second as a redefinition of the first.
        return x.has_value() && static_cast<bool>(*x == val);
    }

    //! \constraints The expression `x.error() == e.error()` is well-formed and
    //! its result is convertible to `bool`.
    //! \returns `!x.has_value() && static_cast<bool>(x.error() ==
    //! e.error())`.
    template <class E2>
        requires requires(const expected& x, const unexpected<E2>& e) {
            { x.error() == e.error() } -> std::convertible_to<bool>;
        }
    friend constexpr bool operator==(const expected& x, const unexpected<E2>& e) {
        return !x.has_value() && static_cast<bool>(x.error() == e.error());
    }

  private:
    //! \expos(has_val)
    bool has_val_;
    union {
        //! \expos
        T val_;
        //! \expos
        detail::error_holder<E> unex_;
    };
};

// \rSec3[expected.object.cons]{Constructors}

//! \omit noexcept
//! \effects Value-initializes `val`.
//! \ensures `has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `val`.
template <class T, class E>
constexpr expected<T, E>::expected() noexcept(std::is_nothrow_default_constructible_v<T>)
    requires std::is_default_constructible_v<T>
    : has_val_(true) {
    std::construct_at(std::addressof(val_));
}

//! \omit noexcept
//! \constraints
//! \effects If `rhs.has_value()` is `true`, direct-non-list-initializes
//! `val` with `*rhs`. Otherwise, direct-non-list-initializes `unex` with
//! `rhs.error()`.
//! \ensures `rhs.has_value() == this->has_value()`.
//! \throws Any exception thrown by the initialization of `val` or `unex`.
//! \remarks This constructor is defined as deleted unless
//! `is_copy_constructible_v<T>` is `true` and `is_copy_constructible_v<E>`
//! is `true` or `is_reference_v<E>` is `true`. This constructor is trivial
//! if `is_trivially_copy_constructible_v<T>` is `true` and
//! `is_trivially_copy_constructible_v<E>` is `true`.
template <class T, class E>
constexpr expected<T, E>::expected(const expected& rhs) noexcept(std::is_nothrow_copy_constructible_v<T> &&
                                                                 std::is_nothrow_copy_constructible_v<E>)
    requires(std::is_copy_constructible_v<T> && std::is_copy_constructible_v<E> &&
             !(std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_constructible_v<E>))
    : has_val_(rhs.has_val_) {
    if (has_val_)
        std::construct_at(std::addressof(val_), rhs.val_);
    else
        std::construct_at(std::addressof(unex_), rhs.unex_);
}

//! \seebelow noexcept
//! \constraints
//! \item `is_move_constructible_v<T>` is `true` and
//! \item `is_move_constructible_v<E>` is `true` or `is_reference_v<E>` is
//! `true`.
//! \effects If `rhs.has_value()` is `true`, direct-non-list-initializes
//! `val` with `std::move(*rhs)`. Otherwise, direct-non-list-initializes
//! `unex` with `std::move(rhs.unex)`.
//! \ensures `rhs.has_value()` is unchanged; `rhs.has_value() ==
//! this->has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `val` or `unex`.
//! \remarks This constructor is trivial if
//! `is_trivially_move_constructible_v<T>` is `true` and
//! `is_trivially_move_constructible_v<E>` is `true`.
template <class T, class E>
constexpr expected<T, E>::expected(expected&& rhs) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                                            std::is_nothrow_move_constructible_v<E>)
    requires(std::is_move_constructible_v<T> && std::is_move_constructible_v<E> &&
             !(std::is_trivially_move_constructible_v<T> && std::is_trivially_move_constructible_v<E>))
    : has_val_(rhs.has_val_) {
    if (has_val_)
        std::construct_at(std::addressof(val_), std::move(rhs.val_));
    else
        std::construct_at(std::addressof(unex_), std::move(rhs.unex_));
}

//! \seebelow explicit
//! \group cvt-copy-ctor
//! \constraints `is_constructible_v<T, const U&>` is `true`; and
//! `is_constructible_v<E, const G&>` is `true`; and if `T` is not \cv{}
//! `bool`, `converts-from-any-cvref<T, expected<U, G>>` is `false`; and
//! `is_constructible_v<unexpected<E>, expected<U, G>&>` is `false`; and
//! `is_constructible_v<unexpected<E>, expected<U, G>>` is `false`; and
//! `is_constructible_v<unexpected<E>, const expected<U, G>&>` is `false`; and
//! `is_constructible_v<unexpected<E>, const expected<U, G>>` is `false`.
//! \effects If `rhs.has_value()`, direct-non-list-initializes `val` with
//! `*rhs`. Otherwise, direct-non-list-initializes `unex` with
//! `rhs.error()`.
//! \ensures `rhs.has_value()` is unchanged; `rhs.has_value() ==
//! this->has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `val` or `unex`.
template <class T, class E>
template <class U, class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<T, const U&> && std::is_constructible_v<E, const G&> &&
             (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
             !std::is_constructible_v<unexpected<E>, expected<U, G>&> &&
             !std::is_constructible_v<unexpected<E>, expected<U, G>&&> &&
             !std::is_constructible_v<unexpected<E>, const expected<U, G>&> &&
             !std::is_constructible_v<unexpected<E>, const expected<U, G>&&>)
constexpr expected<T, E>::expected(const expected<U, G>& rhs) : has_val_(rhs.has_value()) {
    if (has_val_)
        std::construct_at(std::addressof(val_), *rhs);
    else
        std::construct_at(std::addressof(unex_), rhs.error());
}

//! \seebelow explicit
//! \also cvt-copy-ctor
template <class T, class E>
template <class U, class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<T, U> && std::is_constructible_v<E, G> &&
             (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
             !std::is_constructible_v<unexpected<E>, expected<U, G>&> &&
             !std::is_constructible_v<unexpected<E>, expected<U, G>&&> &&
             !std::is_constructible_v<unexpected<E>, const expected<U, G>&> &&
             !std::is_constructible_v<unexpected<E>, const expected<U, G>&&>)
constexpr expected<T, E>::expected(expected<U, G>&& rhs) : has_val_(rhs.has_value()) {
    if (has_val_)
        std::construct_at(std::addressof(val_), *std::move(rhs));
    else
        std::construct_at(std::addressof(unex_), std::move(rhs).error());
}

//! \seebelow explicit
//! \group cvt-borrow-ctor
//! Let `UF` and `GF` be `U&` and `G&` for the first overload, `const U&`
//! and `const G&` for the second, `U` and `G` for the third, and `const
//! U` and `const G` for the fourth. Let `r` be `rhs` for the first two
//! overloads and `std::move(rhs)` for the other two.
//! \constraints
//! \item `E` is a reference type; and
//! \item `is_same_v<expected<U, G>, expected>` is `false`; and
//! \item `is_constructible_v<T, UF>` is `true`; and
//! \item `is_constructible_v<E, GF>` is `true`; and
//! \item if `T` is not \cv{} `bool`,
//! `converts-from-any-cvref<T, expected<U, G>>` is `false`.
//! \effects If `rhs.has_value()` is `true`, direct-non-list-initializes
//! `val` with `*r`. Otherwise, initializes `unex` so that it refers to
//! the object that `static_cast<E>(r.error())` refers to.
//! \ensures `rhs.has_value()` is unchanged; `rhs.has_value() ==
//! this->has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `val`.
//! \remarks Each of these constructors is defined as deleted if
//! `reference_constructs_from_temporary_v<E, GF>` is `true`. The
//! expression inside `explicit` is equivalent to `!is_convertible_v<UF,
//! T> || !is_convertible_v<GF, E>`.
template <class T, class E>
template <class U, class G>
    requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
             std::is_constructible_v<T, U&> && std::is_constructible_v<E, G&> &&
             (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
             !detail::reference_constructs_from_temporary_v<E, G&>)
constexpr expected<T, E>::expected(expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<T, U&> &&
                                                                 std::is_nothrow_constructible_v<E, G&>)
    : has_val_(rhs.has_value()) {
    if (has_val_)
        std::construct_at(std::addressof(val_), *rhs);
    else
        std::construct_at(std::addressof(unex_), rhs.error());
}

//! \seebelow explicit
//! \also cvt-borrow-ctor
template <class T, class E>
template <class U, class G>
    requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
             std::is_constructible_v<T, const U&> && std::is_constructible_v<E, const G&> &&
             (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
             !detail::reference_constructs_from_temporary_v<E, const G&>)
constexpr expected<T, E>::expected(const expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<T, const U&> &&
                                                                       std::is_nothrow_constructible_v<E, const G&>)
    : has_val_(rhs.has_value()) {
    if (has_val_)
        std::construct_at(std::addressof(val_), *rhs);
    else
        std::construct_at(std::addressof(unex_), rhs.error());
}

//! \seebelow explicit
//! \also cvt-borrow-ctor
template <class T, class E>
template <class U, class G>
    requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
             std::is_constructible_v<T, U> && std::is_constructible_v<E, G> &&
             (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
             !detail::reference_constructs_from_temporary_v<E, G>)
constexpr expected<T, E>::expected(expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<T, U> &&
                                                                  std::is_nothrow_constructible_v<E, G>)
    : has_val_(rhs.has_value()) {
    if (has_val_)
        std::construct_at(std::addressof(val_), *std::move(rhs));
    else
        std::construct_at(std::addressof(unex_), std::move(rhs).error());
}

//! \seebelow explicit
//! \also cvt-borrow-ctor
template <class T, class E>
template <class U, class G>
    requires(std::is_reference_v<E> && !(std::is_same_v<U, T> && std::is_same_v<G, E>) &&
             std::is_constructible_v<T, const U> && std::is_constructible_v<E, const G> &&
             (std::is_same_v<bool, std::remove_cv_t<T>> || !detail::converts_from_any_cvref<T, expected<U, G>>) &&
             !detail::reference_constructs_from_temporary_v<E, const G>)
constexpr expected<T, E>::expected(const expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<T, const U> &&
                                                                        std::is_nothrow_constructible_v<E, const G>)
    : has_val_(rhs.has_value()) {
    if (has_val_)
        std::construct_at(std::addressof(val_), *std::move(rhs));
    else
        std::construct_at(std::addressof(unex_), std::move(rhs).error());
}

//! \constraints `is_same_v<remove_cvref_t<U>, in_place_t>` is `false`; and
//! `is_same_v<remove_cvref_t<U>, unexpect_t>` is `false`; and
//! `is_same_v<remove_cvref_t<U>, expected>` is `false`; and
//! `is_constructible_v<T, U>` is `true`; and `remove_cvref_t<U>` is not a
//! specialization of `unexpected`; and if `T` is \cv{} `bool`,
//! `remove_cvref_t<U>` is not a specialization of `expected`.
//! \effects Direct-non-list-initializes `val` with `std::forward<U>(v)`.
//! \ensures `has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `val`.
template <class T, class E>
template <class U>
    requires(!std::is_same_v<std::remove_cvref_t<U>, std::in_place_t> &&
             !std::is_same_v<std::remove_cvref_t<U>, unexpect_t> &&
             !std::is_same_v<std::remove_cvref_t<U>, expected<T, E>> && std::is_constructible_v<T, U> &&
             !detail::is_unexpected_specialization<std::remove_cvref_t<U>>::value &&
             (!std::is_same_v<bool, std::remove_cv_t<T>> ||
              !detail::is_expected_specialization<std::remove_cvref_t<U>>::value))
constexpr expected<T, E>::expected(U&& v) : has_val_(true) {
    std::construct_at(std::addressof(val_), std::forward<U>(v));
}

//! \group cvt-unexpected-ctor
//! \constraints `is_constructible_v<E, const G&>` is `true`.
//! \effects Direct-non-list-initializes `unex` with
//! `std::forward<const G&>(e.error())`.
//! \ensures `has_value()` is `false`.
//! \throws Any exception thrown by the initialization of `unex`.
template <class T, class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&>)
constexpr expected<T, E>::expected(const unexpected<G>& e) : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \also cvt-unexpected-ctor
template <class T, class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, G>)
constexpr expected<T, E>::expected(unexpected<G>&& e) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \seebelow explicit
//! \group cvt-unexpected-ctor-ref
//! Let `GF` be `G&` for the first overload, `const G&` for the
//! second, `G` for the third and `const G` for the fourth. Let `r` be
//! `e` for the first two overloads and `std::move(e)` for the other two.
//! \constraints `E` is a reference type; `is_constructible_v<E, GF>`
//! is `true`; and `reference_constructs_from_temporary_v<E, GF>` is
//! `false`.
//! \effects Initializes `unex` so that it refers to the object that
//! `static_cast<E>(r.error())` refers to.
//! \ensures `has_value()` is `false`.
//! \remarks The expression inside `explicit` is equivalent to
//! `!is_convertible_v<GF, E>`. When `E` is a reference type and the
//! other constraints are not met, each of these constructors is
//! defined as deleted.
//! \begin{note}
//! An `unexpected<G>` that owns its error lends it as an lvalue and
//! not as an rvalue. An `unexpected<G&>` lends what it refers to in
//! any value category.
//! \end{note}
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
             !detail::reference_constructs_from_temporary_v<E, G&>)
constexpr expected<T, E>::expected(unexpected<G>& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \seebelow explicit
//! \also cvt-unexpected-ctor-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
             !detail::reference_constructs_from_temporary_v<E, const G&>)
constexpr expected<T, E>::expected(const unexpected<G>& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \seebelow explicit
//! \also cvt-unexpected-ctor-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
             !detail::reference_constructs_from_temporary_v<E, G>)
constexpr expected<T, E>::expected(unexpected<G>&& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \seebelow explicit
//! \also cvt-unexpected-ctor-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
             !detail::reference_constructs_from_temporary_v<E, const G>)
constexpr expected<T, E>::expected(const unexpected<G>&& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \constraints `is_constructible_v<T, Args...>` is `true`.
//! \effects Direct-non-list-initializes `val` with
//! `std::forward<Args>(args)...`.
//! \ensures `has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `val`.
template <class T, class E>
template <class... Args>
    requires std::is_constructible_v<T, Args...>
constexpr expected<T, E>::expected(std::in_place_t, Args&&... args) : has_val_(true) {
    std::construct_at(std::addressof(val_), std::forward<Args>(args)...);
}

//! \constraints `is_constructible_v<T, initializer_list<U>&, Args...>` is
//! `true`.
//! \effects Direct-non-list-initializes `val` with `il,
//! std::forward<Args>(args)...`.
//! \ensures `has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `val`.
template <class T, class E>
template <class U, class... Args>
    requires std::is_constructible_v<T, std::initializer_list<U>&, Args...>
constexpr expected<T, E>::expected(std::in_place_t, std::initializer_list<U> il, Args&&... args) : has_val_(true) {
    std::construct_at(std::addressof(val_), il, std::forward<Args>(args)...);
}

//! \constraints `is_constructible_v<E, Args...>` is `true`.
//! \effects Direct-non-list-initializes `unex` with
//! `std::forward<Args>(args)...`.
//! \ensures `has_value()` is `false`.
//! \throws Any exception thrown by the initialization of `unex`.
template <class T, class E>
template <class... Args>
    requires(std::is_constructible_v<E, Args...> && !detail::unexpect_dangles_v<E, Args...>)
constexpr expected<T, E>::expected(unexpect_t, Args&&... args) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::in_place, std::forward<Args>(args)...);
}

//! \constraints `is_reference_v<E>` is `false`, and `is_constructible_v<E,
//! initializer_list<U>&, Args...>` is `true`.
//! \effects Direct-non-list-initializes `unex` with `il,
//! std::forward<Args>(args)...`.
//! \ensures `has_value()` is `false`.
//! \throws Any exception thrown by the initialization of `unex`.
//! \remarks An overload with the same parameter types is defined as
//! deleted when `E` is an lvalue reference type. An initializer list
//! cannot provide the required long-lived error referent.
template <class T, class E>
template <class U, class... Args>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, std::initializer_list<U>&, Args...>)
constexpr expected<T, E>::expected(unexpect_t, std::initializer_list<U> il, Args&&... args) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::in_place, il, std::forward<Args>(args)...);
}

// \rSec3[expected.object.dtor]{Destructor}

//! \constraints
//! \effects If `has_value()` is `true`, destroys `val`, otherwise destroys
//! `unex`.
//! \remarks If `is_trivially_destructible_v<T>` is `true`, and
//! `is_trivially_destructible_v<E>` is `true`, then this destructor is a
//! trivial destructor.
template <class T, class E>
constexpr expected<T, E>::~expected()
    requires(!(std::is_trivially_destructible_v<T> && std::is_trivially_destructible_v<E>))
{
    if (has_val_)
        std::destroy_at(std::addressof(val_));
    else
        std::destroy_at(std::addressof(unex_));
}

// =============================================================================
// \rSec3[expected.object.assign]{Assignment}

//! \omit noexcept
//! \constraints
//! \effects If `this->has_value() && rhs.has_value()`, equivalent to `val
//! = *rhs`. Otherwise, if `this->has_value()`, equivalent to
//! `reinit-expected(unex, val, rhs.error())`. Otherwise, if
//! `rhs.has_value()`, equivalent to `reinit-expected(val, unex, *rhs)`.
//! Otherwise, equivalent to `unex = rhs.unex`. Then, if no exception was
//! thrown, equivalent to: `has_val = rhs.has_value(); return *this;` When
//! `E` is an lvalue reference type, each of the cases above that
//! initializes or assigns `unex` rebinds it: `unex` comes to refer to the
//! same object as `rhs`'s error. No previously or subsequently referenced
//! object is assigned through.
//! \returns `*this`.
//! \remarks This operator is defined as deleted unless
//! `is_copy_assignable_v<T>` is `true` and `is_copy_constructible_v<T>` is
//! `true` and `is_copy_assignable_v<E>` is `true` or `is_reference_v<E>`
//! is `true` and `is_copy_constructible_v<E>` is `true` or
//! `is_reference_v<E>` is `true` and `is_nothrow_move_constructible_v<T>
//! || is_nothrow_move_constructible_v<E>` is `true`. This operator is
//! trivial if `is_trivially_copy_constructible_v<T>`,
//! `is_trivially_copy_assignable_v<T>`, `is_trivially_destructible_v<T>`,
//! `is_trivially_copy_constructible_v<E>`,
//! `is_reference_v<E> || is_trivially_copy_assignable_v<E>`, and
//! `is_trivially_destructible_v<E>` are all `true`.
template <class T, class E>
constexpr expected<T, E>& expected<T, E>::operator=(const expected& rhs) noexcept(
    std::is_nothrow_copy_constructible_v<T> && std::is_nothrow_copy_assignable_v<T> &&
    (std::is_reference_v<E> || (std::is_nothrow_copy_constructible_v<E> && std::is_nothrow_copy_assignable_v<E>)))
    requires(std::is_copy_constructible_v<T> && std::is_copy_assignable_v<T> &&
             (std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)) &&
             (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>) &&
             !(std::is_trivially_copy_constructible_v<T> && std::is_trivially_copy_assignable_v<T> &&
               std::is_trivially_destructible_v<T> && std::is_trivially_copy_constructible_v<E> &&
               (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
               std::is_trivially_destructible_v<E>))
{
    if (has_val_ && rhs.has_val_) {
        val_ = rhs.val_;
    } else if (!has_val_ && !rhs.has_val_) {
        unex_ = rhs.unex_;
    } else if (has_val_) {
        // was value, now error
        detail::reinit_expected(unex_, val_, rhs.unex_);
        has_val_ = false;
    } else {
        // was error, now value
        detail::reinit_expected(val_, unex_, rhs.val_);
        has_val_ = true;
    }
    return *this;
}

//! \seebelow noexcept
//! \constraints
//! \item `is_move_constructible_v<T>` is `true` and
//! \item `is_move_assignable_v<T>` is `true` and
//! \item `is_move_constructible_v<E>` is `true` or `is_reference_v<E>` is
//! `true` and
//! \item `is_move_assignable_v<E>` is `true` or `is_reference_v<E>` is
//! `true` and
//! \item `is_nothrow_move_constructible_v<T> ||
//! is_nothrow_move_constructible_v<E>` is `true`.
//! \effects If `this->has_value() && rhs.has_value()`, equivalent to `val
//! = std::move(*rhs)`. Otherwise, if `this->has_value()`, equivalent to
//! `reinit-expected(unex, val, std::move(rhs.unex))`. Otherwise, if
//! `rhs.has_value()`, equivalent to `reinit-expected(val, unex,
//! std::move(*rhs))`. Otherwise, equivalent to `unex =
//! std::move(rhs.unex)`. Then, if no exception was thrown, equivalent to:
//! `has_val = rhs.has_value(); return *this;` When `E` is an lvalue
//! reference type, each of the cases above that initializes or assigns
//! `unex` rebinds it: `unex` comes to refer to the same object as `rhs`'s
//! error. No previously or subsequently referenced object is assigned
//! through.
//! \returns `*this`.
//! \remarks The exception specification is equivalent to
//! `is_nothrow_move_assignable_v<T> && is_nothrow_move_constructible_v<T>
//! && (is_reference_v<E> || (is_nothrow_move_assignable_v<E> &&
//! is_nothrow_move_constructible_v<E>))`. This operator is trivial if
//! `is_trivially_move_constructible_v<T>`,
//! `is_trivially_move_assignable_v<T>`, `is_trivially_destructible_v<T>`,
//! `is_trivially_move_constructible_v<E>`,
//! `is_reference_v<E> || is_trivially_move_assignable_v<E>`, and
//! `is_trivially_destructible_v<E>` are all `true`.
template <class T, class E>
constexpr expected<T, E>& expected<T, E>::operator=(expected&& rhs) noexcept(
    std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T> &&
    (std::is_reference_v<E> || (std::is_nothrow_move_constructible_v<E> && std::is_nothrow_move_assignable_v<E>)))
    requires(std::is_move_constructible_v<T> && std::is_move_assignable_v<T> &&
             (std::is_reference_v<E> || (std::is_move_constructible_v<E> && std::is_move_assignable_v<E>)) &&
             (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>) &&
             !(std::is_trivially_move_constructible_v<T> && std::is_trivially_move_assignable_v<T> &&
               std::is_trivially_destructible_v<T> && std::is_trivially_move_constructible_v<E> &&
               (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
               std::is_trivially_destructible_v<E>))
{
    if (has_val_ && rhs.has_val_) {
        val_ = std::move(rhs.val_);
    } else if (!has_val_ && !rhs.has_val_) {
        unex_ = std::move(rhs.unex_);
    } else if (has_val_) {
        detail::reinit_expected(unex_, val_, std::move(rhs.unex_));
        has_val_ = false;
    } else {
        detail::reinit_expected(val_, unex_, std::move(rhs.val_));
        has_val_ = true;
    }
    return *this;
}

//! \constraints `is_same_v<expected, remove_cvref_t<U>>` is `false`; and
//! `remove_cvref_t<U>` is not a specialization of `unexpected`; and
//! `is_constructible_v<T, U>` is `true`; and `is_assignable_v<T&, U>` is
//! `true`; and `is_nothrow_constructible_v<T, U> ||
//! is_nothrow_move_constructible_v<T> ||
//! is_nothrow_move_constructible_v<E>` is `true`.
//! \effects If `has_value()` is `true`, equivalent to: `val =
//! std::forward<U>(v);` Otherwise, equivalent to: `reinit-expected(val,
//! unex, std::forward<U>(v)); has_val = true;`
//! \returns `*this`.
template <class T, class E>
template <class U>
    requires(!std::is_same_v<expected<T, E>, std::remove_cvref_t<U>> &&
             !detail::is_unexpected_specialization<std::remove_cvref_t<U>>::value && std::is_constructible_v<T, U> &&
             std::is_assignable_v<T&, U> &&
             (std::is_nothrow_constructible_v<T, U> || std::is_nothrow_move_constructible_v<T> ||
              std::is_nothrow_move_constructible_v<E>))
constexpr expected<T, E>& expected<T, E>::operator=(U&& v) {
    if (has_val_) {
        val_ = std::forward<U>(v);
    } else {
        detail::reinit_expected(val_, unex_, std::forward<U>(v));
        has_val_ = true;
    }
    return *this;
}

//! \group cvt-unexpected-assign
//! \constraints `is_constructible_v<E, const G&>` is `true`; and
//! `is_assignable_v<E&, const G&>` is `true`; and
//! `is_nothrow_constructible_v<E, const G&> ||
//! is_nothrow_move_constructible_v<T> ||
//! is_nothrow_move_constructible_v<E>` is `true`.
//! \effects If `has_value()` is `true`, equivalent to:
//! `reinit-expected(unex, val, e.error()); has_val = false;` Otherwise,
//! equivalent to: `unex.error() = e.error();`
//! \returns `*this`.
template <class T, class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&> && std::is_assignable_v<E&, const G&> &&
             (std::is_nothrow_constructible_v<E, const G&> || std::is_nothrow_move_constructible_v<T> ||
              std::is_nothrow_move_constructible_v<E>))
constexpr expected<T, E>& expected<T, E>::operator=(const unexpected<G>& e) {
    if (!has_val_) {
        unex_.error() = e.error();
    } else {
        detail::reinit_expected(unex_, val_, e.error());
        has_val_ = false;
    }
    return *this;
}

//! \also cvt-unexpected-assign
template <class T, class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, G> && std::is_assignable_v<E&, G> &&
             (std::is_nothrow_constructible_v<E, G> || std::is_nothrow_move_constructible_v<T> ||
              std::is_nothrow_move_constructible_v<E>))
constexpr expected<T, E>& expected<T, E>::operator=(unexpected<G>&& e) {
    if (!has_val_) {
        unex_.error() = std::move(e).error();
    } else {
        detail::reinit_expected(unex_, val_, std::move(e).error());
        has_val_ = false;
    }
    return *this;
}

//! \group cvt-unexpected-assign-ref
//! Let `GF` be `G&` for the first overload, `const G&` for the
//! second, `G` for the third and `const G` for the fourth. Let `r` be
//! `e` for the first two overloads and `std::move(e)` for the other two.
//! \constraints `E` is a reference type; `is_constructible_v<E, GF>`
//! is `true`; and `reference_constructs_from_temporary_v<E, GF>` is
//! `false`.
//! \effects Makes `unex` refer to the object that
//! `static_cast<E>(r.error())` refers to. If `has_value()` is `true`, destroys `val` first. The object `unex`
//! previously referred to, if any, is not accessed.
//! \ensures `has_value()` is `false`.
//! \returns `*this`.
//! \remarks When `E` is a reference type and the other constraints are
//! not met, each of these operators is defined as deleted.
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
             !detail::reference_constructs_from_temporary_v<E, G&>)
constexpr expected<T, E>& expected<T, E>::operator=(unexpected<G>& e) noexcept {
    if (has_val_) {
        std::destroy_at(std::addressof(val_));
        std::construct_at(std::addressof(unex_), e.error());
        has_val_ = false;
    } else {
        std::construct_at(std::addressof(unex_), e.error());
    }
    return *this;
}

//! \also cvt-unexpected-assign-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
             !detail::reference_constructs_from_temporary_v<E, const G&>)
constexpr expected<T, E>& expected<T, E>::operator=(const unexpected<G>& e) noexcept {
    if (has_val_) {
        std::destroy_at(std::addressof(val_));
        std::construct_at(std::addressof(unex_), e.error());
        has_val_ = false;
    } else {
        std::construct_at(std::addressof(unex_), e.error());
    }
    return *this;
}

//! \also cvt-unexpected-assign-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
             !detail::reference_constructs_from_temporary_v<E, G>)
constexpr expected<T, E>& expected<T, E>::operator=(unexpected<G>&& e) noexcept {
    if (has_val_) {
        std::destroy_at(std::addressof(val_));
        std::construct_at(std::addressof(unex_), std::move(e).error());
        has_val_ = false;
    } else {
        std::construct_at(std::addressof(unex_), std::move(e).error());
    }
    return *this;
}

//! \also cvt-unexpected-assign-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
             !detail::reference_constructs_from_temporary_v<E, const G>)
constexpr expected<T, E>& expected<T, E>::operator=(const unexpected<G>&& e) noexcept {
    if (has_val_) {
        std::destroy_at(std::addressof(val_));
        std::construct_at(std::addressof(unex_), std::move(e).error());
        has_val_ = false;
    } else {
        std::construct_at(std::addressof(unex_), std::move(e).error());
    }
    return *this;
}

// =============================================================================
// [expected.object.assign] Out-of-line emplace definitions
// =============================================================================

//! \constraints `is_nothrow_constructible_v<T, Args...>` is `true`.
//! \effects Equivalent to: `if (has_value()) { destroy_at(addressof(val));
//! } else { destroy_at(addressof(unex)); has_val = true; } return
//! *construct_at(addressof(val), std::forward<Args>(args)...);`
template <class T, class E>
template <class... Args>
    requires std::is_nothrow_constructible_v<T, Args...>
constexpr T& expected<T, E>::emplace(Args&&... args) noexcept {
    if (has_val_)
        std::destroy_at(std::addressof(val_));
    else
        std::destroy_at(std::addressof(unex_));
    std::construct_at(std::addressof(val_), std::forward<Args>(args)...);
    has_val_ = true;
    return val_;
}

//! \constraints `is_nothrow_constructible_v<T, initializer_list<U>&,
//! Args...>` is `true`.
//! \effects Equivalent to: `if (has_value()) {
//! destroy_at(addressof(val)); } else { destroy_at(addressof(unex));
//! has_val = true; } return *construct_at(addressof(val), il,
//! std::forward<Args>(args)...);`
template <class T, class E>
template <class U, class... Args>
    requires std::is_nothrow_constructible_v<T, std::initializer_list<U>&, Args...>
constexpr T& expected<T, E>::emplace(std::initializer_list<U> il, Args&&... args) noexcept {
    if (has_val_)
        std::destroy_at(std::addressof(val_));
    else
        std::destroy_at(std::addressof(unex_));
    std::construct_at(std::addressof(val_), il, std::forward<Args>(args)...);
    has_val_ = true;
    return val_;
}

// \rSec3[expected.object.swap]{Swap}

//! \seebelow noexcept
//! \effects If `this->has_value()` and `rhs.has_value()`, equivalent to
//! `using std::swap; swap(val, rhs.val);`. If neither `*this` nor `rhs`
//! contains a value, equivalent to `using std::swap; swap(unex,
//! rhs.unex);`. If `rhs.has_value()` is `false` and `this->has_value()` is
//! `true`, exchanges the value and error between `*this` and `rhs`
//! (moving through a temporary so a failed move leaves both objects
//! unchanged), leaving `has_value()` `false` and `rhs.has_value()` `true`.
//! If `rhs.has_value()` is `true` and `this->has_value()` is `false`,
//! equivalent to `rhs.swap(*this)`.
//! \throws Any exception thrown by the expressions in the
//! \Fundescx{Effects}.
//! \remarks The exception specification is equivalent to
//! `is_nothrow_move_constructible_v<T> && is_nothrow_swappable_v<T> &&
//! is_nothrow_move_constructible_v<E> && (is_reference_v<E> ||
//! is_nothrow_swappable_v<E>)`.
template <class T, class E>
constexpr void expected<T, E>::swap(expected& rhs) noexcept(std::is_nothrow_move_constructible_v<T> &&
                                                            std::is_nothrow_swappable_v<T> &&
                                                            std::is_nothrow_move_constructible_v<E> &&
                                                            (std::is_reference_v<E> || std::is_nothrow_swappable_v<E>))
    requires(std::is_swappable_v<T> && (std::is_reference_v<E> || std::is_swappable_v<E>) &&
             std::is_move_constructible_v<T> && std::is_move_constructible_v<E> &&
             (std::is_nothrow_move_constructible_v<T> || std::is_nothrow_move_constructible_v<E>))
{
    if (has_val_ && rhs.has_val_) {
        using std::swap;
        swap(val_, rhs.val_);
    } else if (!has_val_ && !rhs.has_val_) {
        using std::swap;
        swap(unex_, rhs.unex_);
    } else if (has_val_) {
        // this has value, rhs has error
        if constexpr (std::is_nothrow_move_constructible_v<E>) {
            detail::error_holder<E> tmp(std::move(rhs.unex_));
            std::destroy_at(std::addressof(rhs.unex_));
            if constexpr (std::is_nothrow_move_constructible_v<T>) {
                std::construct_at(std::addressof(rhs.val_), std::move(val_));
                std::destroy_at(std::addressof(val_));
                std::construct_at(std::addressof(unex_), std::move(tmp));
            } else {
                try {
                    std::construct_at(std::addressof(rhs.val_), std::move(val_));
                    std::destroy_at(std::addressof(val_));
                    std::construct_at(std::addressof(unex_), std::move(tmp));
                } catch (...) {
                    std::construct_at(std::addressof(rhs.unex_), std::move(tmp));
                    throw;
                }
            }
        } else {
            T tmp(std::move(val_));
            std::destroy_at(std::addressof(val_));
            try {
                std::construct_at(std::addressof(unex_), std::move(rhs.unex_));
                std::destroy_at(std::addressof(rhs.unex_));
                std::construct_at(std::addressof(rhs.val_), std::move(tmp));
            } catch (...) {
                std::construct_at(std::addressof(val_), std::move(tmp));
                throw;
            }
        }
        has_val_     = false;
        rhs.has_val_ = true;
    } else {
        // this has error, rhs has value
        rhs.swap(*this);
    }
}

// =============================================================================
// \rSec3[expected.object.obs]{Observers}

//! \group obs-arrow
//! \hardexpects `has_value()` is `true`.
//! \returns `addressof(val)`.
template <class T, class E>
constexpr const T* expected<T, E>::operator->() const noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::addressof(val_);
}

//! \also obs-arrow
template <class T, class E>
constexpr T* expected<T, E>::operator->() noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::addressof(val_);
}

//! \group obs-star-lval
//! \hardexpects `has_value()` is `true`.
//! \returns `val`.
template <class T, class E>
constexpr const T& expected<T, E>::operator*() const& noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return val_;
}

//! \also obs-star-lval
template <class T, class E>
constexpr T& expected<T, E>::operator*() & noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return val_;
}

//! \group obs-star-rval
//! \hardexpects `has_value()` is `true`.
//! \returns `std::move(val)`.
template <class T, class E>
constexpr const T&& expected<T, E>::operator*() const&& noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::move(val_);
}

//! \also obs-star-rval
template <class T, class E>
constexpr T&& expected<T, E>::operator*() && noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::move(val_);
}

//! \group obs-bool
//! \returns `has_val`.
template <class T, class E>
constexpr expected<T, E>::operator bool() const noexcept {
    return has_val_;
}

//! \also obs-bool
template <class T, class E>
constexpr bool expected<T, E>::has_value() const noexcept {
    return has_val_;
}

//! \freestanding-deleted
//! \group obs-value-lval
//! \mandates `is_copy_constructible_v<error_value_type>` is `true`.
//! \returns `val`, if `has_value()` is `true`.
//! \throws `bad_expected_access(as_const(error()))` if `has_value()` is
//! `false`.
template <class T, class E>
constexpr const T& expected<T, E>::value() const& {
    static_assert(std::is_copy_constructible_v<error_value_type>, "value() requires is_copy_constructible_v<E>");
    if (!has_val_)
        throw bad_expected_access<error_value_type>(unex_.error());
    return val_;
}

//! \freestanding-deleted
//! \also obs-value-lval
template <class T, class E>
constexpr T& expected<T, E>::value() & {
    static_assert(std::is_copy_constructible_v<error_value_type>, "value() requires is_copy_constructible_v<E>");
    if (!has_val_)
        throw bad_expected_access<error_value_type>(unex_.error());
    return val_;
}

//! \freestanding-deleted
//! \group obs-value-rval
//! \mandates `is_copy_constructible_v<error_value_type>` is `true` and
//! `is_constructible_v<error_value_type,
//! decltype(std::move(unex).error())>` is `true`.
//! \returns `std::move(val)`, if `has_value()` is `true`.
//! \throws `bad_expected_access(std::move(unex).error())` if `has_value()` is
//! `false`.
template <class T, class E>
constexpr const T&& expected<T, E>::value() const&& {
    if constexpr (std::is_reference_v<E>) {
        static_assert(std::is_copy_constructible_v<error_value_type> && std::is_move_constructible_v<error_value_type>,
                      "value() const&& requires E to be copy and move constructible");
    } else {
        static_assert(std::is_copy_constructible_v<E> &&
                          std::is_constructible_v<E, decltype(std::move(unex_).error())>,
                      "value() && requires E be copy-constructible and constructible from move(error())");
    }
    if (!has_val_)
        throw bad_expected_access<error_value_type>(std::move(unex_).error());
    return std::move(val_);
}

//! \freestanding-deleted
//! \also obs-value-rval
template <class T, class E>
constexpr T&& expected<T, E>::value() && {
    if constexpr (std::is_reference_v<E>) {
        static_assert(std::is_copy_constructible_v<error_value_type> && std::is_move_constructible_v<error_value_type>,
                      "value() && requires E to be copy and move constructible");
    } else {
        static_assert(std::is_copy_constructible_v<E> &&
                          std::is_constructible_v<E, decltype(std::move(unex_).error())>,
                      "value() && requires E be copy-constructible and constructible from move(error())");
    }
    if (!has_val_)
        throw bad_expected_access<error_value_type>(std::move(unex_).error());
    return std::move(val_);
}

//! \group obs-error-lval
//! \hardexpects `has_value()` is `false`.
//! \returns `unex.error()`.
template <class T, class E>
constexpr const E& expected<T, E>::error() const& noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return unex_.error();
}

//! \also obs-error-lval
template <class T, class E>
constexpr E& expected<T, E>::error() & noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return unex_.error();
}

//! \group obs-error-rval
//! \hardexpects `has_value()` is `false`.
//! \returns `std::move(unex).error()`.
template <class T, class E>
constexpr const E&& expected<T, E>::error() const&& noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::move(unex_).error();
}

//! \also obs-error-rval
template <class T, class E>
constexpr E&& expected<T, E>::error() && noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::move(unex_).error();
}

//! \returns `has_value() ? **this : static_cast<T>(std::forward<U>(def))`.
template <class T, class E>
template <class U>
constexpr T expected<T, E>::value_or(U&& def) const& {
    static_assert(detail::may_return_fallback<T, U>,
                  "value_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    static_assert(std::is_copy_constructible_v<T>, "value_or requires is_copy_constructible_v<T>");
    static_assert(std::is_convertible_v<U, T>, "value_or requires is_convertible_v<U, T>");
    if (has_val_)
        return val_;
    return static_cast<T>(std::forward<U>(def));
}

//! \returns `has_value() ? std::move(**this) :
//! static_cast<T>(std::forward<U>(def))`.
template <class T, class E>
template <class U>
constexpr T expected<T, E>::value_or(U&& def) && {
    static_assert(detail::may_return_fallback<T, U>,
                  "value_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    static_assert(std::is_move_constructible_v<T>, "value_or requires is_move_constructible_v<T>");
    static_assert(std::is_convertible_v<U, T>, "value_or requires is_convertible_v<U, T>");
    if (has_val_)
        return std::move(val_);
    return static_cast<T>(std::forward<U>(def));
}

//! \constraints `is_copy_constructible_v<error_value_type>` is `true` and
//! `is_convertible_v<G, error_value_type>` is `true`.
//! \mandates `is_copy_constructible_v<error_value_type>` is `true` and
//! `is_convertible_v<G, error_value_type>` is `true`.
//! \returns `std::forward<G>(def)` if `has_value()` is `true`, `error()`
//! otherwise.
template <class T, class E>
template <class G>
    requires(std::is_copy_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
             std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
constexpr typename expected<T, E>::error_value_type expected<T, E>::error_or(G&& def) const& {
    static_assert(detail::may_return_fallback<error_value_type, G>,
                  "error_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    if (!has_val_)
        return unex_.error();
    return static_cast<error_value_type>(std::forward<G>(def));
}

//! \constraints `is_move_constructible_v<error_value_type>` is `true` and
//! `is_convertible_v<G, error_value_type>` is `true`.
//! \mandates `is_move_constructible_v<error_value_type>` is `true` and
//! `is_convertible_v<G, error_value_type>` is `true`.
//! \returns `std::forward<G>(def)` if `has_value()` is `true`,
//! `std::move(unex).error()` otherwise.
template <class T, class E>
template <class G>
    requires(std::is_move_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
             std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
constexpr typename expected<T, E>::error_value_type expected<T, E>::error_or(G&& def) && {
    static_assert(detail::may_return_fallback<error_value_type, G>,
                  "error_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    if (!has_val_)
        return std::move(unex_).error();
    return static_cast<error_value_type>(std::forward<G>(def));
}

// =============================================================================
// \rSec3[expected.object.monadic]{Monadic operations}

//! \group monadic-and-then-lval
//! \constraints `is_constructible_v<E, decltype(error())>` is `true`.
//! \mandates `U` is a specialization of `expected` and
//! `is_same_v<typename U::error_type, E>` is `true`.
//! \effects Equivalent to: `if (has_value()) return
//! invoke(std::forward<F>(f), val); else return U(unexpect, error());`
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, E&>
constexpr auto expected<T, E>::and_then(F&& f) & {
    using U = std::remove_cvref_t<std::invoke_result_t<F, decltype((val_))>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f), val_);
    return U(unexpect, unex_.error());
}

//! \group monadic-and-then-rval
//! \constraints `is_constructible_v<E, decltype(std::move(unex).error())>` is
//! `true`.
//! \mandates `U` is a specialization of `expected` and
//! `is_same_v<typename U::error_type, E>` is `true`.
//! `may-keep-from-rvalue<T, lends<U>>` is `true`.
//! \effects Equivalent to: `if (has_value()) return
//! invoke(std::forward<F>(f), std::move(val)); else return U(unexpect,
//! std::move(unex).error());`
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, E&&>
constexpr auto expected<T, E>::and_then(F&& f) && {
    using U = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::move(val_))>>;
    static_assert(detail::may_keep_from_rvalue<T, detail::lends<U>>,
                  "and_then: on an rvalue expected whose value neither is a reference nor lends, F may not return an "
                  "expected that lends; call and_then on an lvalue");
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f), std::move(val_));
    return U(unexpect, std::move(unex_).error());
}

//! \also monadic-and-then-lval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, const E&>
constexpr auto expected<T, E>::and_then(F&& f) const& {
    using U = std::remove_cvref_t<std::invoke_result_t<F, decltype((val_))>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f), val_);
    return U(unexpect, unex_.error());
}

//! \also monadic-and-then-rval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, const E&&>
constexpr auto expected<T, E>::and_then(F&& f) const&& {
    using U = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::move(val_))>>;
    static_assert(detail::may_keep_from_rvalue<T, detail::lends<U>>,
                  "and_then: on an rvalue expected whose value neither is a reference nor lends, F may not return an "
                  "expected that lends; call and_then on an lvalue");
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f), std::move(val_));
    return U(unexpect, std::move(unex_).error());
}

//! \group monadic-or-else-lval
//! \constraints `is_constructible_v<T, decltype((val))>` is `true`.
//! \mandates `G` is `expected<T, X>` for some type `X`.
//! \effects Equivalent to: `if (has_value()) return G(in_place, val); else
//! return invoke(std::forward<F>(f), error());`
template <class T, class E>
template <class F>
    requires std::is_constructible_v<T, T&>
constexpr auto expected<T, E>::or_else(F&& f) & {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<G, expected<T, typename G::error_type>>,
                  "or_else: F must return expected<T, X> for some X");
    if (has_val_)
        return G(std::in_place, val_);
    return std::invoke(std::forward<F>(f), unex_.error());
}

//! \group monadic-or-else-rval
//! \constraints `is_constructible_v<T, decltype(std::move(val))>` is
//! `true`.
//! \mandates `G` is `expected<T, X>` for some type `X`.
//! `may-keep-from-rvalue<E, lends-error<G>>` is `true`.
//! \effects Equivalent to: `if (has_value()) return G(in_place,
//! std::move(val)); else return invoke(std::forward<F>(f),
//! std::move(unex).error());`
template <class T, class E>
template <class F>
    requires std::is_constructible_v<T, T&&>
constexpr auto expected<T, E>::or_else(F&& f) && {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::lends_error<G>>,
                  "or_else: on an rvalue expected whose error neither is a reference nor lends, F may not return an "
                  "expected whose error is lent; call or_else on an lvalue");
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<G, expected<T, typename G::error_type>>,
                  "or_else: F must return expected<T, X> for some X");
    if (has_val_)
        return G(std::in_place, std::move(val_));
    return std::invoke(std::forward<F>(f), std::move(unex_).error());
}

//! \also monadic-or-else-lval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<T, const T&>
constexpr auto expected<T, E>::or_else(F&& f) const& {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<G, expected<T, typename G::error_type>>,
                  "or_else: F must return expected<T, X> for some X");
    if (has_val_)
        return G(std::in_place, val_);
    return std::invoke(std::forward<F>(f), unex_.error());
}

//! \also monadic-or-else-rval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<T, const T&&>
constexpr auto expected<T, E>::or_else(F&& f) const&& {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::lends_error<G>>,
                  "or_else: on an rvalue expected whose error neither is a reference nor lends, F may not return an "
                  "expected whose error is lent; call or_else on an lvalue");
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<G, expected<T, typename G::error_type>>,
                  "or_else: F must return expected<T, X> for some X");
    if (has_val_)
        return G(std::in_place, std::move(val_));
    return std::invoke(std::forward<F>(f), std::move(unex_).error());
}

//! \group monadic-transform-lval
//! Let `U` be `remove_cv_t<invoke_result_t<F, decltype((val))>>`.
//! \constraints `is_constructible_v<E, decltype(error())>` is `true`.
//! \mandates `U` is a valid value type for `expected`. If `is_void_v<U>` is
//! `false`, the declaration `U u(invoke(std::forward<F>(f), val));` is
//! well-formed.
//! \effects If `has_value()` is `false`, returns `expected<U, E>(unexpect,
//! error())`. Otherwise, if `is_void_v<U>` is `false`, returns an `expected<U,
//! E>` object whose `has_val` member is `true` and `val` member is
//! direct-non-list-initialized with `invoke(std::forward<F>(f), val)`; if `U`
//! is an lvalue reference type, `val` instead points to the object to which
//! the result of that invocation refers. Otherwise, evaluates
//! `invoke(std::forward<F>(f), val)` and then returns `expected<U, E>()`.
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, E&>
constexpr auto expected<T, E>::transform(F&& f) & {
    using U = std::remove_cv_t<std::invoke_result_t<F, decltype((val_))>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f), val_);
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, unex_.error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f), val_));
        return expected<U, E>(unexpect, unex_.error());
    }
}

//! \group monadic-transform-rval
//! Let `U` be `remove_cv_t<invoke_result_t<F, decltype(std::move(val))>>`.
//! \constraints `is_constructible_v<E, decltype(std::move(unex).error())>` is
//! `true`.
//! \mandates `U` is a valid value type for `expected`. If `is_void_v<U>` is
//! `false`, the declaration `U u(invoke(std::forward<F>(f), std::move(val)));`
//! is well-formed.
//! `may-keep-from-rvalue<T, keeps-loan<U>>` is `true`.
//! \effects If `has_value()` is `false`, returns `expected<U, E>(unexpect,
//! std::move(unex).error())`. Otherwise, if `is_void_v<U>` is `false`, returns
//! an `expected<U, E>` object whose `has_val` member is `true` and `val`
//! member is direct-non-list-initialized with `invoke(std::forward<F>(f),
//! std::move(val))`; if `U` is an lvalue reference type, `val` instead points
//! to the object to which the result of that invocation refers. Otherwise,
//! evaluates `invoke(std::forward<F>(f), std::move(val))` and then returns
//! `expected<U, E>()`.
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, E&&>
constexpr auto expected<T, E>::transform(F&& f) && {
    using U = std::remove_cv_t<std::invoke_result_t<F, decltype(std::move(val_))>>;
    static_assert(detail::may_keep_from_rvalue<T, detail::keeps_loan<U>>,
                  "transform: on an rvalue expected whose value neither is a reference nor lends, F may not return a "
                  "reference or a type that lends; call transform on an lvalue");
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f), std::move(val_));
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, std::move(unex_).error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f), std::move(val_)));
        return expected<U, E>(unexpect, std::move(unex_).error());
    }
}

//! \also monadic-transform-lval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, const E&>
constexpr auto expected<T, E>::transform(F&& f) const& {
    using U = std::remove_cv_t<std::invoke_result_t<F, decltype((val_))>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f), val_);
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, unex_.error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f), val_));
        return expected<U, E>(unexpect, unex_.error());
    }
}

//! \also monadic-transform-rval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, const E&&>
constexpr auto expected<T, E>::transform(F&& f) const&& {
    using U = std::remove_cv_t<std::invoke_result_t<F, decltype(std::move(val_))>>;
    static_assert(detail::may_keep_from_rvalue<T, detail::keeps_loan<U>>,
                  "transform: on an rvalue expected whose value neither is a reference nor lends, F may not return a "
                  "reference or a type that lends; call transform on an lvalue");
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f), std::move(val_));
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, std::move(unex_).error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f), std::move(val_)));
        return expected<U, E>(unexpect, std::move(unex_).error());
    }
}

//! \group monadic-transform-error-lval
//! \constraints `is_constructible_v<T, decltype((val))>` is `true`.
//! \effects Equivalent to: `if (has_value()) return expected<T,
//! G>(in_place, val); else return expected<T, G>(unexpect,
//! invoke(std::forward<F>(f), error()));`
template <class T, class E>
template <class F>
    requires std::is_constructible_v<T, T&>
constexpr auto expected<T, E>::transform_error(F&& f) & {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<T, G>(std::in_place, val_);
    return expected<T, G>(unexpect, std::invoke(std::forward<F>(f), unex_.error()));
}

//! \group monadic-transform-error-rval
//! \constraints `is_constructible_v<T, decltype(std::move(val))>` is
//! `true`.
//! \effects Equivalent to: `if (has_value()) return expected<T,
//! G>(in_place, std::move(val)); else return expected<T, G>(unexpect,
//! invoke(std::forward<F>(f), std::move(unex).error()));`
template <class T, class E>
template <class F>
    requires std::is_constructible_v<T, T&&>
constexpr auto expected<T, E>::transform_error(F&& f) && {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::keeps_loan<G>>,
                  "transform_error: on an rvalue expected whose error neither is a reference nor lends, F may not "
                  "return a reference or a type that lends; call transform_error on an lvalue");
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<T, G>(std::in_place, std::move(val_));
    return expected<T, G>(unexpect, std::invoke(std::forward<F>(f), std::move(unex_).error()));
}

//! \also monadic-transform-error-lval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<T, const T&>
constexpr auto expected<T, E>::transform_error(F&& f) const& {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<T, G>(std::in_place, val_);
    return expected<T, G>(unexpect, std::invoke(std::forward<F>(f), unex_.error()));
}

//! \also monadic-transform-error-rval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<T, const T&&>
constexpr auto expected<T, E>::transform_error(F&& f) const&& {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::keeps_loan<G>>,
                  "transform_error: on an rvalue expected whose error neither is a reference nor lends, F may not "
                  "return a reference or a type that lends; call transform_error on an lvalue");
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<T, G>(std::in_place, std::move(val_));
    return expected<T, G>(unexpect, std::invoke(std::forward<F>(f), std::move(unex_).error()));
}

// \rSec3[expected.object.eq]{Equality operators}

// =============================================================================
// [expected.void] Partial specialization for void value type
// =============================================================================

// \rSec2[expected.void]{Partial specialization of `expected` for `void` types}
// \rSec3[expected.void.general]{General}
//! \at expected.void.general
//! Any object of type `expected<T, E>` either represents a value of type `T`,
//! or contains a value of type `E` nested within\iref{intro.object} it. Member
//! `has_val` indicates whether the `expected<T, E>` object represents a value
//! of type `T`.
//!
//! When `has_value()` is `false`, the error is `unex.error()`. The error is
//! held in an `error-holder<E>`\iref{expected.holder}, and not as an `E`, so
//! that `E` may be an lvalue reference type: an `E&` cannot be a union member,
//! whereas `error-holder<E&>` holds a pointer to an external object.
//!
//! A program that instantiates the definition of the template `expected<T, E>`
//! with a type for the `E` parameter that is not a valid template argument for
//! `unexpected` is ill-formed.
//! \covers mandates !is_rvalue_reference_v<E>
//! \covers mandates !is_void_v<remove_reference_t<E>>
//! \covers mandates !is_array_v<remove_reference_t<E>>
//! \covers mandates is_object_v<remove_reference_t<E>>
//! \covers mandates is_reference_v<E> || is_same_v<remove_cv_t<E>, E>
//! \covers mandates !is-unexpected-specialization<remove_cv_t<remove_reference_t<E>>>::value
//!
//! If `E` is not an lvalue reference type, `E` shall meet the requirements of
//! \oldconcept{Destructible} (\tref{cpp17.destructible}).
template <class E>
class expected<void, E> {
    static_assert(!std::is_rvalue_reference_v<E>, "E must not be an rvalue reference");
    static_assert(!std::is_void_v<std::remove_reference_t<E>>, "E must not be void");
    static_assert(!std::is_array_v<std::remove_reference_t<E>>, "E must not be an array type");
    static_assert(std::is_object_v<std::remove_reference_t<E>>, "E must be an object type");
    static_assert(std::is_reference_v<E> || std::is_same_v<std::remove_cv_t<E>, E>, "E must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<std::remove_reference_t<E>>>::value,
                  "E must not be an unexpected<X> specialization");

  private:
    //! \expos
    using error_value_type = std::remove_cv_t<std::remove_reference_t<E>>;

  public:
    using value_type      = void;
    using error_type      = E;
    using unexpected_type = unexpected<E>;

    template <class U>
    using rebind = expected<U, error_type>;

    // \ref{expected.void.cons}, constructors

    constexpr expected() noexcept;

    // Unconstrained trivial-path candidate: see the primary template's copy
    // constructor for why (the sole declaration when E is not copy
    // constructible at all; subsumed by the non-trivial path otherwise).
    //! \merge
    constexpr expected(const expected&) = default;

    constexpr expected(const expected& rhs) noexcept(std::is_nothrow_copy_constructible_v<E>)
        requires(std::is_copy_constructible_v<E> && !std::is_trivially_copy_constructible_v<E>);

    // Unconstrained; no explicit noexcept — see the primary template's move
    // constructor for why.
    //! \merge
    constexpr expected(expected&&) = default;

    constexpr expected(expected&& rhs) noexcept(std::is_nothrow_move_constructible_v<E>)
        requires(std::is_move_constructible_v<E> && !std::is_trivially_move_constructible_v<E>);

    // Converting constructor from expected<U, G> where is_void_v<U>. Excludes U,G exactly
    // matching this class's own void,E (the real copy/move constructors already handle that
    // case) — instantiating this template for the self-referential case would otherwise probe
    // unexpected<E>'s constructibility from this very class, which some standard library
    // implementations of reference_constructs_from_temporary_v resolve as a circular constraint.
    template <class U, class G>
        requires(std::is_void_v<U> && !std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, const G&> && !std::is_constructible_v<unexpected<E>, expected<U, G>&> &&
                 !std::is_constructible_v<unexpected<E>, expected<U, G>&&> &&
                 !std::is_constructible_v<unexpected<E>, const expected<U, G>&> &&
                 !std::is_constructible_v<unexpected<E>, const expected<U, G>&&>)
    constexpr explicit(!std::is_convertible_v<const G&, E>) expected(const expected<U, G>& rhs);

    template <class U, class G>
        requires(std::is_void_v<U> && !std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, G> && !std::is_constructible_v<unexpected<E>, expected<U, G>&> &&
                 !std::is_constructible_v<unexpected<E>, expected<U, G>&&> &&
                 !std::is_constructible_v<unexpected<E>, const expected<U, G>&> &&
                 !std::is_constructible_v<unexpected<E>, const expected<U, G>&&>)
    constexpr explicit(!std::is_convertible_v<G, E>) expected(expected<U, G>&& rhs);

    // Constructor from unexpected<G> const& / && — value-E path
    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const G&, E>) expected(const unexpected<G>& e);

    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, G>)
    constexpr explicit(!std::is_convertible_v<G, E>) expected(unexpected<G>&& e);

    // Constructors from unexpected<G> for a reference E, one for each value category of the
    // source. E binds to what the source's error() yields. An unexpected<G> that owns its G
    // lends it as an lvalue and not as an rvalue; one that holds a reference lends it either way.
    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
                 !detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr explicit(!std::is_convertible_v<G&, E>) expected(unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G&> && !detail::reference_constructs_from_temporary_v<E, G&>))
    constexpr expected(unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
                 !detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const G&, E>) expected(const unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> && !(std::is_constructible_v<E, const G&> &&
                                             !detail::reference_constructs_from_temporary_v<E, const G&>))
    constexpr expected(const unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
                 !detail::reference_constructs_from_temporary_v<E, G>)
    constexpr explicit(!std::is_convertible_v<G, E>) expected(unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G> && !detail::reference_constructs_from_temporary_v<E, G>))
    constexpr expected(unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
                 !detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr explicit(!std::is_convertible_v<const G, E>) expected(const unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, const G> && !detail::reference_constructs_from_temporary_v<E, const G>))
    constexpr expected(const unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    // In-place constructor for value (no args, just marks has-value)
    constexpr explicit expected(std::in_place_t) noexcept;

    // In-place constructor for error
    template <class... Args>
        requires(std::is_constructible_v<E, Args...> && !detail::unexpect_dangles_v<E, Args...>)
    constexpr explicit expected(unexpect_t, Args&&... args);

    // Deleted: single argument would bind E& to a temporary — dangling prevention
    //! \group void-unexpect-ctor-deleted
    //! \remarks When `E` is a reference type, an overload with the same
    //! parameter types is defined as deleted if the single argument would
    //! bind `E&` to a temporary, or if it is otherwise not usable to
    //! construct `E`.
    template <class... Args>
        requires(detail::unexpect_dangles_v<E, Args...>)
    constexpr expected(unexpect_t, Args&&...) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: unexpect argument would bind a temporary that dangles; pass an lvalue reference");

    // Deleted catch-all: reference E, argument neither constructible nor a dangling case
    // (e.g. binding a non-const E& from a const lvalue).
    //! \also void-unexpect-ctor-deleted
    template <class... Args>
        requires(std::is_reference_v<E> && !std::is_constructible_v<E, Args...> &&
                 !detail::unexpect_dangles_v<E, Args...>)
    constexpr expected(unexpect_t, Args&&...) =
        BEMAN_EXPECTED_DELETE_MSG("expected<void,E&>: no viable conversion from the given argument(s) to E&");

    // In-place constructor for error with initializer_list
    template <class U, class... Args>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, std::initializer_list<U>&, Args...>)
    constexpr explicit expected(unexpect_t, std::initializer_list<U> il, Args&&... args);

    //! \remarks An overload with the same parameter types is defined as
    //! deleted when `E` is an lvalue reference type. An initializer list
    //! cannot provide the required long-lived error referent.
    template <class U, class... Args>
        requires std::is_reference_v<E>
    constexpr expected(unexpect_t, std::initializer_list<U>, Args&&...) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: initializer-list error construction cannot bind a reference; pass an lvalue reference");

    // Converting constructors from expected<U, G>, one for each value category of the
    // source. A lent alternative binds to what the source's accessor yields; an owned one is
    // initialized from it. Each has a deleted twin for the source whose alternative would be
    // a temporary.
    template <class U, class G>
        requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, G&> && !detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr explicit(!std::is_convertible_v<G&, E>)
        expected(expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<E, G&>);

    //! \merge
    template <class U, class G>
        requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, G&> && detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr expected(expected<U, G>&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<void,E&>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, const G&> && !detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const G&, E>)
        expected(const expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<E, const G&>);

    //! \merge
    template <class U, class G>
        requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, const G&> && detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr expected(const expected<U, G>&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<void,E&>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, G> && !detail::reference_constructs_from_temporary_v<E, G>)
    constexpr explicit(!std::is_convertible_v<G, E>)
        expected(expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<E, G>);

    //! \merge
    template <class U, class G>
        requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, G> && detail::reference_constructs_from_temporary_v<E, G>)
    constexpr expected(expected<U, G>&&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<void,E&>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, const G> && !detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr explicit(!std::is_convertible_v<const G, E>)
        expected(const expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<E, const G>);

    //! \merge
    template <class U, class G>
        requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
                 std::is_constructible_v<E, const G> && detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr expected(const expected<U, G>&&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<void,E&>: the source's value or error would be a temporary that dangles");

    // \ref{expected.void.dtor}, destructor

    //! \merge
    constexpr ~expected()
        requires std::is_trivially_destructible_v<E>
    = default;

    constexpr ~expected()
        requires(!std::is_trivially_destructible_v<E>);

    // \ref{expected.void.assign}, assignment

    // Copy assignment (trivial path)
    //! \merge
    constexpr expected& operator=(const expected&)
        requires(std::is_trivially_copy_constructible_v<E> &&
                 (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                 std::is_trivially_destructible_v<E>)
    = default;

    // Copy assignment (non-trivial path)
    constexpr expected& operator=(const expected& rhs) noexcept(std::is_reference_v<E> ||
                                                                (std::is_nothrow_copy_constructible_v<E> &&
                                                                 std::is_nothrow_copy_assignable_v<E>))
        requires((std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)) &&
                 !(std::is_trivially_copy_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>));

    //! \omit
    constexpr expected& operator=(const expected&)
        requires(!(std::is_trivially_copy_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>) &&
                 !(std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)))
    = delete;

    // Move assignment (trivial path)
    //! \merge
    constexpr expected& operator=(expected&&) noexcept
        requires(std::is_trivially_move_constructible_v<E> &&
                 (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
                 std::is_trivially_destructible_v<E>)
    = default;

    // Move assignment (non-trivial path)
    constexpr expected& operator=(expected&& rhs) noexcept(std::is_reference_v<E> ||
                                                           (std::is_nothrow_move_constructible_v<E> &&
                                                            std::is_nothrow_move_assignable_v<E>))
        requires((std::is_reference_v<E> || (std::is_move_constructible_v<E> && std::is_move_assignable_v<E>)) &&
                 !(std::is_trivially_move_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>));

    // Assignment from unexpected<G> — value-E path.
    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&> && std::is_assignable_v<E&, const G&>)
    constexpr expected& operator=(const unexpected<G>& e);

    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, G> && std::is_assignable_v<E&, G>)
    constexpr expected& operator=(unexpected<G>&& e);

    // Rebinding assignment from unexpected<G> for a reference E, one for each value category of the
    // source. E binds to what the source's error() yields. An unexpected<G> that owns its G
    // lends it as an lvalue and not as an rvalue; one that holds a reference lends it either way.
    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
                 !detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr expected& operator=(unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G&> && !detail::reference_constructs_from_temporary_v<E, G&>))
    constexpr expected& operator=(unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
                 !detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr expected& operator=(const unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> && !(std::is_constructible_v<E, const G&> &&
                                             !detail::reference_constructs_from_temporary_v<E, const G&>))
    constexpr expected& operator=(const unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
                 !detail::reference_constructs_from_temporary_v<E, G>)
    constexpr expected& operator=(unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G> && !detail::reference_constructs_from_temporary_v<E, G>))
    constexpr expected& operator=(unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
                 !detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr expected& operator=(const unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, const G> && !detail::reference_constructs_from_temporary_v<E, const G>))
    constexpr expected& operator=(const unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<void,E&>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    constexpr void emplace() noexcept;

    // \ref{expected.void.swap}, swap

    constexpr void swap(expected& rhs) noexcept(std::is_nothrow_move_constructible_v<E> &&
                                                (std::is_reference_v<E> || std::is_nothrow_swappable_v<E>))
        requires((std::is_reference_v<E> || std::is_swappable_v<E>) && std::is_move_constructible_v<E>);

    //! \effects Equivalent to `x.swap(y)`.
    friend constexpr void swap(expected& x, expected& y) noexcept(noexcept(x.swap(y)))
        requires((std::is_reference_v<E> || std::is_swappable_v<E>) && std::is_move_constructible_v<E>)
    {
        x.swap(y);
    }

    // \ref{expected.void.obs}, observers

    constexpr explicit operator bool() const noexcept;
    constexpr bool     has_value() const noexcept;

    constexpr void operator*() const noexcept;

    constexpr void value() const&;
    constexpr void value() &&;

    // error() — shallow const for reference E: always returns E& regardless of const on expected
    constexpr const E&  error() const& noexcept;
    constexpr E&        error() & noexcept;
    constexpr const E&& error() const&& noexcept;
    constexpr E&&       error() && noexcept;

    template <class G = error_value_type>
        requires(std::is_copy_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
                 std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
    constexpr error_value_type error_or(G&& def) const&;

    template <class G = error_value_type>
        requires(std::is_move_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
                 std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
    constexpr error_value_type error_or(G&& def) &&;

    // Deleted: value_or is not available for void expected. Gated to reference E only so that,
    // for value E, no value_or overload is declared at all (there is nothing to delete against).
    //! \remarks `expected<void, E>` has no `value_or` member: there is no
    //! value to fall back from. This overload exists only to give a clear
    //! diagnostic when `E` is a reference type, and is defined as deleted.
    template <class U>
        requires std::is_reference_v<E>
    constexpr void value_or(U&&) const =
        BEMAN_EXPECTED_DELETE_MSG("expected<void,E>: value_or is not defined for void value_type; there is no "
                                  "value to fall back from — use has_value()/error()");

    // \ref{expected.void.monadic}, monadic operations

    template <class F>
        requires std::is_constructible_v<E, E&>
    constexpr auto and_then(F&& f) &;
    template <class F>
        requires std::is_constructible_v<E, E&&>
    constexpr auto and_then(F&& f) &&;
    template <class F>
        requires std::is_constructible_v<E, const E&>
    constexpr auto and_then(F&& f) const&;
    template <class F>
        requires std::is_constructible_v<E, const E&&>
    constexpr auto and_then(F&& f) const&&;

    template <class F>
    constexpr auto or_else(F&& f) &;
    template <class F>
    constexpr auto or_else(F&& f) &&;
    template <class F>
    constexpr auto or_else(F&& f) const&;
    template <class F>
    constexpr auto or_else(F&& f) const&&;

    template <class F>
        requires std::is_constructible_v<E, E&>
    constexpr auto transform(F&& f) &;
    template <class F>
        requires std::is_constructible_v<E, E&&>
    constexpr auto transform(F&& f) &&;
    template <class F>
        requires std::is_constructible_v<E, const E&>
    constexpr auto transform(F&& f) const&;
    template <class F>
        requires std::is_constructible_v<E, const E&&>
    constexpr auto transform(F&& f) const&&;

    template <class F>
    constexpr auto transform_error(F&& f) &;
    template <class F>
    constexpr auto transform_error(F&& f) &&;
    template <class F>
    constexpr auto transform_error(F&& f) const&;
    template <class F>
    constexpr auto transform_error(F&& f) const&&;

    // \ref{expected.void.eq}, equality operators

    //! \constraints-in-decl
    //! \constraints The expression `x.error() == y.error()` is well-formed and
    //! its result is convertible to `bool`.
    //! \returns If `x.has_value() != y.has_value()`, `false`; otherwise, if
    //! `x.has_value()` is `true`, `true`; otherwise `x.error() ==
    //! y.error()`.
    template <class T2, class E2>
        requires std::is_void_v<T2> && requires(const expected& x, const expected<T2, E2>& y) {
            { x.error() == y.error() } -> std::convertible_to<bool>;
        }
    friend constexpr bool operator==(const expected& x, const expected<T2, E2>& y) {
        if (x.has_value() != y.has_value())
            return false;
        if (x.has_value())
            return true;
        return x.error() == y.error();
    }

    //! \constraints The expression `x.error() == e.error()` is well-formed and
    //! its result is convertible to `bool`.
    //! \returns `!x.has_value() && static_cast<bool>(x.error() ==
    //! e.error())`.
    template <class E2>
        requires requires(const expected& x, const unexpected<E2>& e) {
            { x.error() == e.error() } -> std::convertible_to<bool>;
        }
    friend constexpr bool operator==(const expected& x, const unexpected<E2>& e) {
        return !x.has_value() && static_cast<bool>(x.error() == e.error());
    }

  private:
    //! \expos(has_val)
    bool has_val_;
    union {
        // `void_` is the value state's active union member. It is not
        // exposition-only: the draft's union holds `unex` alone, and specgen
        // drops an unmarked alternative from the synopsis.
        //
        // It is here for gcc. Under -fsanitize=address the use-after-scope
        // markers stop gcc forwarding a just-stored `has_val_` to the load
        // that guards a later read of `unex_`, so a value-state object whose
        // union was never written gets that read reported as
        // -Wmaybe-uninitialized. Initializing `void_` in every constructor
        // that can end in the value state fixes it: the front end folds the
        // constructor to an aggregate, and because an empty member does not
        // fill the union, the gimplifier zero-clears the whole object before
        // storing the fields, which leaves nothing unwritten. libstdc++'s
        // expected<void, E> carries the same member for the same reason.
        struct {
        } void_;
        //! \expos
        detail::error_holder<E> unex_;
    };
};

// =============================================================================
// \rSec3[expected.void.cons]{Constructors}

//! \ensures `has_value()` is `true`.
template <class E>
constexpr expected<void, E>::expected() noexcept : has_val_(true), void_() {}

//! \ensures `has_value()` is `true`.
template <class E>
constexpr expected<void, E>::expected(std::in_place_t) noexcept : has_val_(true), void_() {}

//! \omit noexcept
//! \constraints
//! \effects If `rhs.has_value()` is `false`, direct-non-list-initializes
//! `unex` with `rhs.error()`.
//! \ensures `rhs.has_value() == this->has_value()`.
//! \throws Any exception thrown by the initialization of `unex`.
//! \remarks This constructor is defined as deleted unless
//! `is_copy_constructible_v<E>` is `true` or `is_reference_v<E>` is
//! `true`. This constructor is trivial if
//! `is_trivially_copy_constructible_v<E>` is `true`.
template <class E>
constexpr expected<void, E>::expected(const expected& rhs) noexcept(std::is_nothrow_copy_constructible_v<E>)
    requires(std::is_copy_constructible_v<E> && !std::is_trivially_copy_constructible_v<E>)
    : has_val_(rhs.has_val_), void_() {
    if (!has_val_)
        std::construct_at(std::addressof(unex_), rhs.unex_);
}

//! \constraints `is_move_constructible_v<E>` is `true` or
//! `is_reference_v<E>` is `true`.
//! \effects If `rhs.has_value()` is `false`, direct-non-list-initializes
//! `unex` with `std::move(rhs.unex)`.
//! \ensures `rhs.has_value()` is unchanged; `rhs.has_value() ==
//! this->has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `unex`.
//! \remarks This constructor is trivial if
//! `is_trivially_move_constructible_v<E>` is `true`.
template <class E>
constexpr expected<void, E>::expected(expected&& rhs) noexcept(std::is_nothrow_move_constructible_v<E>)
    requires(std::is_move_constructible_v<E> && !std::is_trivially_move_constructible_v<E>)
    : has_val_(rhs.has_val_), void_() {
    if (!has_val_)
        std::construct_at(std::addressof(unex_), std::move(rhs.unex_));
}

//! \group void-cvt-copy-ctor
//! \constraints `is_void_v<U>` is `true`; and `is_constructible_v<E, const
//! G&>` is `true`; and `is_constructible_v<unexpected<E>, expected<U,
//! G>&>` is `false`; and `is_constructible_v<unexpected<E>, expected<U,
//! G>>` is `false`; and `is_constructible_v<unexpected<E>, const
//! expected<U, G>&>` is `false`; and `is_constructible_v<unexpected<E>,
//! const expected<U, G>>` is `false`.
//! \effects If `rhs.has_value()` is `false`, direct-non-list-initializes
//! `unex` with `rhs.error()`.
//! \ensures `rhs.has_value()` is unchanged; `rhs.has_value() ==
//! this->has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `unex`.
template <class E>
template <class U, class G>
    requires(std::is_void_v<U> && !std::is_reference_v<E> && !std::is_same_v<G, E> &&
             std::is_constructible_v<E, const G&> && !std::is_constructible_v<unexpected<E>, expected<U, G>&> &&
             !std::is_constructible_v<unexpected<E>, expected<U, G>&&> &&
             !std::is_constructible_v<unexpected<E>, const expected<U, G>&> &&
             !std::is_constructible_v<unexpected<E>, const expected<U, G>&&>)
constexpr expected<void, E>::expected(const expected<U, G>& rhs) : has_val_(rhs.has_value()), void_() {
    if (!has_val_)
        std::construct_at(std::addressof(unex_), rhs.error());
}

//! \also void-cvt-copy-ctor
template <class E>
template <class U, class G>
    requires(std::is_void_v<U> && !std::is_reference_v<E> && !std::is_same_v<G, E> && std::is_constructible_v<E, G> &&
             !std::is_constructible_v<unexpected<E>, expected<U, G>&> &&
             !std::is_constructible_v<unexpected<E>, expected<U, G>&&> &&
             !std::is_constructible_v<unexpected<E>, const expected<U, G>&> &&
             !std::is_constructible_v<unexpected<E>, const expected<U, G>&&>)
constexpr expected<void, E>::expected(expected<U, G>&& rhs) : has_val_(rhs.has_value()), void_() {
    if (!has_val_)
        std::construct_at(std::addressof(unex_), std::move(rhs).error());
}

//! \group void-cvt-unexpected-ctor
//! \constraints `is_constructible_v<E, const G&>` is `true`.
//! \effects Direct-non-list-initializes `unex` with `e.error()`.
//! \ensures `has_value()` is `false`.
//! \throws Any exception thrown by the initialization of `unex`.
template <class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&>)
constexpr expected<void, E>::expected(const unexpected<G>& e) : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \also void-cvt-unexpected-ctor
template <class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, G>)
constexpr expected<void, E>::expected(unexpected<G>&& e) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \seebelow explicit
//! \group void-cvt-unexpected-ctor-ref
//! Let `GF` be `G&` for the first overload, `const G&` for the
//! second, `G` for the third and `const G` for the fourth. Let `r` be
//! `e` for the first two overloads and `std::move(e)` for the other two.
//! \constraints `E` is a reference type; `is_constructible_v<E, GF>`
//! is `true`; and `reference_constructs_from_temporary_v<E, GF>` is
//! `false`.
//! \effects Initializes `unex` so that it refers to the object that
//! `static_cast<E>(r.error())` refers to.
//! \ensures `has_value()` is `false`.
//! \remarks The expression inside `explicit` is equivalent to
//! `!is_convertible_v<GF, E>`. When `E` is a reference type and the
//! other constraints are not met, each of these constructors is
//! defined as deleted.
//! \begin{note}
//! An `unexpected<G>` that owns its error lends it as an lvalue and
//! not as an rvalue. An `unexpected<G&>` lends what it refers to in
//! any value category.
//! \end{note}
template <class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
             !detail::reference_constructs_from_temporary_v<E, G&>)
constexpr expected<void, E>::expected(unexpected<G>& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \seebelow explicit
//! \also void-cvt-unexpected-ctor-ref
template <class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
             !detail::reference_constructs_from_temporary_v<E, const G&>)
constexpr expected<void, E>::expected(const unexpected<G>& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \seebelow explicit
//! \also void-cvt-unexpected-ctor-ref
template <class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
             !detail::reference_constructs_from_temporary_v<E, G>)
constexpr expected<void, E>::expected(unexpected<G>&& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \seebelow explicit
//! \also void-cvt-unexpected-ctor-ref
template <class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
             !detail::reference_constructs_from_temporary_v<E, const G>)
constexpr expected<void, E>::expected(const unexpected<G>&& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \constraints `is_constructible_v<E, Args...>` is `true`.
//! \effects Direct-non-list-initializes `unex` with
//! `std::forward<Args>(args)...`.
//! \ensures `has_value()` is `false`.
//! \throws Any exception thrown by the initialization of `unex`.
template <class E>
template <class... Args>
    requires(std::is_constructible_v<E, Args...> && !detail::unexpect_dangles_v<E, Args...>)
constexpr expected<void, E>::expected(unexpect_t, Args&&... args) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::in_place, std::forward<Args>(args)...);
}

//! \constraints `is_reference_v<E>` is `false`, and `is_constructible_v<E,
//! initializer_list<U>&, Args...>` is `true`.
//! \effects Direct-non-list-initializes `unex` with `il,
//! std::forward<Args>(args)...`.
//! \ensures `has_value()` is `false`.
//! \throws Any exception thrown by the initialization of `unex`.
//! \remarks An overload with the same parameter types is defined as
//! deleted when `E` is an lvalue reference type. An initializer list
//! cannot provide the required long-lived error referent.
template <class E>
template <class U, class... Args>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, std::initializer_list<U>&, Args...>)
constexpr expected<void, E>::expected(unexpect_t, std::initializer_list<U> il, Args&&... args) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::in_place, il, std::forward<Args>(args)...);
}

//! \seebelow explicit
//! \group void-cvt-borrow-ctor
//! Let `GF` be `G&` for the first overload, `const G&` for the
//! second, `G` for the third and `const G` for the fourth. Let `r` be
//! `rhs` for the first two overloads and `std::move(rhs)` for the other two.
//! \constraints
//! \item `E` is a reference type; and
//! \item `is_void_v<U>` is `true`; and
//! \item `is_same_v<G, E>` is `false`; and
//! \item `is_constructible_v<E, GF>` is `true`.
//! \effects If `rhs.has_value()` is `false`, initializes `unex` so that
//! it refers to the object that `static_cast<E>(r.error())` refers to.
//! \ensures `rhs.has_value()` is unchanged; `rhs.has_value() ==
//! this->has_value()` is `true`.
//! \remarks Each of these constructors is defined as deleted if
//! `reference_constructs_from_temporary_v<E, GF>` is `true`. The
//! expression inside `explicit` is equivalent to `!is_convertible_v<GF,
//! E>`.
template <class E>
template <class U, class G>
    requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> && std::is_constructible_v<E, G&> &&
             !detail::reference_constructs_from_temporary_v<E, G&>)
constexpr expected<void, E>::expected(expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<E, G&>)
    : has_val_(rhs.has_value()), void_() {
    if (!has_val_)
        std::construct_at(std::addressof(unex_), rhs.error());
}

//! \seebelow explicit
//! \also void-cvt-borrow-ctor
template <class E>
template <class U, class G>
    requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
             std::is_constructible_v<E, const G&> && !detail::reference_constructs_from_temporary_v<E, const G&>)
constexpr expected<void, E>::expected(const expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<E, const G&>)
    : has_val_(rhs.has_value()), void_() {
    if (!has_val_)
        std::construct_at(std::addressof(unex_), rhs.error());
}

//! \seebelow explicit
//! \also void-cvt-borrow-ctor
template <class E>
template <class U, class G>
    requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> && std::is_constructible_v<E, G> &&
             !detail::reference_constructs_from_temporary_v<E, G>)
constexpr expected<void, E>::expected(expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<E, G>)
    : has_val_(rhs.has_value()), void_() {
    if (!has_val_)
        std::construct_at(std::addressof(unex_), std::move(rhs).error());
}

//! \seebelow explicit
//! \also void-cvt-borrow-ctor
template <class E>
template <class U, class G>
    requires(std::is_void_v<U> && std::is_reference_v<E> && !std::is_same_v<G, E> &&
             std::is_constructible_v<E, const G> && !detail::reference_constructs_from_temporary_v<E, const G>)
constexpr expected<void, E>::expected(const expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<E, const G>)
    : has_val_(rhs.has_value()), void_() {
    if (!has_val_)
        std::construct_at(std::addressof(unex_), std::move(rhs).error());
}

// =============================================================================
// \rSec3[expected.void.dtor]{Destructor}

//! \effects If `has_value()` is `false`, destroys `unex`.
//! \remarks If `is_trivially_destructible_v<E>` is `true`, then this
//! destructor is a trivial destructor.
template <class E>
constexpr expected<void, E>::~expected()
    requires(!std::is_trivially_destructible_v<E>)
{
    if (!has_val_)
        std::destroy_at(std::addressof(unex_));
}

// =============================================================================
// \rSec3[expected.void.assign]{Assignment}

//! \omit noexcept
//! \constraints
//! \effects If `this->has_value() && rhs.has_value()`, no effects.
//! Otherwise, if `this->has_value()`, equivalent to:
//! `construct_at(addressof(unex), rhs.unex); has_val = false;`
//! Otherwise, if `rhs.has_value()`, destroys `unex` and sets `has_val` to
//! `true`. Otherwise, equivalent to `unex = rhs.unex`.
//! \returns `*this`.
//! \remarks This operator is defined as deleted unless
//! `is_copy_assignable_v<E>` is `true` or `is_reference_v<E>` is `true`
//! and `is_copy_constructible_v<E>` is `true` or `is_reference_v<E>` is
//! `true`. This operator is trivial if
//! `is_trivially_copy_constructible_v<E>`,
//! `is_reference_v<E> || is_trivially_copy_assignable_v<E>`, and
//! `is_trivially_destructible_v<E>` are all `true`.
template <class E>
constexpr expected<void, E>& expected<void, E>::operator=(const expected& rhs) noexcept(
    std::is_reference_v<E> || (std::is_nothrow_copy_constructible_v<E> && std::is_nothrow_copy_assignable_v<E>))
    requires((std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)) &&
             !(std::is_trivially_copy_constructible_v<E> &&
               (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
               std::is_trivially_destructible_v<E>))
{
    if (has_val_ && rhs.has_val_) {
        // both value: no-op
    } else if (!has_val_ && !rhs.has_val_) {
        unex_ = rhs.unex_;
    } else if (has_val_) {
        std::construct_at(std::addressof(unex_), rhs.unex_);
        has_val_ = false;
    } else {
        std::destroy_at(std::addressof(unex_));
        has_val_ = true;
    }
    return *this;
}

//! \seebelow noexcept
//! \constraints
//! \item `is_move_constructible_v<E>` is `true` or `is_reference_v<E>` is
//! `true` and
//! \item `is_move_assignable_v<E>` is `true` or `is_reference_v<E>` is
//! `true`.
//! \effects If `this->has_value() && rhs.has_value()`, no effects.
//! Otherwise, if `this->has_value()`, equivalent to:
//! `construct_at(addressof(unex), std::move(rhs.unex)); has_val = false;`
//! Otherwise, if `rhs.has_value()`, destroys `unex` and sets `has_val` to
//! `true`. Otherwise, equivalent to `unex = std::move(rhs.unex)`.
//! \returns `*this`.
//! \remarks The exception specification is equivalent to
//! `is_reference_v<E> || (is_nothrow_move_constructible_v<E> &&
//! is_nothrow_move_assignable_v<E>)`. This operator is trivial if
//! `is_trivially_move_constructible_v<E>`,
//! `is_reference_v<E> || is_trivially_move_assignable_v<E>`, and
//! `is_trivially_destructible_v<E>` are all `true`.
template <class E>
constexpr expected<void, E>& expected<void, E>::operator=(expected&& rhs) noexcept(
    std::is_reference_v<E> || (std::is_nothrow_move_constructible_v<E> && std::is_nothrow_move_assignable_v<E>))
    requires((std::is_reference_v<E> || (std::is_move_constructible_v<E> && std::is_move_assignable_v<E>)) &&
             !(std::is_trivially_move_constructible_v<E> &&
               (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
               std::is_trivially_destructible_v<E>))
{
    if (has_val_ && rhs.has_val_) {
        // both value: no-op
    } else if (!has_val_ && !rhs.has_val_) {
        unex_ = std::move(rhs.unex_);
    } else if (has_val_) {
        std::construct_at(std::addressof(unex_), std::move(rhs.unex_));
        has_val_ = false;
    } else {
        std::destroy_at(std::addressof(unex_));
        has_val_ = true;
    }
    return *this;
}

//! \group void-cvt-unexpected-assign
//! \constraints `is_constructible_v<E, const G&>` is `true` and
//! `is_assignable_v<E&, const G&>` is `true`.
//! \effects If `has_value()` is `true`, equivalent to:
//! `construct_at(addressof(unex), e.error()); has_val = false;`
//! Otherwise, equivalent to: `unex.error() = e.error();`
//! \returns `*this`.
template <class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&> && std::is_assignable_v<E&, const G&>)
constexpr expected<void, E>& expected<void, E>::operator=(const unexpected<G>& e) {
    if (!has_val_) {
        unex_.error() = e.error();
    } else {
        std::construct_at(std::addressof(unex_), e.error());
        has_val_ = false;
    }
    return *this;
}

//! \also void-cvt-unexpected-assign
template <class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, G> && std::is_assignable_v<E&, G>)
constexpr expected<void, E>& expected<void, E>::operator=(unexpected<G>&& e) {
    if (!has_val_) {
        unex_.error() = std::move(e).error();
    } else {
        std::construct_at(std::addressof(unex_), std::move(e).error());
        has_val_ = false;
    }
    return *this;
}

//! \group void-cvt-unexpected-assign-ref
//! Let `GF` be `G&` for the first overload, `const G&` for the
//! second, `G` for the third and `const G` for the fourth. Let `r` be
//! `e` for the first two overloads and `std::move(e)` for the other two.
//! \constraints `E` is a reference type; `is_constructible_v<E, GF>`
//! is `true`; and `reference_constructs_from_temporary_v<E, GF>` is
//! `false`.
//! \effects Makes `unex` refer to the object that
//! `static_cast<E>(r.error())` refers to. The object `unex`
//! previously referred to, if any, is not accessed.
//! \ensures `has_value()` is `false`.
//! \returns `*this`.
//! \remarks When `E` is a reference type and the other constraints are
//! not met, each of these operators is defined as deleted.
template <class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
             !detail::reference_constructs_from_temporary_v<E, G&>)
constexpr expected<void, E>& expected<void, E>::operator=(unexpected<G>& e) noexcept {
    std::construct_at(std::addressof(unex_), e.error());
    has_val_ = false;
    return *this;
}

//! \also void-cvt-unexpected-assign-ref
template <class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
             !detail::reference_constructs_from_temporary_v<E, const G&>)
constexpr expected<void, E>& expected<void, E>::operator=(const unexpected<G>& e) noexcept {
    std::construct_at(std::addressof(unex_), e.error());
    has_val_ = false;
    return *this;
}

//! \also void-cvt-unexpected-assign-ref
template <class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
             !detail::reference_constructs_from_temporary_v<E, G>)
constexpr expected<void, E>& expected<void, E>::operator=(unexpected<G>&& e) noexcept {
    std::construct_at(std::addressof(unex_), std::move(e).error());
    has_val_ = false;
    return *this;
}

//! \also void-cvt-unexpected-assign-ref
template <class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
             !detail::reference_constructs_from_temporary_v<E, const G>)
constexpr expected<void, E>& expected<void, E>::operator=(const unexpected<G>&& e) noexcept {
    std::construct_at(std::addressof(unex_), std::move(e).error());
    has_val_ = false;
    return *this;
}

//! \effects If `has_value()` is `false`, destroys `unex` and sets
//! `has_val` to `true`.
template <class E>
constexpr void expected<void, E>::emplace() noexcept {
    if (!has_val_) {
        std::destroy_at(std::addressof(unex_));
        has_val_ = true;
    }
}

// =============================================================================
// \rSec3[expected.void.swap]{Swap}

//! \seebelow noexcept
//! \effects If `this->has_value()` and `rhs.has_value()`, no effects. If
//! neither `*this` nor `rhs` contains a value, equivalent to `using
//! std::swap; swap(unex, rhs.unex);`. If `rhs.has_value()` is `false`
//! and `this->has_value()` is `true`, initializes `rhs.unex` from
//! `std::move(unex)`, destroys `unex`, and leaves `has_value()` `false`
//! and `rhs.has_value()` `true`. If `rhs.has_value()` is `true` and
//! `this->has_value()` is `false`, equivalent to `rhs.swap(*this)`.
//! \throws Any exception thrown by the expressions in the
//! \Fundescx{Effects}.
//! \remarks The exception specification is equivalent to
//! `is_nothrow_move_constructible_v<E> && (is_reference_v<E> ||
//! is_nothrow_swappable_v<E>)`.
template <class E>
constexpr void expected<void, E>::swap(expected& rhs) noexcept(std::is_nothrow_move_constructible_v<E> &&
                                                               (std::is_reference_v<E> ||
                                                                std::is_nothrow_swappable_v<E>))
    requires((std::is_reference_v<E> || std::is_swappable_v<E>) && std::is_move_constructible_v<E>)
{
    if (has_val_ && rhs.has_val_) {
        // both value: no-op
    } else if (!has_val_ && !rhs.has_val_) {
        using std::swap;
        swap(unex_, rhs.unex_);
    } else if (has_val_) {
        std::construct_at(std::addressof(unex_), std::move(rhs.unex_));
        std::destroy_at(std::addressof(rhs.unex_));
        has_val_     = false;
        rhs.has_val_ = true;
    } else {
        rhs.swap(*this);
    }
}

// =============================================================================
// \rSec3[expected.void.obs]{Observers}

//! \group void-obs-bool
//! \returns `has_val`.
template <class E>
constexpr expected<void, E>::operator bool() const noexcept {
    return has_val_;
}

//! \also void-obs-bool
template <class E>
constexpr bool expected<void, E>::has_value() const noexcept {
    return has_val_;
}

//! \hardexpects `has_value()` is `true`.
template <class E>
constexpr void expected<void, E>::operator*() const noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
}

//! \freestanding-deleted
//! \mandates `is_copy_constructible_v<error_value_type>` is `true`.
//! \throws `bad_expected_access(error())` if `has_value()` is `false`.
template <class E>
constexpr void expected<void, E>::value() const& {
    static_assert(std::is_copy_constructible_v<error_value_type>, "value() requires E to be copy constructible");
    if (!has_val_)
        throw bad_expected_access<error_value_type>(unex_.error());
}

//! \freestanding-deleted
//! \mandates `is_copy_constructible_v<error_value_type>` is `true` and
//! `is_move_constructible_v<error_value_type>` is `true`.
//! \throws `bad_expected_access(std::move(unex).error())` if `has_value()` is
//! `false`.
template <class E>
constexpr void expected<void, E>::value() && {
    static_assert(std::is_copy_constructible_v<error_value_type> && std::is_move_constructible_v<error_value_type>,
                  "value() && requires E to be copy and move constructible");
    if (!has_val_)
        throw bad_expected_access<error_value_type>(std::move(unex_).error());
}

//! \group void-obs-error-lval
//! \hardexpects `has_value()` is `false`.
//! \returns `unex.error()`.
template <class E>
constexpr const E& expected<void, E>::error() const& noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return unex_.error();
}

//! \also void-obs-error-lval
template <class E>
constexpr E& expected<void, E>::error() & noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return unex_.error();
}

//! \group void-obs-error-rval
//! \hardexpects `has_value()` is `false`.
//! \returns `std::move(unex).error()`.
template <class E>
constexpr const E&& expected<void, E>::error() const&& noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::move(unex_).error();
}

//! \also void-obs-error-rval
template <class E>
constexpr E&& expected<void, E>::error() && noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::move(unex_).error();
}

//! \mandates `is_copy_constructible_v<error_value_type>` is `true` and
//! `is_convertible_v<G, error_value_type>` is `true`.
//! \returns `std::forward<G>(def)` if `has_value()` is `true`, `error()`
//! otherwise.
template <class E>
template <class G>
    requires(std::is_copy_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
             std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
constexpr typename expected<void, E>::error_value_type expected<void, E>::error_or(G&& def) const& {
    static_assert(detail::may_return_fallback<error_value_type, G>,
                  "error_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    if (!has_val_)
        return unex_.error();
    return static_cast<error_value_type>(std::forward<G>(def));
}

//! \mandates `is_move_constructible_v<error_value_type>` is `true` and
//! `is_convertible_v<G, error_value_type>` is `true`.
//! \returns `std::forward<G>(def)` if `has_value()` is `true`,
//! `std::move(unex).error()` otherwise.
template <class E>
template <class G>
    requires(std::is_move_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
             std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
constexpr typename expected<void, E>::error_value_type expected<void, E>::error_or(G&& def) && {
    static_assert(detail::may_return_fallback<error_value_type, G>,
                  "error_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    if (!has_val_)
        return std::move(unex_).error();
    return static_cast<error_value_type>(std::forward<G>(def));
}

// \rSec3[expected.void.monadic]{Monadic operations}

//! \group void-monadic-and-then-lval
//! \constraints `is_constructible_v<E, decltype(error())>` is `true`.
//! \mandates `U` is a specialization of `expected` and
//! `is_same_v<typename U::error_type, E>` is `true`.
//! \effects Equivalent to: `if (has_value()) return
//! invoke(std::forward<F>(f)); else return U(unexpect, error());`
template <class E>
template <class F>
    requires std::is_constructible_v<E, E&>
constexpr auto expected<void, E>::and_then(F&& f) & {
    using U = std::remove_cvref_t<std::invoke_result_t<F>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f));
    return U(unexpect, unex_.error());
}

//! \group void-monadic-and-then-rval
//! \constraints `is_constructible_v<E, decltype(std::move(unex).error())>` is
//! `true`.
//! \mandates `U` is a specialization of `expected` and
//! `is_same_v<typename U::error_type, E>` is `true`.
//! \effects Equivalent to: `if (has_value()) return
//! invoke(std::forward<F>(f)); else return U(unexpect,
//! std::move(unex).error());`
template <class E>
template <class F>
    requires std::is_constructible_v<E, E&&>
constexpr auto expected<void, E>::and_then(F&& f) && {
    using U = std::remove_cvref_t<std::invoke_result_t<F>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f));
    return U(unexpect, std::move(unex_).error());
}

//! \also void-monadic-and-then-lval
template <class E>
template <class F>
    requires std::is_constructible_v<E, const E&>
constexpr auto expected<void, E>::and_then(F&& f) const& {
    using U = std::remove_cvref_t<std::invoke_result_t<F>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f));
    return U(unexpect, unex_.error());
}

//! \also void-monadic-and-then-rval
template <class E>
template <class F>
    requires std::is_constructible_v<E, const E&&>
constexpr auto expected<void, E>::and_then(F&& f) const&& {
    using U = std::remove_cvref_t<std::invoke_result_t<F>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f));
    return U(unexpect, std::move(unex_).error());
}

//! \group void-monadic-or-else-lval
//! \mandates `G` is a specialization of `expected` and its `value_type` is
//! the same type as `T`.
//! \effects Equivalent to: `if (has_value()) return G(); else return
//! invoke(std::forward<F>(f), error());`
template <class E>
template <class F>
constexpr auto expected<void, E>::or_else(F&& f) & {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<typename G::value_type, void>,
                  "or_else: F must return expected with the same value_type");
    if (has_val_)
        return G();
    return std::invoke(std::forward<F>(f), unex_.error());
}

//! \group void-monadic-or-else-rval
//! \mandates `G` is a specialization of `expected` and its `value_type` is
//! the same type as `T`.
//! `may-keep-from-rvalue<E, lends-error<G>>` is `true`.
//! \effects Equivalent to: `if (has_value()) return G(); else return
//! invoke(std::forward<F>(f), std::move(unex).error());`
template <class E>
template <class F>
constexpr auto expected<void, E>::or_else(F&& f) && {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::lends_error<G>>,
                  "or_else: on an rvalue expected whose error neither is a reference nor lends, F may not return an "
                  "expected whose error is lent; call or_else on an lvalue");
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<typename G::value_type, void>,
                  "or_else: F must return expected with the same value_type");
    if (has_val_)
        return G();
    return std::invoke(std::forward<F>(f), std::move(unex_).error());
}

//! \also void-monadic-or-else-lval
template <class E>
template <class F>
constexpr auto expected<void, E>::or_else(F&& f) const& {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<typename G::value_type, void>,
                  "or_else: F must return expected with the same value_type");
    if (has_val_)
        return G();
    return std::invoke(std::forward<F>(f), unex_.error());
}

//! \also void-monadic-or-else-rval
template <class E>
template <class F>
constexpr auto expected<void, E>::or_else(F&& f) const&& {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::lends_error<G>>,
                  "or_else: on an rvalue expected whose error neither is a reference nor lends, F may not return an "
                  "expected whose error is lent; call or_else on an lvalue");
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<typename G::value_type, void>,
                  "or_else: F must return expected with the same value_type");
    if (has_val_)
        return G();
    return std::invoke(std::forward<F>(f), std::move(unex_).error());
}

//! \group void-monadic-transform-lval
//! Let `U` be `remove_cv_t<invoke_result_t<F>>`.
//! \constraints `is_constructible_v<E, decltype(error())>` is `true`.
//! \mandates `U` is a valid value type for `expected`. If `is_void_v<U>` is
//! `false`, the declaration `U u(invoke(std::forward<F>(f)));` is well-formed.
//! \effects If `has_value()` is `false`, returns `expected<U, E>(unexpect,
//! error())`. Otherwise, if `is_void_v<U>` is `false`, returns an `expected<U,
//! E>` object whose `has_val` member is `true` and `val` member is
//! direct-non-list-initialized with `invoke(std::forward<F>(f))`; if `U` is an
//! lvalue reference type, `val` instead points to the object to which the
//! result of that invocation refers. Otherwise, evaluates
//! `invoke(std::forward<F>(f))` and then returns `expected<U, E>()`.
template <class E>
template <class F>
    requires std::is_constructible_v<E, E&>
constexpr auto expected<void, E>::transform(F&& f) & {
    using U = std::remove_cv_t<std::invoke_result_t<F>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f));
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, unex_.error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f)));
        return expected<U, E>(unexpect, unex_.error());
    }
}

//! \group void-monadic-transform-rval
//! Let `U` be `remove_cv_t<invoke_result_t<F>>`.
//! \constraints `is_constructible_v<E, decltype(std::move(unex).error())>` is
//! `true`.
//! \mandates `U` is a valid value type for `expected`. If `is_void_v<U>` is
//! `false`, the declaration `U u(invoke(std::forward<F>(f)));` is well-formed.
//! \effects If `has_value()` is `false`, returns `expected<U, E>(unexpect,
//! std::move(unex).error())`. Otherwise, if `is_void_v<U>` is `false`, returns
//! an `expected<U, E>` object whose `has_val` member is `true` and `val`
//! member is direct-non-list-initialized with `invoke(std::forward<F>(f))`; if
//! `U` is an lvalue reference type, `val` instead points to the object to
//! which the result of that invocation refers. Otherwise, evaluates
//! `invoke(std::forward<F>(f))` and then returns `expected<U, E>()`.
template <class E>
template <class F>
    requires std::is_constructible_v<E, E&&>
constexpr auto expected<void, E>::transform(F&& f) && {
    using U = std::remove_cv_t<std::invoke_result_t<F>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f));
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, std::move(unex_).error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f)));
        return expected<U, E>(unexpect, std::move(unex_).error());
    }
}

//! \also void-monadic-transform-lval
template <class E>
template <class F>
    requires std::is_constructible_v<E, const E&>
constexpr auto expected<void, E>::transform(F&& f) const& {
    using U = std::remove_cv_t<std::invoke_result_t<F>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f));
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, unex_.error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f)));
        return expected<U, E>(unexpect, unex_.error());
    }
}

//! \also void-monadic-transform-rval
template <class E>
template <class F>
    requires std::is_constructible_v<E, const E&&>
constexpr auto expected<void, E>::transform(F&& f) const&& {
    using U = std::remove_cv_t<std::invoke_result_t<F>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f));
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, std::move(unex_).error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f)));
        return expected<U, E>(unexpect, std::move(unex_).error());
    }
}

//! \group void-monadic-transform-error-lval
//! \mandates `G` is a valid template argument for `unexpected` and the
//! declaration `G g(invoke(std::forward<F>(f), error()));` is
//! well-formed.
//! \returns If `has_value()` is `true`, `expected<T, G>()`; otherwise, an
//! `expected<T, G>` object whose `has_val` member is `false` and `unex`
//! member is direct-non-list-initialized with `invoke(std::forward<F>(f),
//! error())`.
template <class E>
template <class F>
constexpr auto expected<void, E>::transform_error(F&& f) & {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<void, G>();
    return expected<void, G>(unexpect, std::invoke(std::forward<F>(f), unex_.error()));
}

//! \group void-monadic-transform-error-rval
//! \mandates `G` is a valid template argument for `unexpected` and the
//! declaration `G g(invoke(std::forward<F>(f), std::move(unex).error()));` is
//! well-formed.
//! `may-keep-from-rvalue<E, keeps-loan<G>>` is `true`.
//! \returns If `has_value()` is `true`, `expected<T, G>()`; otherwise, an
//! `expected<T, G>` object whose `has_val` member is `false` and `unex`
//! member is direct-non-list-initialized with `invoke(std::forward<F>(f),
//! std::move(unex).error())`.
template <class E>
template <class F>
constexpr auto expected<void, E>::transform_error(F&& f) && {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::keeps_loan<G>>,
                  "transform_error: on an rvalue expected whose error neither is a reference nor lends, F may not "
                  "return a reference or a type that lends; call transform_error on an lvalue");
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<void, G>();
    return expected<void, G>(unexpect, std::invoke(std::forward<F>(f), std::move(unex_).error()));
}

//! \also void-monadic-transform-error-lval
template <class E>
template <class F>
constexpr auto expected<void, E>::transform_error(F&& f) const& {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<void, G>();
    return expected<void, G>(unexpect, std::invoke(std::forward<F>(f), unex_.error()));
}

//! \also void-monadic-transform-error-rval
template <class E>
template <class F>
constexpr auto expected<void, E>::transform_error(F&& f) const&& {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::keeps_loan<G>>,
                  "transform_error: on an rvalue expected whose error neither is a reference nor lends, F may not "
                  "return a reference or a type that lends; call transform_error on an lvalue");
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<void, G>();
    return expected<void, G>(unexpect, std::invoke(std::forward<F>(f), std::move(unex_).error()));
}

// \rSec3[expected.void.eq]{Equality operators}

// =============================================================================
// Partial specialization: expected<T&, E> — reference value type
// (E may be an object type or an lvalue reference to one)
// =============================================================================

// \rSec2[expected.ref]{Partial specialization of `expected` for reference types}
// \rSec3[expected.ref.general]{General}
//! \at expected.ref.general
//! An object of type `expected<T&, E>` either represents a reference to an
//! object of type `T`, or holds an error. Member `has_val` indicates whether
//! the object represents a reference. When it represents a reference, member
//! `val` points to the referenced object, which is not owned by the `expected`
//! object. Otherwise, the error is `unex.error()`.
//!
//! The error is held in an `error-holder<E>`\iref{expected.holder}, and not as
//! an `E`, so that `E` can be an lvalue reference type: an `E&` cannot be a
//! union member, whereas `error-holder<E&>` holds a pointer to an external
//! object.
//!
//! A program that instantiates the definition of `expected<T&, E>` with a type
//! for the `E` parameter that is not a valid template argument for
//! `unexpected` is ill-formed.
//! \covers mandates !is_rvalue_reference_v<E>
//! \covers mandates !is_void_v<remove_reference_t<E>>
//! \covers mandates !is_array_v<remove_reference_t<E>>
//! \covers mandates is_object_v<remove_reference_t<E>>
//! \covers mandates is_reference_v<E> || is_same_v<remove_cv_t<E>, E>
//!
//! `T` shall be an object type that is not an array type, `in_place_t`,
//! `unexpect_t`, or a specialization of `unexpected`. If `E` is not an lvalue
//! reference type, `E` shall meet the \oldconcept{Destructible} requirements
//! (\tref{cpp17.destructible}).
//! \covers mandates !is_array_v<T>
//! \covers mandates is_object_v<T>
//! \covers mandates !is_same_v<remove_cv_t<T>, in_place_t>
//! \covers mandates !is_same_v<remove_cv_t<T>, unexpect_t>
//! \covers mandates !is-unexpected-specialization<remove_cv_t<T>>::value
template <class T, class E>
class expected<T&, E> {
    static_assert(!std::is_array_v<T>, "T must not be an array type");
    static_assert(std::is_object_v<T>, "T must be an object type");
    static_assert(!std::is_same_v<std::remove_cv_t<T>, std::in_place_t>, "T must not be in_place_t");
    static_assert(!std::is_same_v<std::remove_cv_t<T>, unexpect_t>, "T must not be unexpect_t");
    static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<T>>::value,
                  "T must not be a specialization of unexpected");
    static_assert(!std::is_rvalue_reference_v<E>, "E must not be an rvalue reference");
    static_assert(!std::is_void_v<std::remove_reference_t<E>>, "E must not be void");
    static_assert(!std::is_array_v<std::remove_reference_t<E>>, "E must not be an array type");
    static_assert(std::is_object_v<std::remove_reference_t<E>>, "E must be an object type");
    static_assert(std::is_reference_v<E> || std::is_same_v<std::remove_cv_t<E>, E>, "E must not be cv-qualified");

  private:
    //! \expos
    using error_value_type = std::remove_cv_t<std::remove_reference_t<E>>;

  public:
    using value_type      = T;
    using error_type      = E;
    using unexpected_type = unexpected<E>;

    template <class U>
    using rebind = expected<U, error_type>;

    // \ref{expected.ref.cons}, constructors

    //! \remarks `expected<T&, E>` has no default constructor: a reference
    //! cannot be null, so there is no empty state to default-construct
    //! into.
    expected() = BEMAN_EXPECTED_DELETE_MSG("expected<T&,E>: no default constructor; T& cannot be null");

    // Copy constructor (trivial path). Unconstrained; see the primary
    // template's copy constructor for why.
    //! \merge
    constexpr expected(const expected&) = default;

    // Copy constructor (non-trivial path)
    constexpr expected(const expected& rhs) noexcept(std::is_nothrow_copy_constructible_v<E>)
        requires(std::is_copy_constructible_v<E> && !std::is_trivially_copy_constructible_v<E>);

    // Move constructor (trivial path). Unconstrained; no explicit noexcept.
    //! \merge
    constexpr expected(expected&&) = default;

    // Move constructor (non-trivial path)
    constexpr expected(expected&& rhs) noexcept(std::is_nothrow_move_constructible_v<E>)
        requires(std::is_move_constructible_v<E> && !std::is_trivially_move_constructible_v<E>);

    // Deleted: no in-place value constructor — T& cannot be constructed in-place
    //! \remarks `expected<T&, E>` has no in-place value constructor: `T&`
    //! cannot be constructed in-place. Pass a `U` convertible to `T&`
    //! instead.
    template <class... Args>
    constexpr expected(std::in_place_t, Args&&...) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T&,E>: no in-place value constructor; T& cannot be constructed "
                                  "in-place — pass a U convertible to T&");

    // Value constructor — takes U that can bind to T&
    //! \seebelow explicit
    //! \constraints `remove_cvref_t<U>` is not `in_place_t`, `expected`, or
    //! a specialization of `unexpected`; and `is_constructible_v<T&, U>` is
    //! `true`.
    //! \effects Let `r` be the lvalue result of `T& r =
    //! std::forward<U>(u);`. Initializes `val` with `addressof(r)`.
    //! \ensures `has_value()` is `true`.
    //! \remarks This constructor is defined as deleted if
    //! `reference_constructs_from_temporary_v<T&, U>` is `true`.
    template <class U = T>
        requires(!std::is_same_v<std::remove_cvref_t<U>, std::in_place_t> &&
                 !std::is_same_v<std::remove_cvref_t<U>, expected<T&, E>> &&
                 !detail::is_unexpected_specialization<std::remove_cvref_t<U>>::value &&
                 std::is_constructible_v<T&, U> && !detail::reference_constructs_from_temporary_v<T&, U>)
    constexpr explicit(!std::is_convertible_v<U, T&>) expected(U&& u) noexcept(std::is_nothrow_constructible_v<T&, U>)
        : has_val_(true) {
        T& r = std::forward<U>(u);
        val_ = std::addressof(r);
    }

    // Deleted: binding a temporary to T& creates a dangling reference.
    // Represented in wording by the enabled overload above, whose \remarks
    // says when it is deleted.
    //! \merge
    template <class U>
        requires(!std::is_same_v<std::remove_cvref_t<U>, std::in_place_t> &&
                 !std::is_same_v<std::remove_cvref_t<U>, expected<T&, E>> &&
                 !detail::is_unexpected_specialization<std::remove_cvref_t<U>>::value &&
                 detail::reference_constructs_from_temporary_v<T&, U>)
    constexpr expected(U&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: argument would bind a temporary that dangles; pass an lvalue reference");

    // Converting constructors from expected<U, G>, one for each value category of the
    // source. A lent alternative binds to what the source's accessor yields; an owned one is
    // initialized from it. Each has a deleted twin for the source whose alternative would be
    // a temporary.
    template <class U, class G>
        requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
                 !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, U&> &&
                 std::is_constructible_v<E, G&> && !detail::binds_temporary_v<T&, U&> &&
                 !detail::binds_temporary_v<E, G&>)
    constexpr explicit(!std::is_convertible_v<U&, T&> || !std::is_convertible_v<G&, E>)
        expected(expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<T&, U&> &&
                                               std::is_nothrow_constructible_v<E, G&>);

    //! \merge
    template <class U, class G>
        requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
                 !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, U&> &&
                 std::is_constructible_v<E, G&> &&
                 (detail::binds_temporary_v<T&, U&> || detail::binds_temporary_v<E, G&>))
    constexpr expected(expected<U, G>&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T&,E>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
                 !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, const U&> &&
                 std::is_constructible_v<E, const G&> && !detail::binds_temporary_v<T&, const U&> &&
                 !detail::binds_temporary_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const U&, T&> || !std::is_convertible_v<const G&, E>)
        expected(const expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<T&, const U&> &&
                                                     std::is_nothrow_constructible_v<E, const G&>);

    //! \merge
    template <class U, class G>
        requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
                 !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, const U&> &&
                 std::is_constructible_v<E, const G&> &&
                 (detail::binds_temporary_v<T&, const U&> || detail::binds_temporary_v<E, const G&>))
    constexpr expected(const expected<U, G>&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T&,E>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
                 !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, U> &&
                 std::is_constructible_v<E, G> && !detail::binds_temporary_v<T&, U> &&
                 !detail::binds_temporary_v<E, G>)
    constexpr explicit(!std::is_convertible_v<U, T&> || !std::is_convertible_v<G, E>)
        expected(expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<T&, U> &&
                                                std::is_nothrow_constructible_v<E, G>);

    //! \merge
    template <class U, class G>
        requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
                 !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, U> &&
                 std::is_constructible_v<E, G> &&
                 (detail::binds_temporary_v<T&, U> || detail::binds_temporary_v<E, G>))
    constexpr expected(expected<U, G>&&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T&,E>: the source's value or error would be a temporary that dangles");

    template <class U, class G>
        requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
                 !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, const U> &&
                 std::is_constructible_v<E, const G> && !detail::binds_temporary_v<T&, const U> &&
                 !detail::binds_temporary_v<E, const G>)
    constexpr explicit(!std::is_convertible_v<const U, T&> || !std::is_convertible_v<const G, E>)
        expected(const expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<T&, const U> &&
                                                      std::is_nothrow_constructible_v<E, const G>);

    //! \merge
    template <class U, class G>
        requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
                 !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, const U> &&
                 std::is_constructible_v<E, const G> &&
                 (detail::binds_temporary_v<T&, const U> || detail::binds_temporary_v<E, const G>))
    constexpr expected(const expected<U, G>&&) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T&,E>: the source's value or error would be a temporary that dangles");

    // Constructor from unexpected<G> const& / && — value-E path
    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const G&, E>) expected(const unexpected<G>& e);

    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, G>)
    constexpr explicit(!std::is_convertible_v<G, E>) expected(unexpected<G>&& e);

    // Constructors from unexpected<G> for a reference E, one for each value category of the
    // source. E binds to what the source's error() yields. An unexpected<G> that owns its G
    // lends it as an lvalue and not as an rvalue; one that holds a reference lends it either way.
    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
                 !detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr explicit(!std::is_convertible_v<G&, E>) expected(unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G&> && !detail::reference_constructs_from_temporary_v<E, G&>))
    constexpr expected(unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
                 !detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr explicit(!std::is_convertible_v<const G&, E>) expected(const unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> && !(std::is_constructible_v<E, const G&> &&
                                             !detail::reference_constructs_from_temporary_v<E, const G&>))
    constexpr expected(const unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
                 !detail::reference_constructs_from_temporary_v<E, G>)
    constexpr explicit(!std::is_convertible_v<G, E>) expected(unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G> && !detail::reference_constructs_from_temporary_v<E, G>))
    constexpr expected(unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
                 !detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr explicit(!std::is_convertible_v<const G, E>) expected(const unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, const G> && !detail::reference_constructs_from_temporary_v<E, const G>))
    constexpr expected(const unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: cannot construct from this unexpected; its error is not an lvalue E can bind to");

    // In-place constructor for error
    template <class... Args>
        requires(std::is_constructible_v<E, Args...> && !detail::unexpect_dangles_v<E, Args...>)
    constexpr explicit expected(unexpect_t, Args&&... args);

    // Deleted: single argument would bind E& to a temporary — dangling prevention
    //! \group ref-unexpect-ctor-deleted
    //! \remarks When `E` is a reference type, an overload with the same
    //! parameter types is defined as deleted if the single argument would
    //! bind `E&` to a temporary, or if it is otherwise not usable to
    //! construct `E`.
    template <class... Args>
        requires(detail::unexpect_dangles_v<E, Args...>)
    constexpr expected(unexpect_t, Args&&...) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E&>: unexpect argument would bind a temporary that dangles; pass an lvalue reference");

    // Deleted catch-all: reference E, argument neither constructible nor a dangling case
    //! \also ref-unexpect-ctor-deleted
    template <class... Args>
        requires(std::is_reference_v<E> && !std::is_constructible_v<E, Args...> &&
                 !detail::unexpect_dangles_v<E, Args...>)
    constexpr expected(unexpect_t, Args&&...) =
        BEMAN_EXPECTED_DELETE_MSG("expected<T&,E&>: no viable conversion from the given argument(s) to E&");

    // In-place constructor for error with initializer_list
    template <class U, class... Args>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, std::initializer_list<U>&, Args...>)
    constexpr explicit expected(unexpect_t, std::initializer_list<U> il, Args&&... args);

    //! \remarks An overload with the same parameter types is defined as
    //! deleted when `E` is an lvalue reference type. An initializer list
    //! cannot provide the required long-lived error referent.
    template <class U, class... Args>
        requires std::is_reference_v<E>
    constexpr expected(unexpect_t, std::initializer_list<U>, Args&&...) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E&>: initializer-list error construction cannot bind a reference; pass an lvalue reference");

    // \ref{expected.ref.dtor}, destructor

    //! \merge
    constexpr ~expected()
        requires std::is_trivially_destructible_v<E>
    = default;

    constexpr ~expected()
        requires(!std::is_trivially_destructible_v<E>);

    // \ref{expected.ref.assign}, assignment

    // Copy assignment (trivial path)
    //! \merge
    constexpr expected& operator=(const expected&)
        requires(std::is_trivially_copy_constructible_v<E> &&
                 (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                 std::is_trivially_destructible_v<E>)
    = default;

    // Copy assignment (non-trivial path)
    constexpr expected& operator=(const expected& rhs) noexcept(std::is_reference_v<E> ||
                                                                (std::is_nothrow_copy_constructible_v<E> &&
                                                                 std::is_nothrow_copy_assignable_v<E>))
        requires((std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)) &&
                 !(std::is_trivially_copy_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>));

    //! \omit
    constexpr expected& operator=(const expected&)
        requires(!(std::is_trivially_copy_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>) &&
                 !(std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)))
    = delete;

    // Move assignment (trivial path)
    //! \merge
    constexpr expected& operator=(expected&&) noexcept
        requires(std::is_trivially_move_constructible_v<E> &&
                 (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
                 std::is_trivially_destructible_v<E>)
    = default;

    // Move assignment (non-trivial path)
    constexpr expected& operator=(expected&& rhs) noexcept(std::is_reference_v<E> ||
                                                           (std::is_nothrow_move_constructible_v<E> &&
                                                            std::is_nothrow_move_assignable_v<E>))
        requires((std::is_reference_v<E> || (std::is_move_constructible_v<E> && std::is_move_assignable_v<E>)) &&
                 !(std::is_trivially_move_constructible_v<E> &&
                   (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
                   std::is_trivially_destructible_v<E>));

    // Rebind reference from lvalue
    //! \constraints `remove_cvref_t<U>` is neither `expected` nor a
    //! specialization of `unexpected`, `is_constructible_v<T&, U>` is
    //! `true`, and `reference_constructs_from_temporary_v<T&, U>` is
    //! `false`.
    //! \effects Let `r` be the lvalue result of `T& r =
    //! std::forward<U>(u);`. If `has_value()` is `true`, assigns
    //! `addressof(r)` to `val`. Otherwise, destroys `unex`, initializes
    //! `val` with `addressof(r)`, and sets `has_val` to `true`; if binding
    //! `r` throws, `*this` is left unchanged.
    //! \returns `*this`.
    template <class U = T>
        requires(!std::is_same_v<std::remove_cvref_t<U>, expected<T&, E>> &&
                 !detail::is_unexpected_specialization<std::remove_cvref_t<U>>::value &&
                 std::is_constructible_v<T&, U> && !detail::reference_constructs_from_temporary_v<T&, U>)
    constexpr expected& operator=(U&& u) noexcept(std::is_nothrow_constructible_v<T&, U>) {
        if (has_val_) {
            T& r = std::forward<U>(u);
            val_ = std::addressof(r);
        } else {
            T& r = std::forward<U>(u); // bind first: if it throws, the error state is left intact
            std::destroy_at(std::addressof(unex_));
            val_     = std::addressof(r);
            has_val_ = true;
        }
        return *this;
    }

    // Assignment from unexpected<G> — value-E path
    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&> && std::is_assignable_v<E&, const G&>)
    constexpr expected& operator=(const unexpected<G>& e);

    template <class G>
        requires(!std::is_reference_v<E> && std::is_constructible_v<E, G> && std::is_assignable_v<E&, G>)
    constexpr expected& operator=(unexpected<G>&& e);

    // Rebinding assignment from unexpected<G> for a reference E, one for each value category of the
    // source. E binds to what the source's error() yields. An unexpected<G> that owns its G
    // lends it as an lvalue and not as an rvalue; one that holds a reference lends it either way.
    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
                 !detail::reference_constructs_from_temporary_v<E, G&>)
    constexpr expected& operator=(unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G&> && !detail::reference_constructs_from_temporary_v<E, G&>))
    constexpr expected& operator=(unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
                 !detail::reference_constructs_from_temporary_v<E, const G&>)
    constexpr expected& operator=(const unexpected<G>& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> && !(std::is_constructible_v<E, const G&> &&
                                             !detail::reference_constructs_from_temporary_v<E, const G&>))
    constexpr expected& operator=(const unexpected<G>&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
                 !detail::reference_constructs_from_temporary_v<E, G>)
    constexpr expected& operator=(unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, G> && !detail::reference_constructs_from_temporary_v<E, G>))
    constexpr expected& operator=(unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    template <class G>
        requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
                 !detail::reference_constructs_from_temporary_v<E, const G>)
    constexpr expected& operator=(const unexpected<G>&& e) noexcept;

    //! \merge
    template <class G>
        requires(std::is_reference_v<E> &&
                 !(std::is_constructible_v<E, const G> && !detail::reference_constructs_from_temporary_v<E, const G>))
    constexpr expected& operator=(const unexpected<G>&&) = BEMAN_EXPECTED_DELETE_MSG(
        "expected<T&,E>: cannot assign from this unexpected; its error is not an lvalue E can bind to");

    // emplace — rebind the reference
    template <class U = T>
        requires(std::is_constructible_v<T&, U> && !detail::reference_constructs_from_temporary_v<T&, U>)
    constexpr T& emplace(U&& u) noexcept(std::is_nothrow_constructible_v<T&, U>);

    // \ref{expected.ref.swap}, swap

    constexpr void swap(expected& rhs) noexcept(std::is_nothrow_move_constructible_v<E> &&
                                                (std::is_reference_v<E> || std::is_nothrow_swappable_v<E>))
        requires((std::is_reference_v<E> || std::is_swappable_v<E>) && std::is_move_constructible_v<E>);

    //! \effects Equivalent to `x.swap(y)`.
    friend constexpr void swap(expected& x, expected& y) noexcept(noexcept(x.swap(y)))
        requires((std::is_reference_v<E> || std::is_swappable_v<E>) && std::is_move_constructible_v<E>)
    {
        x.swap(y);
    }

    // \ref{expected.ref.obs}, observers

    constexpr T* operator->() const noexcept;
    constexpr T& operator*() const noexcept;

    constexpr explicit operator bool() const noexcept;
    constexpr bool     has_value() const noexcept;

    constexpr T& value() const&;
    constexpr T& value() &&;

    // error() — shallow const: always returns E& regardless of const on expected
    constexpr const E&  error() const& noexcept;
    constexpr E&        error() & noexcept;
    constexpr const E&& error() const&& noexcept;
    constexpr E&&       error() && noexcept;

    template <class U = std::remove_cv_t<T>>
        requires(std::is_object_v<T> && !std::is_array_v<T>)
    constexpr std::remove_cv_t<T> value_or(U&& def) const;

    // Constraints spell error_value_type as its underlying trait expression rather than the
    // member typedef: clang (through 22) fails to match an out-of-line constrained member of a
    // partial specialization when the requires-clause names a member typedef of the class.
    template <class G = error_value_type>
        requires(std::is_copy_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
                 std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
    constexpr error_value_type error_or(G&& def) const&;

    template <class G = error_value_type>
        requires(std::is_move_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
                 std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
    constexpr error_value_type error_or(G&& def) &&;

    // \ref{expected.ref.monadic}, monadic operations

    template <class F>
        requires std::is_constructible_v<E, E&>
    constexpr auto and_then(F&& f) &;
    template <class F>
        requires std::is_constructible_v<E, E&&>
    constexpr auto and_then(F&& f) &&;
    template <class F>
        requires std::is_constructible_v<E, const E&>
    constexpr auto and_then(F&& f) const&;
    template <class F>
        requires std::is_constructible_v<E, const E&&>
    constexpr auto and_then(F&& f) const&&;

    template <class F>
    constexpr auto or_else(F&& f) &;
    template <class F>
    constexpr auto or_else(F&& f) &&;
    template <class F>
    constexpr auto or_else(F&& f) const&;
    template <class F>
    constexpr auto or_else(F&& f) const&&;

    // transform: f receives T& (value); error propagates as E; result is expected<U, E>
    template <class F>
        requires std::is_constructible_v<E, E&>
    constexpr auto transform(F&& f) &;
    template <class F>
        requires std::is_constructible_v<E, E&&>
    constexpr auto transform(F&& f) &&;
    template <class F>
        requires std::is_constructible_v<E, const E&>
    constexpr auto transform(F&& f) const&;
    template <class F>
        requires std::is_constructible_v<E, const E&&>
    constexpr auto transform(F&& f) const&&;

    // transform_error: f receives E; value propagates as T&; result is expected<T&, G>
    template <class F>
    constexpr auto transform_error(F&& f) &;
    template <class F>
    constexpr auto transform_error(F&& f) &&;
    template <class F>
    constexpr auto transform_error(F&& f) const&;
    template <class F>
    constexpr auto transform_error(F&& f) const&&;

    // \ref{expected.ref.eq}, equality operators

    //! \constraints-in-decl
    //! \constraints The expressions `*x == *y` and `x.error() == y.error()`
    //! are well-formed and their results are convertible to `bool`.
    //! \returns If `x.has_value() != y.has_value()`, `false`; otherwise, if
    //! `x.has_value()` is `true`, `*x == *y`; otherwise `x.error() ==
    //! y.error()`.
    //! \remarks The equality operators behave as specified for the primary
    //! template, comparing referents through `operator*` and errors
    //! through `error()`.
    template <class T2, class E2>
        requires(!std::is_void_v<T2>) && requires(const expected& x, const expected<T2, E2>& y) {
            { *x == *y } -> std::convertible_to<bool>;
            { x.error() == y.error() } -> std::convertible_to<bool>;
        }
    friend constexpr bool operator==(const expected& x, const expected<T2, E2>& y) {
        if (x.has_value() != y.has_value())
            return false;
        if (x.has_value())
            return *x == *y;
        return x.error() == y.error();
    }

    //! \constraints `T2` is not a specialization of `expected`. The expression
    //! `*x == val` is well-formed and its result is convertible to `bool`.
    //! \returns `x.has_value() && static_cast<bool>(*x == val)`.
    template <class T2, std::same_as<T> T1, T* = nullptr>
        requires(!detail::is_expected_specialization<T2>::value) &&
                requires(const expected<T1&, E>& x, const T2& val) {
                    { *x == val } -> std::convertible_to<bool>;
                }
    friend constexpr bool operator==(const expected<T1&, E>& x, const T2& val) {
        // The first parameter is deduced, and constrained to be this class.
        // Were it `const expected&`, an argument that converts to `expected`
        // would reach this operator, and checking `*x == val` for a `T2` that
        // has `expected` as an associated class would then ask for the
        // constraints of this same specialization: `T == T2` finds this
        // operator again, through the conversion from `T`. A test framework's
        // expression wrapper is such a `T2`.
        //
        // The unnamed pointer parameter puts T in the template head itself.
        // Without it the friends of expected<X, E> and expected<const X, E>
        // differ only in the constraint on T1, which is enough by the rules,
        // and MSVC reports the second as a redefinition of the first.
        return x.has_value() && static_cast<bool>(*x == val);
    }

    //! \constraints The expression `x.error() == e.error()` is well-formed and
    //! its result is convertible to `bool`.
    //! \returns `!x.has_value() && static_cast<bool>(x.error() ==
    //! e.error())`.
    template <class E2>
        requires requires(const expected& x, const unexpected<E2>& e) {
            { x.error() == e.error() } -> std::convertible_to<bool>;
        }
    friend constexpr bool operator==(const expected& x, const unexpected<E2>& e) {
        return !x.has_value() && static_cast<bool>(x.error() == e.error());
    }

  private:
    //! \expos(has_val)
    bool has_val_;
    union {
        //! \expos
        T* val_;
        //! \expos
        detail::error_holder<E> unex_;
    };
};

// \rSec3[expected.ref.cons]{Constructors}

//! \group ref-copy-move-ctor
//! \constraints
//! \effects If `rhs.has_value()` is `true`, initializes `val` with
//! `rhs.val`, so that `*this` and `rhs` refer to the same object;
//! otherwise, initializes `unex` with `rhs.unex`.
//! \ensures `rhs.has_value() == this->has_value()`.
//! \remarks The exception specification of the move constructor is
//! equivalent to `is_nothrow_move_constructible_v<E>`. Each of these
//! constructors is trivial if the corresponding constructor of `E` is
//! trivial. The copy constructor is defined as deleted unless
//! `is_copy_constructible_v<E>` is `true`, and the move constructor unless
//! `is_move_constructible_v<E>` is `true`.
template <class T, class E>
constexpr expected<T&, E>::expected(const expected& rhs) noexcept(std::is_nothrow_copy_constructible_v<E>)
    requires(std::is_copy_constructible_v<E> && !std::is_trivially_copy_constructible_v<E>)
    : has_val_(rhs.has_val_) {
    if (has_val_)
        val_ = rhs.val_;
    else
        std::construct_at(std::addressof(unex_), rhs.unex_);
}

//! \seebelow noexcept
//! \also ref-copy-move-ctor
template <class T, class E>
constexpr expected<T&, E>::expected(expected&& rhs) noexcept(std::is_nothrow_move_constructible_v<E>)
    requires(std::is_move_constructible_v<E> && !std::is_trivially_move_constructible_v<E>)
    : has_val_(rhs.has_val_) {
    if (has_val_)
        val_ = rhs.val_;
    else
        std::construct_at(std::addressof(unex_), std::move(rhs.unex_));
}

//! \seebelow explicit
//! \group ref-cvt-borrow-ctor
//! Let `UF` and `GF` be `U&` and `G&` for the first overload, `const U&`
//! and `const G&` for the second, `U` and `G` for the third, and `const
//! U` and `const G` for the fourth. Let `r` be `rhs` for the first two
//! overloads and `std::move(rhs)` for the other two.
//! \constraints
//! \item `is_same_v<expected<U, G>, expected>` is `false`; and
//! \item `is_same_v<remove_cv_t<T>, expected<U, G>>` is `false`; and
//! \item `is_constructible_v<T&, UF>` is `true`; and
//! \item `is_constructible_v<E, GF>` is `true`.
//! \effects If `rhs.has_value()` is `true`, initializes `val` with
//! `addressof(static_cast<T&>(*r))`, so that `*this` refers to the
//! object `*r` refers to. Otherwise, if `E` is a reference type,
//! initializes `unex` so that it refers to the object that
//! `static_cast<E>(r.error())` refers to; if it is not,
//! direct-non-list-initializes `unex` with `r.error()`.
//! \ensures `rhs.has_value()` is unchanged; `rhs.has_value() ==
//! this->has_value()` is `true`.
//! \throws Any exception thrown by the initialization of `unex`.
//! \remarks Each of these constructors is defined as deleted if
//! `reference_constructs_from_temporary_v<T&, UF>` is `true`, or if `E`
//! is a reference type and `reference_constructs_from_temporary_v<E,
//! GF>` is `true`. The expression inside `explicit` is equivalent to
//! `!is_convertible_v<UF, T&> || !is_convertible_v<GF, E>`.
//! \begin{note}
//! A source that owns its value or its error lends it only as an
//! lvalue. A source that itself refers to one lends it in any value
//! category, and no object it refers to is moved from.
//! \end{note}
template <class T, class E>
template <class U, class G>
    requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
             !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, U&> &&
             std::is_constructible_v<E, G&> && !detail::binds_temporary_v<T&, U&> && !detail::binds_temporary_v<E, G&>)
constexpr expected<T&, E>::expected(expected<U, G>& rhs) noexcept(std::is_nothrow_constructible_v<T&, U&> &&
                                                                  std::is_nothrow_constructible_v<E, G&>)
    : has_val_(rhs.has_value()) {
    if (has_val_)
        val_ = std::addressof(static_cast<T&>(*rhs));
    else
        std::construct_at(std::addressof(unex_), rhs.error());
}

//! \seebelow explicit
//! \also ref-cvt-borrow-ctor
template <class T, class E>
template <class U, class G>
    requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
             !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, const U&> &&
             std::is_constructible_v<E, const G&> && !detail::binds_temporary_v<T&, const U&> &&
             !detail::binds_temporary_v<E, const G&>)
constexpr expected<T&, E>::expected(const expected<U, G>& rhs) noexcept(
    std::is_nothrow_constructible_v<T&, const U&> && std::is_nothrow_constructible_v<E, const G&>)
    : has_val_(rhs.has_value()) {
    if (has_val_)
        val_ = std::addressof(static_cast<T&>(*rhs));
    else
        std::construct_at(std::addressof(unex_), rhs.error());
}

//! \seebelow explicit
//! \also ref-cvt-borrow-ctor
template <class T, class E>
template <class U, class G>
    requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
             !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, U> &&
             std::is_constructible_v<E, G> && !detail::binds_temporary_v<T&, U> && !detail::binds_temporary_v<E, G>)
constexpr expected<T&, E>::expected(expected<U, G>&& rhs) noexcept(std::is_nothrow_constructible_v<T&, U> &&
                                                                   std::is_nothrow_constructible_v<E, G>)
    : has_val_(rhs.has_value()) {
    if (has_val_)
        val_ = std::addressof(static_cast<T&>(*std::move(rhs)));
    else
        std::construct_at(std::addressof(unex_), std::move(rhs).error());
}

//! \seebelow explicit
//! \also ref-cvt-borrow-ctor
template <class T, class E>
template <class U, class G>
    requires(!(std::is_same_v<U, T&> && std::is_same_v<G, E>) &&
             !std::is_same_v<std::remove_cv_t<T>, expected<U, G>> && std::is_constructible_v<T&, const U> &&
             std::is_constructible_v<E, const G> && !detail::binds_temporary_v<T&, const U> &&
             !detail::binds_temporary_v<E, const G>)
constexpr expected<T&, E>::expected(const expected<U, G>&& rhs) noexcept(
    std::is_nothrow_constructible_v<T&, const U> && std::is_nothrow_constructible_v<E, const G>)
    : has_val_(rhs.has_value()) {
    if (has_val_)
        val_ = std::addressof(static_cast<T&>(*std::move(rhs)));
    else
        std::construct_at(std::addressof(unex_), std::move(rhs).error());
}

//! \seebelow explicit
//! \group ref-cvt-unexpected-ctor
//! \constraints `is_constructible_v<E, const G&>` is `true`.
//! \effects Initializes `unex` with the error of `e`.
//! \ensures `has_value()` is `false`.
template <class T, class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&>)
constexpr expected<T&, E>::expected(const unexpected<G>& e) : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \seebelow explicit
//! \also ref-cvt-unexpected-ctor
template <class T, class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, G>)
constexpr expected<T&, E>::expected(unexpected<G>&& e) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \seebelow explicit
//! \group ref-cvt-unexpected-ctor-ref
//! Let `GF` be `G&` for the first overload, `const G&` for the
//! second, `G` for the third and `const G` for the fourth. Let `r` be
//! `e` for the first two overloads and `std::move(e)` for the other two.
//! \constraints `E` is a reference type; `is_constructible_v<E, GF>`
//! is `true`; and `reference_constructs_from_temporary_v<E, GF>` is
//! `false`.
//! \effects Initializes `unex` so that it refers to the object that
//! `static_cast<E>(r.error())` refers to.
//! \ensures `has_value()` is `false`.
//! \remarks The expression inside `explicit` is equivalent to
//! `!is_convertible_v<GF, E>`. When `E` is a reference type and the
//! other constraints are not met, each of these constructors is
//! defined as deleted.
//! \begin{note}
//! An `unexpected<G>` that owns its error lends it as an lvalue and
//! not as an rvalue. An `unexpected<G&>` lends what it refers to in
//! any value category.
//! \end{note}
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
             !detail::reference_constructs_from_temporary_v<E, G&>)
constexpr expected<T&, E>::expected(unexpected<G>& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \seebelow explicit
//! \also ref-cvt-unexpected-ctor-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
             !detail::reference_constructs_from_temporary_v<E, const G&>)
constexpr expected<T&, E>::expected(const unexpected<G>& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), e.error());
}

//! \seebelow explicit
//! \also ref-cvt-unexpected-ctor-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
             !detail::reference_constructs_from_temporary_v<E, G>)
constexpr expected<T&, E>::expected(unexpected<G>&& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \seebelow explicit
//! \also ref-cvt-unexpected-ctor-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
             !detail::reference_constructs_from_temporary_v<E, const G>)
constexpr expected<T&, E>::expected(const unexpected<G>&& e) noexcept : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::move(e).error());
}

//! \constraints `is_constructible_v<E, Args...>` is `true`.
//! \effects Direct-non-list-initializes `unex` with `in_place` and
//! `std::forward<Args>(args)...`.
//! \ensures `has_value()` is `false`.
template <class T, class E>
template <class... Args>
    requires(std::is_constructible_v<E, Args...> && !detail::unexpect_dangles_v<E, Args...>)
constexpr expected<T&, E>::expected(unexpect_t, Args&&... args) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::in_place, std::forward<Args>(args)...);
}

//! \constraints `is_reference_v<E>` is `false`, and `is_constructible_v<E,
//! initializer_list<U>&, Args...>` is `true`.
//! \effects Direct-non-list-initializes `unex` with `in_place`, `il`, and
//! `std::forward<Args>(args)...`.
//! \ensures `has_value()` is `false`.
//! \remarks An overload with the same parameter types is defined as
//! deleted when `E` is an lvalue reference type. An initializer list
//! cannot provide the required long-lived error referent.
template <class T, class E>
template <class U, class... Args>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, std::initializer_list<U>&, Args...>)
constexpr expected<T&, E>::expected(unexpect_t, std::initializer_list<U> il, Args&&... args) : has_val_(false) {
    std::construct_at(std::addressof(unex_), std::in_place, il, std::forward<Args>(args)...);
}

// \rSec3[expected.ref.dtor]{Destructor}

//! \effects If `has_value()` is `false`, destroys `unex`. `T` is not
//! destroyed; `*this` never owns the object it refers to.
//! \remarks This destructor is trivial if `E` is trivially destructible.
template <class T, class E>
constexpr expected<T&, E>::~expected()
    requires(!std::is_trivially_destructible_v<E>)
{
    if (!has_val_)
        std::destroy_at(std::addressof(unex_));
}

// \rSec3[expected.ref.assign]{Assignment}

//! Assignment rebinds: assigning to an `expected<T&, E>` that holds a value
//! changes which object it refers to. It never assigns through to the
//! referent.

//! \group ref-copy-move-assign
//! \constraints
//! \effects If `rhs.has_value()` is `true`: if `has_value()` is `true`,
//! assigns `rhs.val` to `val`; otherwise destroys `unex` and initializes
//! `val` with `rhs.val`. If `rhs.has_value()` is `false`, the error of
//! `rhs` is assigned to or used to initialize `unex`, as for the primary
//! template. In every case `*this` comes to refer to the object `rhs`
//! refers to, or to hold the error of `rhs`.
//! \returns `*this`.
//! \remarks The exception specification of the move assignment operator is
//! equivalent to `is_reference_v<E> || (is_nothrow_move_constructible_v<E>
//! && is_nothrow_move_assignable_v<E>)`. The copy assignment operator is defined
//! as deleted unless `is_copy_assignable_v<E>` is `true` and
//! `is_copy_constructible_v<E>` is `true`, and the move assignment operator
//! unless `is_move_assignable_v<E>` is `true` and
//! `is_move_constructible_v<E>` is `true`. Each of these operators is
//! trivial if the corresponding constructor of `E` is trivial, the
//! corresponding assignment operator of `E` is trivial or `E` is a reference
//! type, and `is_trivially_destructible_v<E>` is `true`.
template <class T, class E>
constexpr expected<T&, E>& expected<T&, E>::operator=(const expected& rhs) noexcept(
    std::is_reference_v<E> || (std::is_nothrow_copy_constructible_v<E> && std::is_nothrow_copy_assignable_v<E>))
    requires((std::is_reference_v<E> || (std::is_copy_constructible_v<E> && std::is_copy_assignable_v<E>)) &&
             !(std::is_trivially_copy_constructible_v<E> &&
               (std::is_reference_v<E> || std::is_trivially_copy_assignable_v<E>) &&
               std::is_trivially_destructible_v<E>))
{
    if (has_val_ && rhs.has_val_) {
        val_ = rhs.val_;
    } else if (!has_val_ && !rhs.has_val_) {
        unex_ = rhs.unex_;
    } else if (has_val_) {
        std::construct_at(std::addressof(unex_), rhs.unex_);
        has_val_ = false;
    } else {
        std::destroy_at(std::addressof(unex_));
        val_     = rhs.val_;
        has_val_ = true;
    }
    return *this;
}

//! \seebelow noexcept
//! \also ref-copy-move-assign
template <class T, class E>
constexpr expected<T&, E>& expected<T&, E>::operator=(expected&& rhs) noexcept(
    std::is_reference_v<E> || (std::is_nothrow_move_constructible_v<E> && std::is_nothrow_move_assignable_v<E>))
    requires((std::is_reference_v<E> || (std::is_move_constructible_v<E> && std::is_move_assignable_v<E>)) &&
             !(std::is_trivially_move_constructible_v<E> &&
               (std::is_reference_v<E> || std::is_trivially_move_assignable_v<E>) &&
               std::is_trivially_destructible_v<E>))
{
    if (has_val_ && rhs.has_val_) {
        val_ = rhs.val_;
    } else if (!has_val_ && !rhs.has_val_) {
        unex_ = std::move(rhs.unex_);
    } else if (has_val_) {
        std::construct_at(std::addressof(unex_), std::move(rhs.unex_));
        has_val_ = false;
    } else {
        std::destroy_at(std::addressof(unex_));
        val_     = rhs.val_;
        has_val_ = true;
    }
    return *this;
}

//! \group ref-cvt-unexpected-assign
//! \constraints `is_constructible_v<E, const G&>` is `true` and
//! `is_assignable_v<E&, const G&>` is `true`.
//! \effects Makes `*this` hold the error of `e`, reinitializing `unex`
//! from `e` rather than assigning through it.
//! \returns `*this`.
template <class T, class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, const G&> && std::is_assignable_v<E&, const G&>)
constexpr expected<T&, E>& expected<T&, E>::operator=(const unexpected<G>& e) {
    if (!has_val_) {
        unex_.error() = e.error();
    } else {
        std::construct_at(std::addressof(unex_), e.error());
        has_val_ = false;
    }
    return *this;
}

//! \also ref-cvt-unexpected-assign
template <class T, class E>
template <class G>
    requires(!std::is_reference_v<E> && std::is_constructible_v<E, G> && std::is_assignable_v<E&, G>)
constexpr expected<T&, E>& expected<T&, E>::operator=(unexpected<G>&& e) {
    if (!has_val_) {
        unex_.error() = std::move(e).error();
    } else {
        std::construct_at(std::addressof(unex_), std::move(e).error());
        has_val_ = false;
    }
    return *this;
}

//! \group ref-cvt-unexpected-assign-ref
//! Let `GF` be `G&` for the first overload, `const G&` for the
//! second, `G` for the third and `const G` for the fourth. Let `r` be
//! `e` for the first two overloads and `std::move(e)` for the other two.
//! \constraints `E` is a reference type; `is_constructible_v<E, GF>`
//! is `true`; and `reference_constructs_from_temporary_v<E, GF>` is
//! `false`.
//! \effects Makes `unex` refer to the object that
//! `static_cast<E>(r.error())` refers to. The object `unex`
//! previously referred to, if any, is not accessed.
//! \ensures `has_value()` is `false`.
//! \returns `*this`.
//! \remarks When `E` is a reference type and the other constraints are
//! not met, each of these operators is defined as deleted.
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G&> &&
             !detail::reference_constructs_from_temporary_v<E, G&>)
constexpr expected<T&, E>& expected<T&, E>::operator=(unexpected<G>& e) noexcept {
    std::construct_at(std::addressof(unex_), e.error());
    has_val_ = false;
    return *this;
}

//! \also ref-cvt-unexpected-assign-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G&> &&
             !detail::reference_constructs_from_temporary_v<E, const G&>)
constexpr expected<T&, E>& expected<T&, E>::operator=(const unexpected<G>& e) noexcept {
    std::construct_at(std::addressof(unex_), e.error());
    has_val_ = false;
    return *this;
}

//! \also ref-cvt-unexpected-assign-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, G> &&
             !detail::reference_constructs_from_temporary_v<E, G>)
constexpr expected<T&, E>& expected<T&, E>::operator=(unexpected<G>&& e) noexcept {
    std::construct_at(std::addressof(unex_), std::move(e).error());
    has_val_ = false;
    return *this;
}

//! \also ref-cvt-unexpected-assign-ref
template <class T, class E>
template <class G>
    requires(std::is_reference_v<E> && std::is_constructible_v<E, const G> &&
             !detail::reference_constructs_from_temporary_v<E, const G>)
constexpr expected<T&, E>& expected<T&, E>::operator=(const unexpected<G>&& e) noexcept {
    std::construct_at(std::addressof(unex_), std::move(e).error());
    has_val_ = false;
    return *this;
}

//! \seebelow noexcept
//! \constraints `is_constructible_v<T&, U>` is `true` and
//! `reference_constructs_from_temporary_v<T&, U>` is `false`.
//! \effects Rebinds `*this` to refer to the object bound by `T& r =
//! std::forward<U>(u);`: if `has_value()` is `false`, destroys `unex`
//! first. Sets `val` to `addressof(r)` and `has_val` to `true`.
//! \returns `*val`.
template <class T, class E>
template <class U>
    requires(std::is_constructible_v<T&, U> && !detail::reference_constructs_from_temporary_v<T&, U>)
constexpr T& expected<T&, E>::emplace(U&& u) noexcept(std::is_nothrow_constructible_v<T&, U>) {
    T& r = std::forward<U>(u); // bind first: if it throws, the current state is left intact
    if (!has_val_) {
        std::destroy_at(std::addressof(unex_));
        has_val_ = true;
    }
    val_ = std::addressof(r);
    return *val_;
}

// \rSec3[expected.ref.swap]{Swap}

//! \seebelow noexcept
//! \effects Exchanges the states of `*this` and `rhs`. When both hold
//! values, exchanges `val` and `rhs.val` — the referenced objects are not
//! swapped. Otherwise behaves as the primary template's `swap` does for
//! the error.
//! \remarks The exception specification is equivalent to
//! `is_nothrow_move_constructible_v<E> && (is_reference_v<E> ||
//! is_nothrow_swappable_v<E>)`.
template <class T, class E>
constexpr void expected<T&, E>::swap(expected& rhs) noexcept(std::is_nothrow_move_constructible_v<E> &&
                                                             (std::is_reference_v<E> ||
                                                              std::is_nothrow_swappable_v<E>))
    requires((std::is_reference_v<E> || std::is_swappable_v<E>) && std::is_move_constructible_v<E>)
{
    if (has_val_ && rhs.has_val_) {
        std::swap(val_, rhs.val_);
    } else if (!has_val_ && !rhs.has_val_) {
        using std::swap;
        swap(unex_, rhs.unex_);
    } else if (has_val_) {
        // this has value (pointer), rhs has error
        T* tmp = val_;
        std::construct_at(std::addressof(unex_), std::move(rhs.unex_));
        std::destroy_at(std::addressof(rhs.unex_));
        rhs.val_     = tmp;
        has_val_     = false;
        rhs.has_val_ = true;
    } else {
        rhs.swap(*this);
    }
}

// \rSec3[expected.ref.obs]{Observers}

//! \expects `has_value()` is `true`.
//! \returns `val`.
//! \remarks This is a `const` member function that returns a non-`const`
//! `T*`; the constness of `*this` does not propagate to the referenced
//! object. For deep `const`, use `expected<const T&, E>`.
template <class T, class E>
constexpr T* expected<T&, E>::operator->() const noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return val_;
}

//! \expects `has_value()` is `true`.
//! \returns `*val`.
//! \remarks This is a `const` member function that returns a non-`const`
//! `T&`; the constness of `*this` does not propagate to the referenced
//! object. For deep `const`, use `expected<const T&, E>`.
template <class T, class E>
constexpr T& expected<T&, E>::operator*() const noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (!has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return *val_;
}

//! \group ref-obs-bool
//! \returns `has_val`.
template <class T, class E>
constexpr expected<T&, E>::operator bool() const noexcept {
    return has_val_;
}

//! \also ref-obs-bool
template <class T, class E>
constexpr bool expected<T&, E>::has_value() const noexcept {
    return has_val_;
}

//! \freestanding-deleted
//! \mandates `is_copy_constructible_v<error_value_type>` is `true`.
//! \returns `*val` if `has_value()` is `true`.
//! \throws `bad_expected_access(as_const(error()))` if `has_value()` is
//! `false`.
template <class T, class E>
constexpr T& expected<T&, E>::value() const& {
    static_assert(std::is_copy_constructible_v<error_value_type>, "value() requires is_copy_constructible_v<E>");
    if (!has_val_)
        throw bad_expected_access<error_value_type>(unex_.error());
    return *val_;
}

//! \freestanding-deleted
//! \mandates `is_copy_constructible_v<error_value_type>` is `true` and
//! `is_constructible_v<error_value_type,
//! decltype(std::move(unex).error())>` is `true`.
//! \returns `*val` if `has_value()` is `true`.
//! \throws `bad_expected_access(std::move(unex).error())` if `has_value()` is
//! `false`.
template <class T, class E>
constexpr T& expected<T&, E>::value() && {
    if constexpr (std::is_reference_v<E>) {
        static_assert(std::is_copy_constructible_v<error_value_type>, "value() requires E to be copy constructible");
    } else {
        static_assert(std::is_copy_constructible_v<error_value_type> && std::is_move_constructible_v<error_value_type>,
                      "value() && requires E be copy and move constructible");
    }
    if (!has_val_)
        throw bad_expected_access<error_value_type>(std::move(unex_).error());
    return *val_;
}

//! \group ref-obs-error-lval
//! \expects `has_value()` is `false`.
//! \returns `unex.error()`.
template <class T, class E>
constexpr const E& expected<T&, E>::error() const& noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return unex_.error();
}

//! \also ref-obs-error-lval
template <class T, class E>
constexpr E& expected<T&, E>::error() & noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return unex_.error();
}

//! \group ref-obs-error-rval
//! \expects `has_value()` is `false`.
//! \returns `std::move(unex).error()`.
template <class T, class E>
constexpr const E&& expected<T&, E>::error() const&& noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::move(unex_).error();
}

//! \also ref-obs-error-rval
template <class T, class E>
constexpr E&& expected<T&, E>::error() && noexcept {
#if defined(BEMAN_EXPECTED_HARDENED)
    if (has_val_)
        BEMAN_EXPECTED_TRAP();
#endif
    return std::move(unex_).error();
}

//! \mandates `is_convertible_v<T&, X>` and `is_convertible_v<U, X>` are
//! `true`.
//! \returns `has_value() ? static_cast<X>(*val) :
//! static_cast<X>(std::forward<U>(def))`. The result is an object, never a
//! reference.
template <class T, class E>
template <class U>
    requires(std::is_object_v<T> && !std::is_array_v<T>)
constexpr std::remove_cv_t<T> expected<T&, E>::value_or(U&& def) const {
    static_assert(detail::may_return_fallback<std::remove_cv_t<T>, U>,
                  "value_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    using X = std::remove_cv_t<T>;
    static_assert(std::is_convertible_v<T&, X>, "value_or requires T& convertible to remove_cv_t<T>");
    static_assert(std::is_convertible_v<U, X>, "value_or requires is_convertible_v<U, remove_cv_t<T>>");
    if (has_val_)
        return *val_;
    return static_cast<X>(std::forward<U>(def));
}

//! \returns `std::forward<G>(def)` if `has_value()` is `true`, `error()`
//! otherwise. The result is an object, never a reference.
template <class T, class E>
template <class G>
    requires(std::is_copy_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
             std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
constexpr typename expected<T&, E>::error_value_type expected<T&, E>::error_or(G&& def) const& {
    static_assert(detail::may_return_fallback<error_value_type, G>,
                  "error_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    if (!has_val_)
        return unex_.error();
    return static_cast<error_value_type>(std::forward<G>(def));
}

//! \returns `std::forward<G>(def)` if `has_value()` is `true`,
//! `std::move(unex).error()` otherwise. The result is an object, never a
//! reference.
template <class T, class E>
template <class G>
    requires(std::is_move_constructible_v<std::remove_cv_t<std::remove_reference_t<E>>> &&
             std::is_convertible_v<G, std::remove_cv_t<std::remove_reference_t<E>>>)
constexpr typename expected<T&, E>::error_value_type expected<T&, E>::error_or(G&& def) && {
    static_assert(detail::may_return_fallback<error_value_type, G>,
                  "error_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend");
    if (!has_val_)
        return std::move(unex_).error();
    return static_cast<error_value_type>(std::forward<G>(def));
}

// \rSec3[expected.ref.monadic]{Monadic operations}

//! \group ref-monadic-and-then-lval
//! \constraints `is_constructible_v<E, decltype(error())>` is `true`.
//! \mandates `U` is a specialization of `expected` and
//! `is_same_v<typename U::error_type, E>` is `true`.
//! \effects Equivalent to: `if (has_value()) return
//! invoke(std::forward<F>(f), *val); else return U(unexpect, error());`
//! \remarks The member templates `and_then`, `or_else`, `transform`, and
//! `transform_error` behave as specified for the primary template, with
//! one difference: the value is passed to the callable as `T&` for every
//! ref-qualification of `*this`. An rvalue `expected<T&, E>` does not pass
//! its referent as an rvalue; the object referred to is never moved from
//! by these operations.
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, E&>
constexpr auto expected<T&, E>::and_then(F&& f) & {
    using U = std::remove_cvref_t<std::invoke_result_t<F, T&>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f), *val_);
    return U(unexpect, unex_.error());
}

//! \group ref-monadic-and-then-rval
//! \constraints `is_constructible_v<E, decltype(std::move(unex).error())>` is
//! `true`.
//! \mandates `U` is a specialization of `expected` and
//! `is_same_v<typename U::error_type, E>` is `true`.
//! \effects Equivalent to: `if (has_value()) return
//! invoke(std::forward<F>(f), *val); else return U(unexpect,
//! std::move(unex).error());`
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, E&&>
constexpr auto expected<T&, E>::and_then(F&& f) && {
    using U = std::remove_cvref_t<std::invoke_result_t<F, T&>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f), *val_);
    return U(unexpect, std::move(unex_).error());
}

//! \also ref-monadic-and-then-lval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, const E&>
constexpr auto expected<T&, E>::and_then(F&& f) const& {
    using U = std::remove_cvref_t<std::invoke_result_t<F, T&>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f), *val_);
    return U(unexpect, unex_.error());
}

//! \also ref-monadic-and-then-rval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, const E&&>
constexpr auto expected<T&, E>::and_then(F&& f) const&& {
    using U = std::remove_cvref_t<std::invoke_result_t<F, T&>>;
    static_assert(detail::is_expected_specialization<U>::value,
                  "and_then: F must return a specialization of expected");
    static_assert(std::is_same_v<typename U::error_type, E>,
                  "and_then: F must return expected with the same error_type");
    if (has_val_)
        return std::invoke(std::forward<F>(f), *val_);
    return U(unexpect, std::move(unex_).error());
}

//! \group ref-monadic-or-else-lval
//! \mandates `G` is `expected<T&, X>` for some type `X`.
//! \effects Equivalent to: `if (has_value()) return G(*val); else return
//! invoke(std::forward<F>(f), error());`
template <class T, class E>
template <class F>
constexpr auto expected<T&, E>::or_else(F&& f) & {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<G, expected<T&, typename G::error_type>>,
                  "or_else: F must return expected<T&, X> for some X");
    if (has_val_)
        return G(*val_);
    return std::invoke(std::forward<F>(f), unex_.error());
}

//! \group ref-monadic-or-else-rval
//! \mandates `G` is `expected<T&, X>` for some type `X`.
//! `may-keep-from-rvalue<E, lends-error<G>>` is `true`.
//! \effects Equivalent to: `if (has_value()) return G(*val); else return
//! invoke(std::forward<F>(f), std::move(unex).error());`
template <class T, class E>
template <class F>
constexpr auto expected<T&, E>::or_else(F&& f) && {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::lends_error<G>>,
                  "or_else: on an rvalue expected whose error neither is a reference nor lends, F may not return an "
                  "expected whose error is lent; call or_else on an lvalue");
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<G, expected<T&, typename G::error_type>>,
                  "or_else: F must return expected<T&, X> for some X");
    if (has_val_)
        return G(*val_);
    return std::invoke(std::forward<F>(f), std::move(unex_).error());
}

//! \also ref-monadic-or-else-lval
template <class T, class E>
template <class F>
constexpr auto expected<T&, E>::or_else(F&& f) const& {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<G, expected<T&, typename G::error_type>>,
                  "or_else: F must return expected<T&, X> for some X");
    if (has_val_)
        return G(*val_);
    return std::invoke(std::forward<F>(f), unex_.error());
}

//! \also ref-monadic-or-else-rval
template <class T, class E>
template <class F>
constexpr auto expected<T&, E>::or_else(F&& f) const&& {
    using G = std::remove_cvref_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::lends_error<G>>,
                  "or_else: on an rvalue expected whose error neither is a reference nor lends, F may not return an "
                  "expected whose error is lent; call or_else on an lvalue");
    static_assert(detail::is_expected_specialization<G>::value, "or_else: F must return a specialization of expected");
    static_assert(std::is_same_v<G, expected<T&, typename G::error_type>>,
                  "or_else: F must return expected<T&, X> for some X");
    if (has_val_)
        return G(*val_);
    return std::invoke(std::forward<F>(f), std::move(unex_).error());
}

//! \group ref-monadic-transform-lval
//! Let `U` be `remove_cv_t<invoke_result_t<F, T&>>`.
//! \constraints `is_constructible_v<E, decltype(error())>` is `true`.
//! \mandates `U` is a valid value type for `expected`. If `is_void_v<U>` is
//! `false`, the declaration `U u(invoke(std::forward<F>(f), *val));` is
//! well-formed.
//! \effects If `has_value()` is `false`, returns `expected<U, E>(unexpect,
//! error())`. Otherwise, if `is_void_v<U>` is `false`, returns an `expected<U,
//! E>` object whose `has_val` member is `true` and `val` member is
//! direct-non-list-initialized with `invoke(std::forward<F>(f), *val)`; if `U`
//! is an lvalue reference type, `val` instead points to the object to which
//! the result of that invocation refers. Otherwise, evaluates
//! `invoke(std::forward<F>(f), *val)` and then returns `expected<U, E>()`.
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, E&>
constexpr auto expected<T&, E>::transform(F&& f) & {
    using U = std::remove_cv_t<std::invoke_result_t<F, T&>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f), *val_);
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, unex_.error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f), *val_));
        return expected<U, E>(unexpect, unex_.error());
    }
}

//! \group ref-monadic-transform-rval
//! Let `U` be `remove_cv_t<invoke_result_t<F, T&>>`.
//! \constraints `is_constructible_v<E, decltype(std::move(unex).error())>` is
//! `true`.
//! \mandates `U` is a valid value type for `expected`. If `is_void_v<U>` is
//! `false`, the declaration `U u(invoke(std::forward<F>(f), *val));` is
//! well-formed.
//! \effects If `has_value()` is `false`, returns `expected<U, E>(unexpect,
//! std::move(unex).error())`. Otherwise, if `is_void_v<U>` is `false`, returns
//! an `expected<U, E>` object whose `has_val` member is `true` and `val`
//! member is direct-non-list-initialized with `invoke(std::forward<F>(f),
//! *val)`; if `U` is an lvalue reference type, `val` instead points to the
//! object to which the result of that invocation refers. Otherwise, evaluates
//! `invoke(std::forward<F>(f), *val)` and then returns `expected<U, E>()`.
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, E&&>
constexpr auto expected<T&, E>::transform(F&& f) && {
    using U = std::remove_cv_t<std::invoke_result_t<F, T&>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f), *val_);
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, std::move(unex_).error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f), *val_));
        return expected<U, E>(unexpect, std::move(unex_).error());
    }
}

//! \also ref-monadic-transform-lval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, const E&>
constexpr auto expected<T&, E>::transform(F&& f) const& {
    using U = std::remove_cv_t<std::invoke_result_t<F, T&>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f), *val_);
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, unex_.error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f), *val_));
        return expected<U, E>(unexpect, unex_.error());
    }
}

//! \also ref-monadic-transform-rval
template <class T, class E>
template <class F>
    requires std::is_constructible_v<E, const E&&>
constexpr auto expected<T&, E>::transform(F&& f) const&& {
    using U = std::remove_cv_t<std::invoke_result_t<F, T&>>;
    if constexpr (!std::is_void_v<U>) {
        static_assert(!std::is_array_v<U>, "transform: U must not be an array type");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, std::in_place_t>, "transform: U must not be in_place_t");
        static_assert(!std::is_same_v<std::remove_cv_t<U>, unexpect_t>, "transform: U must not be unexpect_t");
        static_assert(!detail::is_unexpected_specialization<std::remove_cv_t<U>>::value,
                      "transform: U must not be a specialization of unexpected");
    }
    if constexpr (std::is_void_v<U>) {
        if (has_val_)
            std::invoke(std::forward<F>(f), *val_);
        if (has_val_)
            return expected<U, E>();
        return expected<U, E>(unexpect, std::move(unex_).error());
    } else {
        if (has_val_)
            return expected<U, E>(std::invoke(std::forward<F>(f), *val_));
        return expected<U, E>(unexpect, std::move(unex_).error());
    }
}

//! \group ref-monadic-transform-error-lval
//! \effects Equivalent to: `if (has_value()) return expected<T&, G>(*val);
//! else return expected<T&, G>(unexpect, invoke(std::forward<F>(f),
//! error()));`
template <class T, class E>
template <class F>
constexpr auto expected<T&, E>::transform_error(F&& f) & {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<T&, G>(*val_);
    return expected<T&, G>(unexpect, std::invoke(std::forward<F>(f), unex_.error()));
}

//! \group ref-monadic-transform-error-rval
//! \effects Equivalent to: `if (has_value()) return expected<T&, G>(*val);
//! else return expected<T&, G>(unexpect, invoke(std::forward<F>(f),
//! std::move(unex).error()));`
template <class T, class E>
template <class F>
constexpr auto expected<T&, E>::transform_error(F&& f) && {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::keeps_loan<G>>,
                  "transform_error: on an rvalue expected whose error neither is a reference nor lends, F may not "
                  "return a reference or a type that lends; call transform_error on an lvalue");
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<T&, G>(*val_);
    return expected<T&, G>(unexpect, std::invoke(std::forward<F>(f), std::move(unex_).error()));
}

//! \also ref-monadic-transform-error-lval
template <class T, class E>
template <class F>
constexpr auto expected<T&, E>::transform_error(F&& f) const& {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(error())>>;
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<T&, G>(*val_);
    return expected<T&, G>(unexpect, std::invoke(std::forward<F>(f), unex_.error()));
}

//! \also ref-monadic-transform-error-rval
template <class T, class E>
template <class F>
constexpr auto expected<T&, E>::transform_error(F&& f) const&& {
    using G = std::remove_cv_t<std::invoke_result_t<F, decltype(std::move(unex_).error())>>;
    static_assert(detail::may_keep_from_rvalue<E, detail::keeps_loan<G>>,
                  "transform_error: on an rvalue expected whose error neither is a reference nor lends, F may not "
                  "return a reference or a type that lends; call transform_error on an lvalue");
    static_assert(std::is_object_v<std::remove_reference_t<G>> && !std::is_rvalue_reference_v<G>,
                  "transform_error: G must be an object type or an lvalue reference to one");
    static_assert(!std::is_array_v<std::remove_reference_t<G>>, "transform_error: G must not be an array type");
    static_assert(std::is_same_v<G, std::remove_cv_t<G>>, "transform_error: G must not be cv-qualified");
    static_assert(!detail::is_unexpected_specialization<std::remove_cvref_t<G>>::value,
                  "transform_error: G must not be a specialization of unexpected");
    if (has_val_)
        return expected<T&, G>(*val_);
    return expected<T&, G>(unexpect, std::invoke(std::forward<F>(f), std::move(unex_).error()));
}

// \rSec3[expected.ref.eq]{Equality operators}

} // namespace expected
} // namespace beman

#undef BEMAN_EXPECTED_TRAP

#endif
