// beman/expected/bad_expected_access.hpp                             -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#ifndef BEMAN_EXPECTED_BAD_EXPECTED_ACCESS_HPP
#define BEMAN_EXPECTED_BAD_EXPECTED_ACCESS_HPP

#ifndef BEMAN_EXPECTED_INCLUDED_FROM_INTERFACE_UNIT
    #include <exception>
    #include <type_traits>
    #include <utility>
    #include <version>
#endif

#ifdef __cpp_lib_constexpr_exceptions
    #define BEMAN_EXPECTED_CONSTEXPR_EXCEPTION constexpr
#else
    #define BEMAN_EXPECTED_CONSTEXPR_EXCEPTION
#endif

/***
22.8.4 Class template bad_expected_access[expected.bad]

namespace std {
  template<class E>
  class bad_expected_access : public bad_expected_access<void> {
  public:
    constexpr explicit bad_expected_access(E);
    constexpr const char* what() const noexcept override;
    constexpr E& error() & noexcept;
    constexpr const E& error() const & noexcept;
    constexpr E&& error() && noexcept;
    constexpr const E&& error() const && noexcept;

  private:
    E unex;             // exposition only
  };
}
 */

namespace beman {
namespace expected {

template <class E>
class bad_expected_access;

// \rSec2[expected.bad.void]{Class template specialization `bad_expected_access<void>`}
template <>
class bad_expected_access<void> : public std::exception {
  protected:
    //! \omit default
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION bad_expected_access() noexcept = default;
    //! \omit default
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION bad_expected_access(const bad_expected_access&) noexcept = default;
    //! \omit default
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION bad_expected_access(bad_expected_access&&) noexcept = default;
    //! \omit default
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION bad_expected_access& operator=(const bad_expected_access&) noexcept = default;
    //! \omit default
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION bad_expected_access& operator=(bad_expected_access&&) noexcept = default;
    //! \omit default
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION ~bad_expected_access() = default;

  public:
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION const char* what() const noexcept override;
};

// bad_expected_access<void> out-of-line definitions

//! \returns An
//! \impldef{return value of \tcode{bad_expected_access<void>::what}}
//! \ntbs{}, which during constant evaluation is encoded with the ordinary
//! literal encoding\iref{lex.ccon}.
inline BEMAN_EXPECTED_CONSTEXPR_EXCEPTION const char* bad_expected_access<void>::what() const noexcept {
    return "bad expected access";
}

// \rSec2[expected.bad]{Class template `bad_expected_access`}
//! The class template `bad_expected_access` defines the type of objects
//! thrown as exceptions to report the situation where an attempt is made to
//! access the value of an `expected<T, E>` object for which `has_value()` is
//! `false`.
//!
//! \begin{note}
//! `value()` of an `expected` whose error type is an lvalue reference throws
//! a `bad_expected_access` of the referenced type, without its
//! cv-qualification, holding a copy of the error.
//! \end{note}
template <class E>
class bad_expected_access : public bad_expected_access<void> {
    static_assert(!std::is_reference_v<E>, "bad_expected_access<E> requires E not to be a reference type");

  public:
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION explicit bad_expected_access(E e);
    BEMAN_EXPECTED_CONSTEXPR_EXCEPTION const char* what() const noexcept override;
    constexpr E&                                   error() & noexcept;
    constexpr const E&                             error() const& noexcept;
    constexpr E&&                                  error() && noexcept;
    constexpr const E&&                            error() const&& noexcept;

  private:
    //! \expos
    E unex;
};

// bad_expected_access<E> out-of-line definitions

//! \effects Initializes `unex` with `std::move(e)`.
template <class E>
BEMAN_EXPECTED_CONSTEXPR_EXCEPTION bad_expected_access<E>::bad_expected_access(E e) : unex(std::move(e)) {}

//! \returns `unex`.
template <class E>
constexpr const E& bad_expected_access<E>::error() const& noexcept {
    return unex;
}

//! \also
template <class E>
constexpr E& bad_expected_access<E>::error() & noexcept {
    return unex;
}

//! \returns `std::move(unex)`.
template <class E>
constexpr E&& bad_expected_access<E>::error() && noexcept {
    return std::move(unex);
}

//! \also
template <class E>
constexpr const E&& bad_expected_access<E>::error() const&& noexcept {
    return std::move(unex);
}

//! \returns An
//! \impldef{return value of \tcode{bad_expected_access<E>::what}}
//! \ntbs{}, which during constant evaluation is encoded with the ordinary
//! literal encoding\iref{lex.ccon}.
template <class E>
BEMAN_EXPECTED_CONSTEXPR_EXCEPTION const char* bad_expected_access<E>::what() const noexcept {
    return "bad expected access";
}

} // namespace expected
} // namespace beman

#undef BEMAN_EXPECTED_CONSTEXPR_EXCEPTION

#endif
