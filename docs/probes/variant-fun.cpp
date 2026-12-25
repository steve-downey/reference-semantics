// docs/probes/variant-fun.cpp                                        -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Can R3's deleted twin go in variant's imaginary overload set FUN?
//
// FUN has one function per alternative, built per argument type the way
// libstdc++ builds it for P0608. For a reference alternative whose binding
// would materialize a temporary, three designs:
//
//   plain        the candidate is there and binds, and the referent dangles;
//   deleted      the candidate is there and deleted, as R3 deletes a twin;
//   constrained  the candidate is not there.
//
// The static_asserts state what GCC 16.2 and Clang 23.1 do, both at
// -std=c++26. Run with
//
//   g++-16 -std=c++26 -fsyntax-only docs/probes/variant-fun.cpp
//   clang++-23 -std=c++26 -fsyntax-only docs/probes/variant-fun.cpp
//
// What an ill-formed call reports is not visible to a requires-expression.
// It was read from the diagnostics: the deleted design reports an ambiguity
// wherever an owned alternative is also viable, and the deleted function's
// message only where the reference alternative is the sole candidate. The
// constrained design reports no matching function there. See "How FUN
// refuses a temporary" under Open points in docs/own-lend-give.md.

#include <cstddef>
#include <string>
#include <type_traits>
#include <utility>

enum class Design { plain, deleted, constrained };

template <class Ti, class T>
inline constexpr bool dangles = std::is_reference_v<Ti> && __reference_constructs_from_temporary(Ti, T);

template <std::size_t I>
struct Idx {
    static constexpr std::size_t value = I;
};

template <std::size_t I>
struct Never {}; // nothing converts to it

template <class Ti, std::size_t I, class T, Design D, bool Dangles = dangles<Ti, T>>
struct Fun {
    static Idx<I> F(Ti);
};
template <class Ti, std::size_t I, class T>
struct Fun<Ti, I, T, Design::deleted, true> {
    static Idx<I> F(Ti) = delete ("binds a temporary");
};
template <class Ti, std::size_t I, class T>
struct Fun<Ti, I, T, Design::constrained, true> {
    static Idx<I> F(Never<I>);
};

template <class T, Design D, class... Ts>
struct Set;
template <class T, Design D, class T0>
struct Set<T, D, T0> : Fun<T0, 0, T, D> {
    using Fun<T0, 0, T, D>::F;
};
template <class T, Design D, class T0, class T1>
struct Set<T, D, T0, T1> : Fun<T0, 0, T, D>, Fun<T1, 1, T, D> {
    using Fun<T0, 0, T, D>::F;
    using Fun<T1, 1, T, D>::F;
};

// The alternative FUN selects for an argument of type T, or -1 if the call is
// ill-formed: ambiguous, deleted, or with no candidate.
template <class T, Design D, class... Ts>
constexpr int selects() {
    if constexpr (requires { Set<T, D, Ts...>::F(std::declval<T>()); })
        return decltype(Set<T, D, Ts...>::F(std::declval<T>()))::value;
    else
        return -1;
}

template <class T, class... Ts>
constexpr bool all(int plain, int deleted, int constrained) {
    return selects<T, Design::plain, Ts...>() == plain && selects<T, Design::deleted, Ts...>() == deleted &&
           selects<T, Design::constrained, Ts...>() == constrained;
}

using std::string;

// An owned alternative beside the lent one. Deleting the candidate keeps it
// in the overload set, at the conversion rank it had, so the call stays
// ambiguous and the owned alternative cannot be chosen. Only the
// constrained design lets the owned alternative take what cannot be lent.
static_assert(all<int&, const long&, long>(-1, -1, 1));
static_assert(all<long, const long&, long>(-1, -1, 1));
static_assert(all<string, const string&, string>(-1, -1, 1));
static_assert(all<const char*&, const string&, string>(-1, -1, 1));

// An lvalue of the referenced type itself binds without a temporary. The
// call is ambiguous under every design: the ambiguity the model document
// already names, which needs in_place_type or in_place_index.
static_assert(all<long&, const long&, long>(-1, -1, -1));

// No owned alternative is viable. The plain design binds a temporary; the
// other two refuse. Only the deleted design refuses with a message.
static_assert(all<int&, const long&>(0, -1, -1));
static_assert(all<int&, const long&, string>(0, -1, -1));

int main() {}
