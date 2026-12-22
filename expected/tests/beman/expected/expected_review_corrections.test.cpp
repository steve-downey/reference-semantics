// tests/beman/expected/expected_review_corrections.test.cpp            -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
//
// Regression tests for the PR #57 review corrections (findings F3-F7).
// F1/F2/F8 were addressed separately; the construction rule below is the
// Option-B resolution of F6 (accommodate the safe unexpected<E&> use case).

#include <beman/expected/expected.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <type_traits>
#include <utility>
#include <vector>

using namespace beman::expected;

namespace {
template <class Ex>
concept accepts_value_prvalue = requires { Ex(42); };

template <class Ex>
concept accepts_value_xvalue = requires(int& value) { Ex(std::move(value)); };

template <class Ex>
concept accepts_error_prvalue = requires { Ex(unexpect, 42); };

template <class Ex>
concept accepts_error_xvalue = requires(int& error) { Ex(unexpect, std::move(error)); };
} // namespace

// The type-level properties below are checked at runtime rather than with
// static_assert so that a violated rule is reported by the test run, with the
// offending specialization named, instead of stopping the build at the first
// failure and reporting nothing.

TEST_CASE("initializer-list error construction is unavailable for reference errors", "[ref][init-list]") {
    // Available for object errors, in all three class templates.
    CHECK(std::is_constructible_v<expected<int, std::vector<int>>, unexpect_t, std::initializer_list<int>>);
    CHECK(std::is_constructible_v<expected<void, std::vector<int>>, unexpect_t, std::initializer_list<int>>);
    CHECK(std::is_constructible_v<expected<int&, std::vector<int>>, unexpect_t, std::initializer_list<int>>);

    // Unavailable for reference errors: a reference cannot bind to a list.
    CHECK_FALSE(std::is_constructible_v<expected<int, const int&>, unexpect_t, std::initializer_list<int>>);
    CHECK_FALSE(std::is_constructible_v<expected<void, const int&>, unexpect_t, std::initializer_list<int>>);
    CHECK_FALSE(std::is_constructible_v<expected<int&, const int&>, unexpect_t, std::initializer_list<int>>);
}

TEST_CASE("dangling detection is type-based: prvalue and xvalue are both rejected", "[ref][dangling]") {
    // A forwarding constructor sees the same deduced type for a prvalue and an
    // xvalue, so rejecting one rejects the other.
    CHECK_FALSE(accepts_value_prvalue<expected<const int&, int>>);
    CHECK_FALSE(accepts_value_xvalue<expected<const int&, int>>);
    CHECK_FALSE(accepts_error_prvalue<expected<int, const int&>>);
    CHECK_FALSE(accepts_error_xvalue<expected<int, const int&>>);
    CHECK_FALSE(accepts_error_prvalue<expected<void, const int&>>);
    CHECK_FALSE(accepts_error_xvalue<expected<void, const int&>>);
    CHECK_FALSE(accepts_error_prvalue<expected<int&, const int&>>);
    CHECK_FALSE(accepts_error_xvalue<expected<int&, const int&>>);
}

TEST_CASE("reference-error assignment rebinds a pointer and is noexcept", "[ref][noexcept][assign]") {
    // The review of 2026-09-02 kept these specifications conservative: they
    // asked whether E is nothrow assignable, and a reference to const is
    // not assignable. Rule R6 of docs/reference-semantics.md reversed that.
    // The assignment rebinds the stored pointer, so only an owned value
    // beside it can make it throw.
    CHECK_FALSE(std::is_nothrow_copy_assignable_v<expected<std::string, const int&>>);
    CHECK(std::is_nothrow_move_assignable_v<expected<std::string, const int&>>);
    CHECK(std::is_nothrow_copy_assignable_v<expected<int, const int&>>);
    CHECK(std::is_nothrow_move_assignable_v<expected<int, const int&>>);
    CHECK(std::is_nothrow_copy_assignable_v<expected<void, const int&>>);
    CHECK(std::is_nothrow_move_assignable_v<expected<void, const int&>>);
    CHECK(std::is_nothrow_copy_assignable_v<expected<std::string&, const int&>>);
    CHECK(std::is_nothrow_move_assignable_v<expected<std::string&, const int&>>);
}

