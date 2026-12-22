// value_or.hpp                                                       -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef BEMAN_FREE_VALUE_OR_VALUE_OR_HPP
#define BEMAN_FREE_VALUE_OR_VALUE_OR_HPP

#ifndef BEMAN_FREE_VALUE_OR_INCLUDED_FROM_INTERFACE_UNIT
    #include <initializer_list>
    #include <iterator>
    // This monolithic reference implementation supplies specializations
    // normatively declared in the standard <optional> and <expected> headers.
    #include <optional>
    #include <ranges>
    #include <type_traits>
    #include <utility>
    #include <version>
    #if defined(__has_include) && __has_include(<expected>)
        #include <expected>
        #define BEMAN_FREE_VALUE_OR_DETAIL_HAS_STD_EXPECTED_HEADER 1
    #endif
#endif

namespace beman::free_value_or {

template <class T>
concept nullable = requires(const std::remove_reference_t<T>& t) {
    bool(t);
    *(t);
};

// As with borrowed_range, an lvalue is accepted regardless of its type: it
// is an object the caller named, and a reference into it is good for as long
// as that name is. That is a property of the call, not a lifetime guarantee:
// a const& parameter is an lvalue that may be bound to a temporary, and
// nothing here can follow the argument back through it.
//
// An rvalue nullable must opt in to promise that destroying the nullable
// does not invalidate the object produced by dereferencing it. The promise
// is about destruction only; it says nothing about which other operations
// (reset, emplace, assignment, being moved from) end a reference into an
// owning nullable.
template <class T>
inline constexpr bool enable_borrowed_nullable = false;

template <class T>
inline constexpr bool enable_borrowed_nullable<T*> = true;

template <class T>
inline constexpr bool enable_borrowed_nullable<std::optional<T&>> = true;

#if defined(BEMAN_FREE_VALUE_OR_DETAIL_HAS_STD_EXPECTED_HEADER) && defined(__cpp_lib_expected) && \
    __cpp_lib_expected >= 202202L
template <class T, class E>
inline constexpr bool enable_borrowed_nullable<std::expected<T&, E>> = true;
#endif

template <class T>
concept borrowed_nullable =
    nullable<T> && (std::is_lvalue_reference_v<T> || enable_borrowed_nullable<std::remove_cvref_t<T>>);

// The type *m yields, with the value category of the nullable carried
// through.  std::iter_reference_t always dereferences an lvalue; this does
// not, so an expiring owning nullable yields an expiring payload.
//
// For value-producing operations, operator* itself determines whether an
// rvalue nullable permits moving the payload: move only when dereference
// yields T&&. reference_or additionally requires borrowed_nullable because
// a T& result alone does not promise that destroying the wrapper preserves
// the referent (notably for owning smart pointers).
template <class T>
using deref_t = decltype(*std::declval<T>());

namespace detail {
// Polyfill for std::reference_constructs_from_temporary_v (P2255), a C++23
// library trait. Prefer the standard trait when the stdlib provides it;
// otherwise fall back to the __reference_constructs_from_temporary compiler
// builtin, which GCC and Clang expose independently of the standard version
// (so the dangling-reference checks below stay active at C++20 and on C++23
// stdlibs that predate the trait, e.g. libstdc++ < 13).
template <class To, class From>
inline constexpr bool reference_constructs_from_temporary_v =
#if defined(__cpp_lib_reference_from_temporary)
    std::reference_constructs_from_temporary_v<To, From>;
#elif defined(_MSC_VER)
    // MSVC has the intrinsic but does not report it through __has_builtin, which
    // covers only a fixed list; its own <type_traits> uses the intrinsic with no
    // version guard, so keying on _MSC_VER matches the STL shipped alongside.
    // It precedes the __has_builtin arm because MSVC's preprocessor warns
    // (C4067) on that line.
    __reference_constructs_from_temporary(To, From);
#elif defined(__has_builtin) && __has_builtin(__reference_constructs_from_temporary)
    __reference_constructs_from_temporary(To, From);
#else
    #error "no std::reference_constructs_from_temporary_v and no __reference_constructs_from_temporary builtin"
#endif

template <class To, class T>
inline constexpr bool explicitly_convertible_from_deref_v = requires { static_cast<To>(*std::declval<T>()); };

// A value result may itself be a handle, such as string_view for a string
// payload, and then refers into what it was made from. An rvalue nullable
// destroys its payload at the end of the full-expression, and a temporary
// fallback ends there too, so a result that lends is made only from a source
// that lends. A type declares that it lends when it is a borrowed range or a
// borrowed nullable. A pointer is a borrowed nullable, and lends.
template <class X>
inline constexpr bool lends_v =
    std::ranges::enable_borrowed_range<std::remove_cvref_t<X>> || enable_borrowed_nullable<std::remove_cvref_t<X>>;

// A result that keeps a loan, and is refused from a source that does not
// lend. A pointer lends, but a pointer result is left to convention: pointers
// are too common to refuse.
template <class R>
inline constexpr bool keeps_loan_v = !std::is_pointer_v<R> && lends_v<R>;

// The nullable lends its payload to the result: it is an lvalue, a borrowed
// nullable, or its payload itself lends.
template <class T>
inline constexpr bool owner_lends_v = borrowed_nullable<T> || lends_v<deref_t<T>>;

// A fallback lends to the result: it is an lvalue, not of class type, or of a
// type that lends.
template <class U>
inline constexpr bool fallback_lends_v =
    std::is_lvalue_reference_v<U> || !std::is_class_v<std::remove_cvref_t<U>> || lends_v<U>;
} // namespace detail

template <nullable T, class U, class R>
constexpr auto reference_or(T&& m, U&& u) -> R;

template <nullable T, class U, class R>
constexpr auto value_or(T&& m, U&& u) -> R;

template <nullable T, class I, class R>
constexpr auto or_invoke(T&& m, I&& invocable) -> R;

// R precedes the Args pack: MSVC (C3547) rejects a non-deduced template
// parameter that follows a function parameter pack, even when it is defaulted
// on the definition. R depends only on Ret and T, so it is safe before Args.
template <class Ret, nullable T, class R, class... Args>
constexpr R or_construct(T&& m, Args&&... args);

template <class Ret, nullable T, class E, class R, class... Args>
constexpr R or_construct(T&& m, std::initializer_list<E> il, Args&&... args);
} // namespace beman::free_value_or

