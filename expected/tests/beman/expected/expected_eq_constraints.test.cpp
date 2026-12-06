// tests/beman/expected/expected_eq_constraints.test.cpp              -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Beman-only: the Constraints of the equality operators, [expected.object.eq],
// [expected.void.eq] and [expected.ref.eq].
//
// The working draft makes "the expression is well-formed and its result is
// convertible to bool" a Constraints element of every operator== of expected.
// An operand that cannot be compared therefore removes the operator from the
// overload set; it does not make the comparison ill-formed inside the body.
// [expected.un.eq] is Mandates and is not tested here.
//
// Each check is a concept, so CHECK / CHECK_FALSE reports a violated one by
// the test run instead of stopping the build.

#include <beman/expected/expected.hpp>

#include <catch2/catch_test_macros.hpp>

#include <concepts>
#include <string>

using namespace beman::expected;

// A named namespace, not an unnamed one: the comparison operators below are
// only ever named in unevaluated operands, and Clang warns that an internal
// function which is never emitted is not needed.
namespace eq_constraints_test {

// Has no operator== at all.
struct NoEq {
    int v;
};

// Compares, but the result is not convertible to bool.
struct NotBool {};
struct OddEq {
    int            v;
    friend NotBool operator==(const OddEq&, const OddEq&) { return {}; }
};

// Compares with int and not with itself.
struct EqInt {
    int         v;
    friend bool operator==(const EqInt& a, int b) { return a.v == b; }
};

// Converts to an expected, and is not one.
struct ToExpected {
    int v;
        operator expected<int, int>() const { return expected<int, int>(v); }
};

// Converts from anything. The value comparison must not ask whether an
// expected converts to it while its own constraints are being checked.
struct FromAnything {
    int v          = 0;
    FromAnything() = default;
    template <class U>
    FromAnything(const U&) {}
    friend bool operator==(const FromAnything& a, const FromAnything& b) { return a.v == b.v; }
};

template <class A, class B>
concept eq_with = requires(const A& a, const B& b) { a == b; };

template <class A, class B>
concept ne_with = requires(const A& a, const B& b) { a != b; };

// Both operand orders, and both operators. The reversed and the rewritten
// candidates come from the same declaration, so all four agree.
template <class A, class B>
concept compares = eq_with<A, B> && eq_with<B, A> && ne_with<A, B> && ne_with<B, A>;

template <class A, class B>
concept compares_not = !eq_with<A, B> && !eq_with<B, A> && !ne_with<A, B> && !ne_with<B, A>;

} // namespace eq_constraints_test

using namespace eq_constraints_test;

TEST_CASE("eq constraints: expected<T, E> with expected<T2, E2>", "[expected][eq][constraints]") {
    CHECK(compares<expected<int, int>, expected<int, int>>);
    CHECK(compares<expected<int, int>, expected<long, short>>);
    CHECK(compares<expected<std::string, int>, expected<const char*, long>>);

    // The value side cannot be compared.
    CHECK(compares_not<expected<NoEq, int>, expected<NoEq, int>>);
    CHECK(compares_not<expected<int, int>, expected<NoEq, int>>);
    CHECK(compares_not<expected<OddEq, int>, expected<OddEq, int>>);

    // The error side cannot be compared.
    CHECK(compares_not<expected<int, NoEq>, expected<int, NoEq>>);
    CHECK(compares_not<expected<int, int>, expected<int, NoEq>>);
    CHECK(compares_not<expected<int, OddEq>, expected<int, OddEq>>);

    // A value type against void: neither template's operator applies.
    CHECK(compares_not<expected<int, int>, expected<void, int>>);
}

TEST_CASE("eq constraints: expected<T, E> with a value", "[expected][eq][constraints]") {
    CHECK(compares<expected<int, int>, int>);
    CHECK(compares<expected<int, int>, long>);
    CHECK(compares<expected<std::string, int>, const char*>);
    CHECK(compares<expected<EqInt, int>, int>);

    CHECK(compares_not<expected<NoEq, int>, NoEq>);
    CHECK(compares_not<expected<NoEq, int>, int>);
    CHECK(compares_not<expected<OddEq, int>, OddEq>);
    CHECK(compares_not<expected<int, int>, NoEq>);

    // The error type does not enter into it.
    CHECK(compares<expected<int, NoEq>, int>);
}