// =============================================================================
// F6 (Option B) — construction from unexpected<G> for reference E.
//
// Allowed when G is itself a reference (the source holds a reference to an
// external object, so binding E& cannot dangle). Deleted when G is a value
// type (referent lives inside the wrapper) or would drop const.
// =============================================================================

// Checked at runtime rather than with static_assert so that a violated rule is
// reported by the test run, with the offending specialization named, instead of
// stopping the build at the first failure and reporting nothing.
TEST_CASE("F6: construction from unexpected<G> is allowed only for reference G", "[ref][unexpected]") {
    // Allowed: reference G, across all three specializations.
    CHECK(std::is_constructible_v<expected<void, int&>, unexpected<int&>>);
    CHECK(std::is_constructible_v<expected<int, int&>, unexpected<int&>>);
    CHECK(std::is_constructible_v<expected<int&, int&>, unexpected<int&>>);

    // Allowed: binding a more-const reference (const int& <- int&).
    CHECK(std::is_constructible_v<expected<void, const int&>, unexpected<int&>>);
    CHECK(std::is_constructible_v<expected<int, const int&>, unexpected<int&>>);

    // Deleted: value G would dangle once a temporary unexpected is destroyed.
    CHECK_FALSE(std::is_constructible_v<expected<void, int&>, unexpected<int>>);
    CHECK_FALSE(std::is_constructible_v<expected<int, int&>, unexpected<int>>);
    CHECK_FALSE(std::is_constructible_v<expected<int&, int&>, unexpected<int>>);

    // Deleted: dropping const (int& <- const int&) is not constructible.
    CHECK_FALSE(std::is_constructible_v<expected<void, int&>, unexpected<const int&>>);
    CHECK_FALSE(std::is_constructible_v<expected<int, int&>, unexpected<const int&>>);

    // Value-E construction is unaffected.
    CHECK(std::is_constructible_v<expected<int, std::string>, unexpected<std::string>>);
}

TEST_CASE("reference-error construction from unexpected<E&> binds an external object", "[ref][unexpected]") {
    int err = 41;

    // A temporary unexpected<int&> is fine: it only holds a pointer to err.
    expected<void, int&> a{unexpected<int&>(err)};
    expected<int, int&>  b{unexpected<int&>(err)};
    expected<int&, int&> c{unexpected<int&>(err)};

    REQUIRE(&a.error() == &err);
    REQUIRE(&b.error() == &err);
    REQUIRE(&c.error() == &err);

    err = 99; // mutating the external object is visible through the stored reference
    REQUIRE(a.error() == 99);
    REQUIRE(b.error() == 99);
    REQUIRE(c.error() == 99);
}

// Rebinding assignment from unexpected<E&> — allowed for reference E only when G is a reference
// (rebinds the error pointer to an external object; never dangles). Value G and const-drop make
// the assignment ill-formed; that trait is checked at runtime here, mirroring construction.
TEST_CASE("F6: rebinding assignment from unexpected<G> is allowed only for reference G", "[ref][unexpected][assign]") {
    CHECK(std::is_assignable_v<expected<void, int&>&, unexpected<int&>>);
    CHECK(std::is_assignable_v<expected<int, int&>&, unexpected<int&>>);
    CHECK(std::is_assignable_v<expected<int&, int&>&, unexpected<int&>>);
    CHECK(std::is_assignable_v<expected<int, const int&>&, unexpected<int&>>);       // more-const OK
    CHECK_FALSE(std::is_assignable_v<expected<int, int&>&, unexpected<int>>);        // value G: deleted
    CHECK_FALSE(std::is_assignable_v<expected<int, int&>&, unexpected<const int&>>); // const drop: no overload
}

