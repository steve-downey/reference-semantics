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

// A value result from a nullable that is not borrowed must be the payload's
// own type. Any other type R, such as string_view for a string payload, may
// refer into the payload, which an rvalue nullable destroys at the end of the
// full-expression. An lvalue nullable is borrowed, so R is unrestricted.
template <class R, class T>
inline constexpr bool value_result_cannot_outlive_v =
    borrowed_nullable<T> || std::is_same_v<R, std::remove_cvref_t<deref_t<T>>>;

// A type declares that it lends when destroying it leaves what it refers to
// alone: a borrowed range, or a borrowed nullable.
template <class X>
inline constexpr bool declares_lending_v =
    std::ranges::enable_borrowed_range<std::remove_cv_t<X>> || enable_borrowed_nullable<std::remove_cv_t<X>>;

// A result whose type declares that it lends may not be made from a fallback
// that is an rvalue of a class type that does not: string_view from a
// temporary string is a view into an object destroyed at the end of the
// full-expression. S is the fallback as forwarded: an lvalue reference, or a
// non-reference or rvalue reference for an rvalue. An rvalue of a non-class
// type owns nothing a handle could be made into.
template <class R, class S>
inline constexpr bool fallback_cannot_outlive_v =
    !declares_lending_v<R> || std::is_lvalue_reference_v<S> || !std::is_class_v<std::remove_cvref_t<S>> ||
    declares_lending_v<std::remove_cvref_t<S>>;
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
    static_assert(beman::free_value_or::detail::value_result_cannot_outlive_v<R, T>,
                  "value_or on an rvalue nullable that is not borrowed must return the payload type; name the "
                  "nullable or convert the alternative to the payload type");
    static_assert(beman::free_value_or::detail::fallback_cannot_outlive_v<R, U>,
                  "value_or's result type lends, and the alternative is a temporary that does not; name the "
                  "alternative or convert it to an owning type");
    return bool(m) ? static_cast<R>(*std::forward<T>(m)) : static_cast<R>(std::forward<U>(u));
}

template <beman::free_value_or::nullable T,
          class I,
          class R = std::common_type_t<beman::free_value_or::deref_t<T>, std::invoke_result_t<I>>>
constexpr auto beman::free_value_or::or_invoke(T&& m, I&& invocable) -> R {
    // R is a defaulted template parameter, so a caller can name it.
    static_assert(!std::is_reference_v<R>, "or_invoke requires a non-reference result type");
    static_assert(beman::free_value_or::detail::value_result_cannot_outlive_v<R, T>,
                  "or_invoke on an rvalue nullable that is not borrowed must return the payload type; name the "
                  "nullable or return the payload type from the invocable");
    static_assert(beman::free_value_or::detail::fallback_cannot_outlive_v<R, std::invoke_result_t<I>>,
                  "or_invoke's result type lends, and the invocable returns a temporary that does not; return an "
                  "lvalue or an owning type");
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
    static_assert(beman::free_value_or::detail::value_result_cannot_outlive_v<R, T>,
                  "or_construct on an rvalue nullable that is not borrowed must return the payload type; name the "
                  "nullable or leave Ret as the payload type");
    static_assert(beman::free_value_or::detail::explicitly_convertible_from_deref_v<R, T>,
                  "or_construct requires static_cast<R>(*m) to be well-formed");
    static_assert((beman::free_value_or::detail::fallback_cannot_outlive_v<R, Args> && ...),
                  "or_construct's result type lends, and an argument is a temporary that does not; name the "
                  "argument or construct an owning type");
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
    static_assert(beman::free_value_or::detail::value_result_cannot_outlive_v<R, T>,
                  "or_construct on an rvalue nullable that is not borrowed must return the payload type; name the "
                  "nullable or leave Ret as the payload type");
    static_assert(beman::free_value_or::detail::explicitly_convertible_from_deref_v<R, T>,
                  "or_construct requires static_cast<R>(*m) to be well-formed");
    // The initializer_list refers to an array that ends with the full-expression.
    static_assert(!beman::free_value_or::detail::declares_lending_v<R>,
                  "or_construct's result type lends, and an initializer_list's array is a temporary; construct an "
                  "owning type");
    static_assert((beman::free_value_or::detail::fallback_cannot_outlive_v<R, Args> && ...),
                  "or_construct's result type lends, and an argument is a temporary that does not; name the "
                  "argument or construct an owning type");
    return bool(m) ? static_cast<R>(*std::forward<T>(m)) : R(il, std::forward<Args>(args)...);
}

#undef BEMAN_FREE_VALUE_OR_DETAIL_HAS_STD_EXPECTED_HEADER

#endif // BEMAN_FREE_VALUE_OR_VALUE_OR_HPP