TEST_CASE("eq constraints: expected<T, E> with unexpected<E2>", "[expected][eq][constraints]") {
    CHECK(compares<expected<int, int>, unexpected<int>>);
    CHECK(compares<expected<int, int>, unexpected<long>>);
    CHECK(compares<expected<int, std::string>, unexpected<const char*>>);

    CHECK(compares_not<expected<int, NoEq>, unexpected<NoEq>>);
    CHECK(compares_not<expected<int, NoEq>, unexpected<int>>);
    CHECK(compares_not<expected<int, int>, unexpected<NoEq>>);
    CHECK(compares_not<expected<int, OddEq>, unexpected<OddEq>>);

    // The value type does not enter into it.
    CHECK(compares<expected<NoEq, int>, unexpected<int>>);
}

TEST_CASE("eq constraints: expected<void, E>", "[expected][void][eq][constraints]") {
    CHECK(compares<expected<void, int>, expected<void, int>>);
    CHECK(compares<expected<void, int>, expected<void, long>>);
    CHECK(compares<expected<void, int>, unexpected<long>>);

    CHECK(compares_not<expected<void, NoEq>, expected<void, NoEq>>);
    CHECK(compares_not<expected<void, int>, expected<void, NoEq>>);
    CHECK(compares_not<expected<void, OddEq>, expected<void, OddEq>>);
    CHECK(compares_not<expected<void, NoEq>, unexpected<NoEq>>);
    CHECK(compares_not<expected<void, int>, unexpected<NoEq>>);

    // There is no comparison with a value.
    CHECK(compares_not<expected<void, int>, int>);
}

TEST_CASE("eq constraints: expected<void, E&>", "[expected][void][ref][eq][constraints]") {
    CHECK(compares<expected<void, int&>, expected<void, int&>>);
    CHECK(compares<expected<void, int&>, expected<void, long>>);
    CHECK(compares<expected<void, const int&>, unexpected<int&>>);
    CHECK(compares<expected<void, int&>, unexpected<int>>);

    CHECK(compares_not<expected<void, NoEq&>, expected<void, NoEq&>>);
    CHECK(compares_not<expected<void, NoEq&>, expected<void, NoEq>>);
    CHECK(compares_not<expected<void, NoEq&>, unexpected<NoEq&>>);
    CHECK(compares_not<expected<void, OddEq&>, unexpected<OddEq>>);
}

TEST_CASE("eq constraints: expected<T&, E>", "[expected][ref][eq][constraints]") {
    CHECK(compares<expected<int&, int>, expected<int&, int>>);
    CHECK(compares<expected<int&, int>, expected<const long&, short>>);
    // A handle against an owner.
    CHECK(compares<expected<int&, int>, expected<int, int>>);
    CHECK(compares<expected<const int&, int>, expected<long, long>>);
    CHECK(compares<expected<int&, int>, int>);
    CHECK(compares<expected<const std::string&, int>, const char*>);
    CHECK(compares<expected<int&, int>, unexpected<long>>);

    CHECK(compares_not<expected<NoEq&, int>, expected<NoEq&, int>>);
    CHECK(compares_not<expected<NoEq&, int>, expected<NoEq, int>>);
    CHECK(compares_not<expected<OddEq&, int>, expected<OddEq&, int>>);
    CHECK(compares_not<expected<int&, NoEq>, expected<int&, NoEq>>);
    CHECK(compares_not<expected<NoEq&, int>, NoEq>);
    CHECK(compares_not<expected<const OddEq&, int>, OddEq>);
    CHECK(compares_not<expected<int&, NoEq>, unexpected<NoEq>>);

    CHECK(compares<expected<int&, NoEq>, int>);
    CHECK(compares<expected<NoEq&, int>, unexpected<int>>);
    CHECK(compares_not<expected<int&, int>, expected<void, int>>);
}