TEST_CASE("rebinding assignment from unexpected<E&> repoints the error reference", "[ref][unexpected][assign]") {
    int g1 = 1, g2 = 2;

    SECTION("error -> error rebind (expected<int, int&>)") {
        expected<int, int&> e{unexpect, g1};
        e = unexpected<int&>(g2);
        REQUIRE(&e.error() == &g2); // rebound to g2
        REQUIRE(g1 == 1);           // previously-referenced object untouched
        g2 = 42;
        REQUIRE(e.error() == 42); // sees the new referent
    }
    SECTION("value -> error transition (expected<int, int&>)") {
        expected<int, int&> e{7};
        e = unexpected<int&>(g2);
        REQUIRE_FALSE(e.has_value());
        REQUIRE(&e.error() == &g2);
    }
    SECTION("both references (expected<int&, int&>)") {
        int                  target = 5;
        expected<int&, int&> e{target};
        e = unexpected<int&>(g2);
        REQUIRE_FALSE(e.has_value());
        REQUIRE(&e.error() == &g2);
    }
    SECTION("void value (expected<void, int&>)") {
        expected<void, int&> e{}; // value state
        e = unexpected<int&>(g2);
        REQUIRE_FALSE(e.has_value());
        REQUIRE(&e.error() == &g2);
    }
}

// The const& constructor and assignment overloads are separate from the &&
// overloads exercised above. For reference E they behave identically — the
// stored reference is rebound to the source's external referent either way —
// but they are only selected when the source unexpected is an lvalue.

TEST_CASE("reference-error construction from a const unexpected<E&> lvalue", "[ref][unexpected]") {
    int                    err = 41;
    const unexpected<int&> u(err);

    expected<void, int&> a{u};
    expected<int, int&>  b{u};
    expected<int&, int&> c{u};

    REQUIRE(&a.error() == &err);
    REQUIRE(&b.error() == &err);
    REQUIRE(&c.error() == &err);

    err = 99;
    REQUIRE(a.error() == 99);
    REQUIRE(b.error() == 99);
    REQUIRE(c.error() == 99);
}

TEST_CASE("rebinding assignment from a const unexpected<E&> lvalue", "[ref][unexpected][assign]") {
    int                    g1 = 1, g2 = 2;
    const unexpected<int&> u(g2);

    SECTION("error -> error rebind (expected<int, int&>)") {
        expected<int, int&> e{unexpect, g1};
        e = u;
        REQUIRE(&e.error() == &g2);
        REQUIRE(g1 == 1); // previously-referenced object untouched
    }
    SECTION("value -> error transition (expected<int, int&>)") {
        expected<int, int&> e{7};
        e = u;
        REQUIRE_FALSE(e.has_value());
        REQUIRE(&e.error() == &g2);
    }
    SECTION("both references (expected<int&, int&>)") {
        int                  target = 5;
        expected<int&, int&> e{target};
        e = u;
        REQUIRE_FALSE(e.has_value());
        REQUIRE(&e.error() == &g2);
    }
    SECTION("void value (expected<void, int&>)") {
        expected<void, int&> e{};
        e = u;
        REQUIRE_FALSE(e.has_value());
        REQUIRE(&e.error() == &g2);
    }
}

// =============================================================================
// F4 / F5 — value constructor and emplace are noexcept only when the reference
// bind cannot throw, so a throwing conversion propagates instead of terminating.
// =============================================================================

namespace {
struct ThrowingRef {
    operator int&() const { throw 42; }
};
} // namespace

TEST_CASE("F4/F5: value construction is noexcept only when the reference bind cannot throw", "[ref][noexcept]") {
    CHECK(std::is_nothrow_constructible_v<expected<int&, int>, int&>);
    CHECK_FALSE(std::is_nothrow_constructible_v<expected<int&, int>, ThrowingRef>);
}

TEST_CASE("value constructor propagates a throwing reference conversion", "[ref][noexcept]") {
    int caught = 0;
    try {
        expected<int&, int> e{ThrowingRef{}};
        (void)e;
    } catch (int v) {
        caught = v;
    }
    REQUIRE(caught == 42);
}

TEST_CASE("emplace propagates a throwing reference conversion", "[ref][emplace][noexcept]") {
    int                 target = 5;
    expected<int&, int> e{target};
    int                 caught = 0;
    try {
        e.emplace(ThrowingRef{});
    } catch (int v) {
        caught = v;
    }
    REQUIRE(caught == 42);
    REQUIRE(e.has_value()); // still holds the original value; emplace did not corrupt state
    REQUIRE(&e.value() == &target);
}

// =============================================================================
// F3 — assignment that rebinds through a throwing conversion must leave the
// error state intact and destroy the error exactly once (no double-destroy).
// =============================================================================

namespace {
int g_dtor_count = 0;
struct CountingErr {
    int value;
    explicit CountingErr(int v) : value(v) {}
    CountingErr(const CountingErr&) = default;
    ~CountingErr() { ++g_dtor_count; }
};
} // namespace