template <beman::free_value_or::nullable T,
          class U,
          class R = std::common_reference_t<beman::free_value_or::deref_t<T>, U&&>>
constexpr auto beman::free_value_or::reference_or(T&& m, U&& u) -> R {
    static_assert(beman::free_value_or::borrowed_nullable<T>,
                  "reference_or requires an lvalue or borrowed nullable; name the nullable or use value_or for a "
                  "value result");
    // A non-reference common_reference materializes a new result object and
    // defeats this function's reference semantics.
    static_assert(std::is_reference_v<R>,
                  "reference_or requires common_reference_t to be a reference; use value_or for a value result");
    // Reject fallbacks/holders that would bind the returned reference to a
    // temporary. Uses the P2255 trait (polyfilled for C++20 above).
    static_assert(!beman::free_value_or::detail::reference_constructs_from_temporary_v<R, U>,
                  "reference_or alternative would bind the result to a temporary");
    // Stated on deref_t<T>, the type *std::forward<T>(m) yields. Stated on T&
    // it would name the nullable rather than its payload, and could never fire.
    static_assert(
        !beman::free_value_or::detail::reference_constructs_from_temporary_v<R, beman::free_value_or::deref_t<T>>,
        "reference_or dereferenced nullable would bind the result to a temporary");

    return bool(m) ? static_cast<R>(*std::forward<T>(m)) : static_cast<R>((U&&)u);
}

template <beman::free_value_or::nullable T,
          class U,
          class R = std::common_type_t<beman::free_value_or::deref_t<T>, U&&>>
constexpr auto beman::free_value_or::value_or(T&& m, U&& u) -> R {
    // R is a defaulted template parameter, so a caller can name it.
    static_assert(!std::is_reference_v<R>,
                  "value_or requires a non-reference result type; use reference_or for a reference result");
    static_assert(!beman::free_value_or::detail::keeps_loan_v<R> || beman::free_value_or::detail::owner_lends_v<T>,
                  "value_or: a result that lends may not be made from an rvalue nullable that does not lend; name the "
                  "nullable or return the payload type");
    static_assert(!beman::free_value_or::detail::keeps_loan_v<R> || beman::free_value_or::detail::fallback_lends_v<U>,
                  "value_or: a result that lends may not be made from a fallback that is an rvalue of class type and "
                  "does not lend; name the fallback");
    return bool(m) ? static_cast<R>(*std::forward<T>(m)) : static_cast<R>(std::forward<U>(u));
}