TEST_CASE("eq constraints: expected<T, E&> and expected<T&, E&>", "[expected][ref][eq][constraints]") {
    CHECK(compares<expected<int, int&>, expected<int, int&>>);
    CHECK(compares<expected<int, int&>, expected<long, long>>);
    CHECK(compares<expected<int, const int&>, unexpected<int&>>);
    CHECK(compares<expected<int, int&>, unexpected<long>>);
    CHECK(compares<expected<int&, int&>, expected<int&, int&>>);
    CHECK(compares<expected<int&, int&>, expected<int, int>>);
    CHECK(compares<expected<int&, int&>, int>);
    CHECK(compares<expected<int&, int&>, unexpected<int&>>);

    CHECK(compares_not<expected<int, NoEq&>, expected<int, NoEq&>>);
    CHECK(compares_not<expected<int, NoEq&>, expected<int, NoEq>>);
    CHECK(compares_not<expected<int, NoEq&>, unexpected<NoEq&>>);
    CHECK(compares_not<expected<int, OddEq&>, unexpected<OddEq>>);
    CHECK(compares_not<expected<NoEq&, int&>, expected<NoEq&, int&>>);
    CHECK(compares_not<expected<int&, NoEq&>, expected<int&, NoEq&>>);
    CHECK(compares_not<expected<NoEq&, NoEq&>, NoEq>);
    CHECK(compares_not<expected<int&, NoEq&>, unexpected<NoEq&>>);

    CHECK(compares<expected<int, NoEq&>, int>);
    CHECK(compares<expected<NoEq, int&>, unexpected<int>>);
}

TEST_CASE("eq constraints: nested expected", "[expected][eq][constraints]") {
    using Inner = expected<int, int>;
    using Outer = expected<Inner, int>;

    CHECK(compares<Outer, Outer>);
    // The value comparison refuses a specialization of expected, so Outer with
    // Inner is the expected-with-expected operator: *outer is an Inner, which
    // compares with the int that *inner is.
    CHECK(compares<Outer, Inner>);
    CHECK(compares<Outer, unexpected<int>>);
    // *outer == 1 is Inner's value comparison.
    CHECK(compares<Outer, int>);
    CHECK(compares_not<Outer, NoEq>);

    CHECK(compares_not<expected<expected<NoEq, int>, int>, expected<expected<NoEq, int>, int>>);

    Outer a(std::in_place, 1);
    Outer b(std::in_place, 1);
    Outer c(std::in_place, unexpect, 1);
    Outer d(unexpect, 1);
    CHECK(a == b);
    CHECK(a != c);
    CHECK(c != d);
    CHECK(d == unexpected<int>(1));
}

TEST_CASE("eq constraints: a type that converts to expected", "[expected][eq][constraints]") {
    // T2 is deduced as ToExpected, and an int does not compare with one, so
    // the value comparison is not a candidate. Before it was constrained it
    // was the best one, and the comparison was ill-formed in its body. What
    // is left is the expected-with-expected operator, reversed: its first
    // parameter is not deduced, so the conversion applies to it.
    CHECK(compares<expected<int, int>, ToExpected>);
    CHECK_FALSE(eq_with<int, ToExpected>);

    expected<int, int> e(3);
    expected<int, int> u(unexpect, 3);
    ToExpected         t{3};
    CHECK(e == t);
    CHECK(t == e);
    CHECK(u != t);

    // The value comparison's own first parameter is deduced, so no
    // conversion reaches it.
    CHECK_FALSE(eq_with<ToExpected, int>);
}

TEST_CASE("eq constraints: a value type that converts from anything", "[expected][eq][constraints]") {
    using E = expected<FromAnything, int>;

    CHECK(compares<E, E>);
    CHECK(compares<E, FromAnything>);
    CHECK(compares<E, unexpected<int>>);
    // *x == 1 converts the int.
    CHECK(compares<E, int>);

    E a;
    E b;
    CHECK(a == b);
    CHECK(a == FromAnything());
    CHECK(a != unexpected<int>(1));
}