TEST_CASE("throwing rebind assignment does not double-destroy the error", "[ref][assign][exception-safety]") {
    CountingErr seed{7};
    int         caught = 0;
    {
        expected<int&, CountingErr> e{unexpect, seed};
        g_dtor_count = 0; // count only destructions of e's stored error from here on
        try {
            e = ThrowingRef{}; // was-error branch: rebind throws
        } catch (int v) {
            caught = v;
        }
        REQUIRE(caught == 42);
        REQUIRE_FALSE(e.has_value()); // error state preserved
        REQUIRE(e.error().value == 7);
        REQUIRE(g_dtor_count == 0); // not destroyed yet
    }
    REQUIRE(g_dtor_count == 1); // destroyed exactly once, at end of scope
}

// =============================================================================
// F7 — error_or is SFINAE-friendly (constraints in a requires-clause, not a
// runtime static_assert).
// =============================================================================

namespace {
template <class Ex, class Arg>
concept has_error_or = requires(Ex e, Arg a) { e.error_or(a); };
struct NotConvertible {};
} // namespace

TEST_CASE("F7: error_or is SFINAE-friendly", "[ref][error_or]") {
    CHECK(has_error_or<expected<int&, std::string>&, const char*>);
    CHECK_FALSE(has_error_or<expected<int&, std::string>&, NotConvertible>);
}

// =============================================================================
// Shallow conversion — converting from an rvalue reference-holding expected to a
// value-holding expected must NOT move-steal the external referent (the value
// category comes from the shallow accessor, via *std::move(rhs), not a naked
// std::move of the referent). Mirrors optional<T&>'s behavior.
// =============================================================================

TEST_CASE("converting from an rvalue reference expected does not steal the referent", "[ref][convert][shallow]") {
    SECTION("value side: expected<string,int> <- expected<string&,int>&&") {
        std::string                 s = "bar";
        expected<std::string&, int> r{s};
        expected<std::string, int>  o{std::move(r)};
        REQUIRE(s == "bar"); // referent untouched (copied, not moved)
        REQUIRE(o.value() == "bar");
    }
    SECTION("value side, assignment") {
        std::string                 s = "bar";
        expected<std::string&, int> r{s};
        expected<std::string, int>  o{std::in_place, "x"};
        o = std::move(r);
        REQUIRE(s == "bar");
        REQUIRE(o.value() == "bar");
    }
    SECTION("error side: expected<int,string> <- expected<int,string&>&&") {
        std::string                 s = "bar";
        expected<int, std::string&> r{unexpect, s};
        expected<int, std::string>  o{std::move(r)};
        REQUIRE(s == "bar");
        REQUIRE(o.error() == "bar");
    }
}

TEST_CASE("constructing/assigning a value error from unexpected<E&> does not steal the referent",
          "[unexpected][convert][shallow]") {
    SECTION("construction") {
        std::string                s = "bar";
        expected<int, std::string> o{unexpected<std::string&>(s)};
        REQUIRE(s == "bar"); // external referent copied, not moved
        REQUIRE(o.error() == "bar");
    }
    SECTION("assignment") {
        std::string                s = "bar";
        expected<int, std::string> o{unexpect, "x"};
        o = unexpected<std::string&>(s);
        REQUIRE(s == "bar");
        REQUIRE(o.error() == "bar");
    }
}

TEST_CASE("constructing a value error from an rvalue unexpected<E> still moves", "[unexpected][move]") {
    unexpected<std::string>    u{"baz"};
    expected<int, std::string> o{std::move(u)};
    REQUIRE(u.error().empty()); // owned error genuinely moved out
    REQUIRE(o.error() == "baz");
}

TEST_CASE("converting from an rvalue value expected still moves", "[convert][move]") {
    SECTION("value side") {
        expected<std::string, int> a{std::in_place, "bar"};
        expected<std::string, int> b{std::move(a)};
        REQUIRE(a.value().empty()); // genuinely moved-from
        REQUIRE(b.value() == "bar");
    }
    SECTION("error side") {
        expected<int, std::string> a{unexpect, "baz"};
        expected<int, std::string> b{std::move(a)};
        REQUIRE(a.error().empty());
        REQUIRE(b.error() == "baz");
    }
}