template <beman::free_value_or::nullable T,
          class I,
          class R = std::common_type_t<beman::free_value_or::deref_t<T>, std::invoke_result_t<I>>>
constexpr auto beman::free_value_or::or_invoke(T&& m, I&& invocable) -> R {
    // R is a defaulted template parameter, so a caller can name it.
    static_assert(!std::is_reference_v<R>, "or_invoke requires a non-reference result type");
    static_assert(
        !beman::free_value_or::detail::keeps_loan_v<R> || beman::free_value_or::detail::owner_lends_v<T>,
        "or_invoke: a result that lends may not be made from an rvalue nullable that does not lend; name the "
        "nullable or return the payload type");
    static_assert(!beman::free_value_or::detail::keeps_loan_v<R> ||
                      beman::free_value_or::detail::fallback_lends_v<std::invoke_result_t<I>>,
                  "or_invoke: a result that lends may not be made from an invocable that returns an rvalue of class "
                  "type that does not lend");
    return bool(m) ? static_cast<R>(*std::forward<T>(m)) : static_cast<R>(std::forward<I>(invocable)());
}

template <
    class Ret = void,
    beman::free_value_or::nullable T,
    class R = std::conditional_t<std::is_void_v<Ret>, std::remove_cvref_t<beman::free_value_or::deref_t<T>>, Ret>,
    class... Args>
constexpr R beman::free_value_or::or_construct(T&& m, Args&&... args) {
    static_assert(!std::is_reference_v<R>, "or_construct requires a non-reference result type");
    static_assert(std::is_constructible_v<R, Args...>, "or_construct requires is_constructible_v<R, Args...>");
    static_assert(beman::free_value_or::detail::explicitly_convertible_from_deref_v<R, T>,
                  "or_construct requires static_cast<R>(*m) to be well-formed");
    static_assert(!beman::free_value_or::detail::keeps_loan_v<R> || beman::free_value_or::detail::owner_lends_v<T>,
                  "or_construct: a result that lends may not be made from an rvalue nullable that does not lend; "
                  "name the nullable");
    static_assert(!beman::free_value_or::detail::keeps_loan_v<R> ||
                      (beman::free_value_or::detail::fallback_lends_v<Args> && ...),
                  "or_construct: a result that lends may not be made from an argument that is an rvalue of class "
                  "type and does not lend; name the argument");
    return bool(m) ? static_cast<R>(*std::forward<T>(m)) : R(std::forward<Args>(args)...);
}

template <
    class Ret = void,
    beman::free_value_or::nullable T,
    class E,
    class R = std::conditional_t<std::is_void_v<Ret>, std::remove_cvref_t<beman::free_value_or::deref_t<T>>, Ret>,
    class... Args>
constexpr R beman::free_value_or::or_construct(T&& m, std::initializer_list<E> il, Args&&... args) {
    static_assert(!std::is_reference_v<R>, "or_construct requires a non-reference result type");
    static_assert(std::is_constructible_v<R, std::initializer_list<E>&, Args...>,
                  "or_construct requires is_constructible_v<R, initializer_list<E>&, Args...>");
    static_assert(beman::free_value_or::detail::explicitly_convertible_from_deref_v<R, T>,
                  "or_construct requires static_cast<R>(*m) to be well-formed");
    static_assert(!beman::free_value_or::detail::keeps_loan_v<R> || beman::free_value_or::detail::owner_lends_v<T>,
                  "or_construct: a result that lends may not be made from an rvalue nullable that does not lend; "
                  "name the nullable");
    // The array behind an initializer_list ends with the caller's full-expression.
    static_assert(!beman::free_value_or::detail::keeps_loan_v<R>,
                  "or_construct: a result that lends may not be made from an initializer_list");
    return bool(m) ? static_cast<R>(*std::forward<T>(m)) : R(il, std::forward<Args>(args)...);
}

#undef BEMAN_FREE_VALUE_OR_DETAIL_HAS_STD_EXPECTED_HEADER

#endif // BEMAN_FREE_VALUE_OR_VALUE_OR_HPP