// =============================================================================
// The same guarantee for the rvalue observers and monadic operations: an rvalue
// expected with a reference error moves the holder, std::move(unex).error(), and
// never the referent, which it does not own. Each case is paired with the
// value-E behavior, where the error is owned and is moved.
// =============================================================================

TEST_CASE("rvalue error_or does not steal a referenced error", "[ref_e][observers][shallow]") {
    SECTION("expected<T, E&>") {
        std::string                 s = "bar";
        expected<int, std::string&> e{unexpect, s};
        std::string                 got = std::move(e).error_or(std::string("x"));
        REQUIRE(s == "bar"); // copied, not moved
        REQUIRE(got == "bar");
    }
    SECTION("expected<void, E&>") {
        std::string                  s = "bar";
        expected<void, std::string&> e{unexpect, s};
        std::string                  got = std::move(e).error_or(std::string("x"));
        REQUIRE(s == "bar");
        REQUIRE(got == "bar");
    }
    SECTION("expected<T&, E&>") {
        std::string                  s = "bar";
        expected<int&, std::string&> e{unexpect, s};
        std::string                  got = std::move(e).error_or(std::string("x"));
        REQUIRE(s == "bar");
        REQUIRE(got == "bar");
    }
    SECTION("an owned error is still moved") {
        expected<int, std::string> e{unexpect, "baz"};
        std::string                got = std::move(e).error_or(std::string("x"));
        REQUIRE(e.error().empty());
        REQUIRE(got == "baz");
    }
}

TEST_CASE("rvalue value() does not steal a referenced error into the exception", "[ref_e][observers][shallow]") {
    SECTION("expected<T, E&>") {
        std::string                 s = "bar";
        expected<int, std::string&> e{unexpect, s};
        try {
            (void)std::move(e).value();
            FAIL("value() must throw");
        } catch (const bad_expected_access<std::string>& ex) {
            REQUIRE(ex.error() == "bar");
        }
        REQUIRE(s == "bar");
    }
    SECTION("expected<void, E&>") {
        std::string                  s = "bar";
        expected<void, std::string&> e{unexpect, s};
        try {
            std::move(e).value();
            FAIL("value() must throw");
        } catch (const bad_expected_access<std::string>& ex) {
            REQUIRE(ex.error() == "bar");
        }
        REQUIRE(s == "bar");
    }
}

TEST_CASE("rvalue or_else and transform_error pass a referenced error as an lvalue", "[ref_e][monadic][shallow]") {
    SECTION("or_else, expected<T, E&>") {
        std::string                 s = "bar";
        expected<int, std::string&> e{unexpect, s};
        auto                        r = std::move(e).or_else([](auto&& x) -> expected<int, std::string&> {
            static_assert(std::is_same_v<decltype(x), std::string&>);
            return expected<int, std::string&>(unexpect, x);
        });
        REQUIRE(s == "bar");
        REQUIRE(&r.error() == &s);
    }
    SECTION("or_else, const rvalue") {
        std::string                       s = "bar";
        const expected<int, std::string&> e{unexpect, s};
        auto                              r = std::move(e).or_else([](auto&& x) -> expected<int, std::string&> {
            static_assert(std::is_same_v<decltype(x), std::string&>);
            return expected<int, std::string&>(unexpect, x);
        });
        REQUIRE(s == "bar");
        REQUIRE(&r.error() == &s);
    }
    SECTION("or_else, expected<void, E&>") {
        std::string                  s = "bar";
        expected<void, std::string&> e{unexpect, s};
        auto                         r = std::move(e).or_else([](auto&& x) -> expected<void, std::string&> {
            static_assert(std::is_same_v<decltype(x), std::string&>);
            return expected<void, std::string&>(unexpect, x);
        });
        REQUIRE(s == "bar");
        REQUIRE(&r.error() == &s);
    }
    SECTION("transform_error, a callable that would move from an rvalue") {
        std::string                 s = "bar";
        expected<int, std::string&> e{unexpect, s};
        auto                        r = std::move(e).transform_error([](auto&& x) {
            static_assert(std::is_same_v<decltype(x), std::string&>);
            return std::string(std::forward<decltype(x)>(x));
        });
        REQUIRE(s == "bar");
        REQUIRE(r.error() == "bar");
    }
    SECTION("transform_error, expected<T&, E&>") {
        std::string                  s = "bar";
        expected<int&, std::string&> e{unexpect, s};
        auto                         r = std::move(e).transform_error([](auto&& x) {
            static_assert(std::is_same_v<decltype(x), std::string&>);
            return std::string(std::forward<decltype(x)>(x));
        });
        REQUIRE(s == "bar");
        REQUIRE(r.error() == "bar");
    }
    SECTION("an owned error is still passed as an rvalue") {
        expected<int, std::string> e{unexpect, "baz"};
        auto                       r = std::move(e).transform_error([](auto&& x) {
            static_assert(std::is_same_v<decltype(x), std::string&&>);
            return std::string(std::forward<decltype(x)>(x));
        });
        REQUIRE(e.error().empty());
        REQUIRE(r.error() == "baz");
    }
}

TEST_CASE("rvalue and_then and transform rebind a referenced error", "[ref_e][monadic][shallow]") {
    SECTION("and_then") {
        std::string                 s = "bar";
        expected<int, std::string&> e{unexpect, s};
        auto                        r = std::move(e).and_then([](int&&) { return expected<long, std::string&>(1L); });
        REQUIRE(s == "bar");
        REQUIRE(&r.error() == &s);
    }
    SECTION("transform") {
        std::string                 s = "bar";
        expected<int, std::string&> e{unexpect, s};
        auto                        r = std::move(e).transform([](int&&) { return 1L; });
        REQUIRE(s == "bar");
        REQUIRE(&r.error() == &s);
    }
}

// =============================================================================
// A deleted constructor template that takes a forwarding reference deduces the
// class itself from a const rvalue of the same type. Its constraint then asked
// whether a temporary of the referent type could be made from the class, which
// under gcc depends on itself: copying from a const rvalue was a hard error and
// not a copy. The deleted overloads now carry the enabled overload's guards.
// =============================================================================

static_assert(std::is_constructible_v<expected<std::string&, int>, const expected<std::string&, int>&&>);
static_assert(std::is_constructible_v<expected<const std::string&, int>, const expected<std::string&, int>&&>);
static_assert(
    std::is_constructible_v<expected<std::string&, std::string&>, const expected<std::string&, std::string&>&&>);
static_assert(std::is_constructible_v<unexpected<std::string&>, const unexpected<std::string&>&&>);
// The guard does not reopen what the overload is there to delete.
static_assert(!std::is_constructible_v<expected<const std::string&, int>, std::string>);
static_assert(!std::is_constructible_v<expected<const std::string&, int>, const char*>);
static_assert(!std::is_constructible_v<unexpected<const std::string&>, std::string>);

TEST_CASE("copying a reference expected from a const rvalue of its own type rebinds", "[ref][cons][shallow]") {
    SECTION("expected<T&, E>") {
        std::string                       s = "bar";
        const expected<std::string&, int> c{s};
        expected<std::string&, int>       d{std::move(c)};
        REQUIRE(&*d == &s);
        REQUIRE(s == "bar");
    }
    SECTION("unexpected<E&>") {
        std::string                    s = "bar";
        const unexpected<std::string&> c{s};
        unexpected<std::string&>       d{std::move(c)};
        REQUIRE(&d.error() == &s);
        REQUIRE(s == "bar");
    }
    SECTION("expected<T, E&>, through its unexpected<E&>") {
        std::string                       s = "bar";
        const expected<int, std::string&> c{unexpect, s};
        expected<int, std::string&>       d{std::move(c)};
        REQUIRE(&d.error() == &s);
        REQUIRE(s == "bar");
    }
}

// =============================================================================
// transform and transform_error leave the callable's result type a reference
// when it is one: remove_cv_t does not strip it. As optional<T>::transform
// yields an optional<U&>, a callable that returns an lvalue reference yields an
// expected that refers to the same object. An rvalue reference is rejected.
// On an rvalue whose side the callable reads is owned, a reference result is
// rejected too; from an rvalue handle it is kept.
// =============================================================================

TEST_CASE("transform with a callable returning an lvalue reference yields expected<U&, E>", "[monadic][ref]") {
    std::string target = "target";
    SECTION("primary") {
        expected<int, int> e{1};
        auto               r = e.transform([&](int&) -> std::string& { return target; });
        static_assert(std::is_same_v<decltype(r), expected<std::string&, int>>);
        REQUIRE(&*r == &target);
    }
    SECTION("primary, const result") {
        // On an rvalue owner the reference result is refused, even to an
        // object outside the value, since the operation cannot tell the two
        // apart: see expected_transform_reference_rvalue_fail.
        expected<int, int> e{1};
        auto               r = e.transform([&](int&) -> const std::string& { return target; });
        static_assert(std::is_same_v<decltype(r), expected<const std::string&, int>>);
        REQUIRE(&*r == &target);
    }
    SECTION("const result from an rvalue handle") {
        expected<std::string&, int> e{target};
        auto                        r = std::move(e).transform([](std::string& s) -> const std::string& { return s; });
        static_assert(std::is_same_v<decltype(r), expected<const std::string&, int>>);
        REQUIRE(&*r == &target);
    }
    SECTION("void") {
        expected<void, int> e;
        auto                r = e.transform([&]() -> std::string& { return target; });
        static_assert(std::is_same_v<decltype(r), expected<std::string&, int>>);
        REQUIRE(&*r == &target);
    }
    SECTION("reference specialization") {
        expected<std::string&, int> e{target};
        auto                        r = e.transform([](std::string& s) -> std::string& { return s; });
        static_assert(std::is_same_v<decltype(r), expected<std::string&, int>>);
        REQUIRE(&*r == &target);
    }
    SECTION("the error passes through") {
        expected<int, int> e{unexpect, 7};
        auto               r = e.transform([&](int&) -> std::string& { return target; });
        REQUIRE(!r.has_value());
        REQUIRE(r.error() == 7);
    }
}

TEST_CASE("transform_error with a callable returning an lvalue reference yields expected<T, G&>", "[monadic][ref_e]") {
    std::string target = "target";
    SECTION("primary") {
        expected<int, int> e{unexpect, 1};
        auto               r = e.transform_error([&](int&) -> std::string& { return target; });
        static_assert(std::is_same_v<decltype(r), expected<int, std::string&>>);
        REQUIRE(&r.error() == &target);
    }
    SECTION("primary, const result") {
        // On an rvalue owner the reference result is refused, even to an
        // object outside the error, since the operation cannot tell the two
        // apart: see expected_transform_error_reference_rvalue_fail.
        expected<int, int> e{unexpect, 1};
        auto               r = e.transform_error([&](int&) -> const std::string& { return target; });
        static_assert(std::is_same_v<decltype(r), expected<int, const std::string&>>);
        REQUIRE(&r.error() == &target);
    }
    SECTION("const result from an rvalue whose error is lent") {
        expected<int, std::string&> e{unexpect, target};
        auto r = std::move(e).transform_error([](std::string& s) -> const std::string& { return s; });
        static_assert(std::is_same_v<decltype(r), expected<int, const std::string&>>);
        REQUIRE(&r.error() == &target);
    }
    SECTION("void") {
        expected<void, int> e{unexpect, 1};
        auto                r = e.transform_error([&](int&) -> std::string& { return target; });
        static_assert(std::is_same_v<decltype(r), expected<void, std::string&>>);
        REQUIRE(&r.error() == &target);
    }
    SECTION("reference specialization") {
        int                 v = 3;
        expected<int&, int> e{unexpect, 1};
        auto                r = e.transform_error([&](int&) -> std::string& { return target; });
        static_assert(std::is_same_v<decltype(r), expected<int&, std::string&>>);
        REQUIRE(&r.error() == &target);
        expected<int&, int> h{v};
        auto                q = h.transform_error([&](int&) -> std::string& { return target; });
        REQUIRE(&*q == &v);
    }
    SECTION("a reference error, passed through unchanged") {
        expected<int, std::string&> e{unexpect, target};
        auto                        r = e.transform_error([](std::string& s) -> std::string& { return s; });
        static_assert(std::is_same_v<decltype(r), expected<int, std::string&>>);
        REQUIRE(&r.error() == &target);
    }
    SECTION("the value passes through") {
        expected<int, int> e{5};
        auto               r = e.transform_error([&](int&) -> std::string& { return target; });
        REQUIRE(*r == 5);
    }
}
