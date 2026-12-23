// tests/beman/expected/expected_reference_rules.test.cpp             -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Beman-only: the probe of docs/reference-semantics.md.
//
// One test case per rule, R1 to R10, each holding the properties that rule
// asks of expected and that hold today. It is the property comparison of
// bemanproject/expected#128, extended to the error side and to the cells
// that issue did not compare, and checked in so that the comparison is
// rerun by every build.
//
// The cases tagged [pending] hold what a rule asks for and expected does
// not yet do. Each is written as the rule's property, negated. When the
// stage that makes a property hold lands, its check moves, un-negated, to
// the rule's own case. A pending check that starts to fail is a property
// that has started to hold: move it.
//
// beman.optional is not a dependency of these tests, so the optional<T&>
// column of the comparison is not compiled here. It is recorded in
// docs/own-lend-give.md, under Evidence.
//
// Type-level properties are checked at run time, not with static_assert,
// so that a violated rule is reported by the test run and named.

#include <beman/expected/expected.hpp>

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

using namespace beman::expected;

namespace reference_rules_test {

template <class To, class From>
concept constructs = std::is_constructible_v<To, From>;

template <class To, class From>
concept nothrow_constructs = std::is_nothrow_constructible_v<To, From>;

template <class To, class From>
concept nothrow_assigns = std::is_nothrow_assignable_v<To&, From>;

struct Base {
    Base()                       = default;
    Base(const Base&)            = default;
    Base& operator=(const Base&) = default;
    virtual ~Base()              = default;
    virtual const char* name() const { return "Base"; }
};
struct Derived : Base {
    const char* name() const override { return "Derived"; }
};

struct ThrowingCopy {
    ThrowingCopy() = default;
    ThrowingCopy(const ThrowingCopy&) {}
    ThrowingCopy& operator=(const ThrowingCopy&) { return *this; }
};

// The spellings that inject a lent error in a return statement.
expected<int, int&> inject_by_unexpected_ref(int& i) { return unexpected<int&>(i); }
expected<int, int&> inject_by_naming_the_type(int& i) { return expected<int, int&>(unexpect, i); }

// Whether `return {unexpect, i};` is well-formed in a function returning R:
// copy-list-initialization of an R from that list.
template <class R>
void takes(R);
template <class R>
concept returns_braced_unexpect = requires(int& i) { takes<R>({unexpect, i}); };

} // namespace reference_rules_test

using namespace reference_rules_test;

TEST_CASE("R1: a lent alternative is a pointer, and assignment rebinds", "[rules][R1]") {
    CHECK(std::is_trivially_copyable_v<expected<int&, int>>);
    CHECK(std::is_trivially_copyable_v<expected<int, int&>>);
    CHECK(std::is_trivially_copyable_v<expected<int&, int&>>);
    CHECK(std::is_trivially_copyable_v<expected<void, int&>>);
    // Assignment rebinds a pointer, so it is trivial whatever the referent's
    // own assignment is: a reference to const, and a referent whose
    // assignment is not trivial.
    CHECK(std::is_trivially_copy_assignable_v<expected<int, int&>>);
    CHECK(std::is_trivially_copy_assignable_v<expected<int, const int&>>);
    CHECK(std::is_trivially_copy_assignable_v<expected<int&, const int&>>);
    CHECK(std::is_trivially_copy_assignable_v<expected<void, const int&>>);
    CHECK(std::is_trivially_copy_assignable_v<expected<const int&, int>>);
    CHECK(std::is_trivially_copyable_v<expected<int, std::string&>>);
    CHECK(std::is_trivially_copyable_v<expected<std::string&, std::string&>>);
    CHECK(std::is_trivially_copyable_v<expected<void, const std::string&>>);
    CHECK(std::is_trivially_move_assignable_v<expected<int, std::string&>>);
    CHECK(std::is_nothrow_swappable_v<expected<int&, int>>);
    CHECK(std::is_nothrow_swappable_v<expected<int, int&>>);

    int                 a = 1;
    int                 b = 2;
    expected<int&, int> x(a);
    expected<int&, int> y(b);
    x = y;
    CHECK(&*x == &b);
    CHECK(a == 1);

    expected<int, int&> p(unexpect, a);
    expected<int, int&> q(unexpect, b);
    p = q;
    CHECK(&p.error() == &b);
    CHECK(a == 1);
}

TEST_CASE("R2: access is shallow in const and in value category", "[rules][R2]") {
    // The value side.
    CHECK(std::is_same_v<decltype(*std::declval<expected<int&, int>&>()), int&>);
    CHECK(std::is_same_v<decltype(*std::declval<const expected<int&, int>&>()), int&>);
    CHECK(std::is_same_v<decltype(*std::declval<expected<int&, int>&&>()), int&>);
    CHECK(std::is_same_v<decltype(*std::declval<const expected<int&, int>&&>()), int&>);
    CHECK(std::is_same_v<decltype(std::declval<expected<int&, int>&&>().value()), int&>);

    // The error side, cell by cell the same.
    CHECK(std::is_same_v<decltype(std::declval<expected<int, int&>&>().error()), int&>);
    CHECK(std::is_same_v<decltype(std::declval<const expected<int, int&>&>().error()), int&>);
    CHECK(std::is_same_v<decltype(std::declval<expected<int, int&>&&>().error()), int&>);
    CHECK(std::is_same_v<decltype(std::declval<const expected<int, int&>&&>().error()), int&>);
    CHECK(std::is_same_v<decltype(std::declval<expected<void, int&>&&>().error()), int&>);
    CHECK(std::is_same_v<decltype(std::declval<expected<int&, int&>&&>().error()), int&>);

    // An owned alternative beside a lent one is deep, as in the primary.
    CHECK(std::is_same_v<decltype(std::declval<expected<int&, int>&&>().error()), int&&>);
    CHECK(std::is_same_v<decltype(*std::declval<expected<int, int&>&&>()), int&&>);
    CHECK(std::is_same_v<decltype(std::declval<const expected<int&, int>&>().error()), const int&>);
}

TEST_CASE("R3: no referent is a temporary", "[rules][R3]") {
    // The test, and what tells it from the wrong one. An owner on its way
    // out is tested as a prvalue. Tested as the xvalue its accessor yields,
    // nothing would be refused.
    CHECK(detail::reference_constructs_from_temporary_v<const int&, int>);
    CHECK(detail::reference_constructs_from_temporary_v<const int&, const int>);
    CHECK_FALSE(detail::reference_constructs_from_temporary_v<const int&, int&&>);
    CHECK_FALSE(detail::reference_constructs_from_temporary_v<const int&, const int&&>);
    CHECK_FALSE(detail::reference_constructs_from_temporary_v<const int&, int&>);

    // From a value, on each side.
    CHECK(constructs<expected<const int&, int>, int&>);
    CHECK_FALSE(constructs<expected<const int&, int>, int>);
    CHECK_FALSE(constructs<expected<const int&, int>, long&>);
    CHECK(std::is_constructible_v<expected<int, const int&>, unexpect_t, int&>);
    CHECK_FALSE(std::is_constructible_v<expected<int, const int&>, unexpect_t, int>);
    CHECK_FALSE(std::is_constructible_v<expected<void, const int&>, unexpect_t, int>);
    CHECK_FALSE(std::is_constructible_v<expected<int&, const int&>, unexpect_t, int>);

    // The test is on types, so an owned type that is itself a handle lends.
    CHECK(constructs<expected<int&, int>, std::reference_wrapper<int>>);
    CHECK(std::is_constructible_v<expected<int, int&>, unexpect_t, std::reference_wrapper<int>>);
}

TEST_CASE("R4: a lent alternative borrows from a handle, in any category", "[rules][R4]") {
    // The value side.
    CHECK(constructs<expected<const int&, int>, expected<int&, int>&>);
    CHECK(constructs<expected<const int&, int>, const expected<int&, int>&>);
    CHECK(constructs<expected<const int&, int>, expected<int&, int>&&>);
    CHECK(constructs<expected<const int&, int>, const expected<int&, int>&&>);
    // const on a handle is shallow.
    CHECK(constructs<expected<int&, int>, const expected<int&, int>&>);
    // A handle passes on fewer rights and never more.
    CHECK_FALSE(constructs<expected<int&, int>, expected<const int&, int>&>);

    // The error side.
    CHECK(constructs<expected<int, const int&>, expected<int, int&>&>);
    CHECK(constructs<expected<int, const int&>, const expected<int, int&>&>);
    CHECK(constructs<expected<int, const int&>, expected<int, int&>&&>);
    CHECK(constructs<expected<int, const int&>, const expected<int, int&>&&>);
    CHECK_FALSE(constructs<expected<int, int&>, expected<int, const int&>&>);

    // expected<void, E&>, the error side's own precedent: optional<E&>.
    CHECK(constructs<expected<void, const int&>, expected<void, int&>&>);
    CHECK(constructs<expected<void, const int&>, expected<void, int&>&&>);

    // Both sides lent.
    CHECK(constructs<expected<const int&, const int&>, expected<int&, int&>&>);
    CHECK(constructs<expected<const int&, const int&>, expected<int&, int&>&&>);

    int                       i = 1;
    expected<int&, int>       h(i);
    expected<const int&, int> from_lvalue(h);
    expected<const int&, int> from_rvalue(std::move(h));
    CHECK(&*from_lvalue == &i);
    CHECK(&*from_rvalue == &i);
}

TEST_CASE("R4: a lent alternative borrows from an owner that is an lvalue", "[rules][R4]") {
    // The value side.
    CHECK(constructs<expected<int&, int>, expected<int, int>&>);
    CHECK(constructs<expected<const int&, int>, const expected<int, int>&>);
    // A const owner lends a const referent and no other.
    CHECK_FALSE(constructs<expected<int&, int>, const expected<int, int>&>);
    // The error side.
    CHECK(constructs<expected<int, int&>, expected<int, int>&>);
    CHECK(constructs<expected<int, const int&>, const expected<int, int>&>);
    CHECK(constructs<expected<void, int&>, expected<void, int>&>);
    CHECK(constructs<expected<int&, int&>, expected<int, int>&>);
    // A source that is a handle on one side and an owner on the other.
    CHECK(constructs<expected<const int&, const int&>, expected<int&, int>&>);
    CHECK(constructs<expected<const int&, const int&>, expected<int, int&>&>);

    expected<int, int>   owner(1);
    expected<int, int>   failed(unexpect, 2);
    expected<int&, int&> hv(owner);
    expected<int&, int&> he(failed);
    CHECK(&*hv == &*owner);
    CHECK(&he.error() == &failed.error());
}

TEST_CASE("R3 and R4: an owner on its way out does not lend", "[rules][R3][R4]") {
    // Each is a deleted constructor, not a missing one. For a const target
    // the const& form would otherwise accept the rvalue.
    CHECK_FALSE(constructs<expected<const int&, int>, expected<int, int>&&>);
    CHECK_FALSE(constructs<expected<const int&, int>, const expected<int, int>&&>);
    CHECK_FALSE(constructs<expected<int, const int&>, expected<int, int>&&>);
    CHECK_FALSE(constructs<expected<int, const int&>, const expected<int, int>&&>);
    CHECK_FALSE(constructs<expected<void, const int&>, expected<void, int>&&>);
    CHECK_FALSE(constructs<expected<const int&, const int&>, expected<int, int>&&>);
}

TEST_CASE("R3 and R4: a monadic operation keeps a reference result where the side it reads lends", "[rules][R3][R4]") {
    // On an rvalue whose read side is owned the same calls are accepted, and
    // the result is the caller's to use before the expected is destroyed:
    // expected_rvalue_result.test.cpp.
    std::string                 s = "a";
    expected<std::string, int>  owner(s);
    expected<std::string&, int> handle(s);
    expected<int, std::string&> lent_error(unexpect, s);

    auto from_lvalue = owner.transform([](std::string& v) -> std::string& { return v; });
    CHECK(&*from_lvalue == &*owner);
    auto from_handle = std::move(handle).transform([](std::string& v) -> std::string& { return v; });
    CHECK(&*from_handle == &s);
    auto from_lent_error = std::move(lent_error).transform_error([](std::string& e) -> std::string& { return e; });
    CHECK(&from_lent_error.error() == &s);
    auto bound =
        expected<std::string&, int>(s).and_then([](std::string& v) { return expected<const std::string&, int>(v); });
    CHECK(&*bound == &s);

    // A callable that returns by value is not affected.
    auto by_value = expected<std::string, int>(s).transform([](std::string&& v) { return v.size(); });
    CHECK(*by_value == 1);
}

TEST_CASE("R3: a fallback that lends is not made from a temporary that does not", "[rules][R3]") {
    // A temporary std::string is refused: expected_ref_error_or_temporary_alternative_fail.
    int                              x     = 0;
    std::string                      named = "named";
    expected<int&, std::string_view> engaged(x);
    CHECK(engaged.error_or(named) == "named");
    CHECK(engaged.error_or(std::string_view("view")) == "view");
    CHECK(engaged.error_or("literal") == "literal");
}

TEST_CASE("R5: only an owner gives", "[rules][R5]") {
    // A handle converted to an owner is copied, from an rvalue too.
    std::string                 s = "referent";
    expected<std::string&, int> h(s);
    expected<std::string, int>  owned(std::move(h));
    CHECK(*owned == "referent");
    CHECK(s == "referent");

    expected<int, std::string&> he(unexpect, s);
    expected<int, std::string>  owned_error(std::move(he));
    CHECK(owned_error.error() == "referent");
    CHECK(s == "referent");

    // An owner that is an rvalue does give.
    expected<std::string, int> o(std::in_place, "owned");
    expected<std::string, int> taken(std::move(o));
    CHECK(*taken == "owned");
    CHECK(o->empty()); // NOLINT(bugprone-use-after-move): the point of the test

    // value_or and error_or are Owns: they return by value.
    CHECK(std::is_same_v<decltype(std::declval<expected<std::string&, int>&&>().value_or("")), std::string>);
    CHECK(std::is_same_v<decltype(std::declval<expected<int, std::string&>&&>().error_or("")), std::string>);
}

TEST_CASE("R6: what only stores a pointer cannot throw", "[rules][R6]") {
    CHECK(nothrow_constructs<expected<int&, int>, int&>);
    CHECK(nothrow_constructs<expected<int&, ThrowingCopy>, int&>);
    CHECK(noexcept(std::declval<expected<int&, int>&>().emplace(std::declval<int&>())));
    CHECK(nothrow_assigns<expected<int&, int>, const expected<int&, int>&>);
    CHECK(std::is_nothrow_swappable_v<expected<int&, int&>>);
    CHECK(std::is_nothrow_swappable_v<expected<void, int&>>);

    // Assignment of a referent, whatever the error type costs.
    CHECK(nothrow_assigns<expected<int&, int>, int&>);
    CHECK(nothrow_assigns<expected<int&, ThrowingCopy>, int&>);

    // The conversions from a handle. Both sides lent: a pointer or two.
    CHECK(nothrow_constructs<expected<const int&, const int&>, const expected<int&, int&>&>);
    CHECK(nothrow_constructs<expected<const int&, const int&>, expected<int&, int&>&&>);
    CHECK(nothrow_constructs<expected<void, const int&>, const expected<void, int&>&>);
    CHECK(nothrow_constructs<expected<void, const int&>, expected<void, int&>&&>);
    // Assignment of a lent error.
    CHECK(nothrow_assigns<expected<int, int&>, unexpected<int&>>);
    CHECK(nothrow_assigns<expected<int, int&>, const unexpected<int&>&>);
    CHECK(nothrow_assigns<expected<int&, int&>, unexpected<int&>>);
    CHECK(nothrow_assigns<expected<int&, int&>, const unexpected<int&>&>);
    CHECK(nothrow_assigns<expected<void, int&>, unexpected<int&>>);
    CHECK(nothrow_assigns<expected<void, int&>, const unexpected<int&>&>);
}

TEST_CASE("R6: an owned alternative beside a lent one costs what it costs", "[rules][R6]") {
    // A lent value and an owned error: the conversion copies or moves the
    // error, and is noexcept exactly when that is.
    CHECK(nothrow_constructs<expected<const int&, int>, const expected<int&, int>&>);
    CHECK(nothrow_constructs<expected<const int&, int>, expected<int&, int>&&>);
    CHECK(nothrow_assigns<expected<const int&, int>, expected<int&, int>&>);
    CHECK_FALSE(nothrow_constructs<expected<const int&, ThrowingCopy>, const expected<int&, ThrowingCopy>&>);
    CHECK_FALSE(nothrow_constructs<expected<const int&, ThrowingCopy>, expected<int&, ThrowingCopy>&&>);
    CHECK(nothrow_constructs<expected<const int&, std::string>, expected<int&, std::string>&&>);
    CHECK_FALSE(nothrow_constructs<expected<const int&, std::string>, const expected<int&, std::string>&>);

    // An owned value and a lent error, the same the other way round.
    CHECK(nothrow_constructs<expected<int, const int&>, const expected<int, int&>&>);
    CHECK(nothrow_constructs<expected<int, const int&>, expected<int, int&>&&>);
    CHECK_FALSE(nothrow_constructs<expected<ThrowingCopy, const int&>, const expected<ThrowingCopy, int&>&>);
    CHECK(nothrow_constructs<expected<std::string, const int&>, expected<std::string, int&>&&>);
    CHECK_FALSE(nothrow_constructs<expected<std::string, const int&>, const expected<std::string, int&>&>);

    // Assignment of an owned error is the working draft's declaration, and
    // is left as the draft has it.
    CHECK_FALSE(nothrow_assigns<expected<int&, int>, unexpected<int>>);
}

TEST_CASE("R6: copy and move assignment rebind a lent error", "[rules][R6]") {
    // Whether or not the referent could be assigned to: a reference to
    // const cannot, and the assignment never asks.
    CHECK(std::is_nothrow_copy_assignable_v<expected<int, int&>>);
    CHECK(std::is_nothrow_copy_assignable_v<expected<int, const int&>>);
    CHECK(std::is_nothrow_move_assignable_v<expected<int, const int&>>);
    CHECK(std::is_nothrow_copy_assignable_v<expected<void, const int&>>);
    CHECK(std::is_nothrow_move_assignable_v<expected<void, const int&>>);
    CHECK(std::is_nothrow_copy_assignable_v<expected<const int&, const int&>>);
    CHECK(std::is_nothrow_move_assignable_v<expected<const int&, const int&>>);
    CHECK(std::is_nothrow_copy_assignable_v<expected<int&, const ThrowingCopy&>>);
    // An owned alternative beside it still costs what it costs.
    CHECK_FALSE(std::is_nothrow_copy_assignable_v<expected<ThrowingCopy, const int&>>);
    CHECK_FALSE(std::is_nothrow_copy_assignable_v<expected<int&, ThrowingCopy>>);

    // Assigning from a different handle is conversion and then move
    // assignment, and neither throws.
    CHECK(nothrow_assigns<expected<const int&, int&>, expected<int&, int&>&>);
    CHECK(nothrow_assigns<expected<const int&, const int&>, expected<int&, int&>&>);
    CHECK(nothrow_assigns<expected<void, const int&>, expected<void, int&>&>);
}

TEST_CASE("R6, pending: constructing a lent error in place is not yet noexcept", "[rules][R6][pending]") {
    // Not in the plan's stage noexcept. The constructor is the one the
    // working draft declares for an owned error too, so the specification
    // would show in [expected.object.cons].
    CHECK_FALSE(std::is_nothrow_constructible_v<expected<int, int&>, unexpect_t, int&>);
    CHECK_FALSE(std::is_nothrow_constructible_v<expected<int&, int&>, unexpect_t, int&>);
    CHECK_FALSE(std::is_nothrow_constructible_v<expected<void, int&>, unexpect_t, int&>);
}

TEST_CASE("R7: the monadic operations carry the untouched alternative by the table", "[rules][R7]") {
    int                 i = 1;
    expected<int, int&> lent(unexpect, i);

    // A lent error stays lent, from an lvalue and from an rvalue.
    auto from_lvalue = lent.transform([](int v) { return static_cast<long>(v); });
    CHECK(std::is_same_v<decltype(from_lvalue), expected<long, int&>>);
    CHECK(&from_lvalue.error() == &i);
    auto from_rvalue = std::move(lent).transform([](int v) { return static_cast<long>(v); });
    CHECK(&from_rvalue.error() == &i);

    // A lent value stays lent across transform_error.
    expected<int&, int> lent_value(i);
    auto                mapped = lent_value.transform_error([](int e) { return static_cast<long>(e); });
    CHECK(std::is_same_v<decltype(mapped), expected<int&, long>>);
    CHECK(&*mapped == &i);

    // An owned error is copied from an lvalue and given by an rvalue.
    expected<int, std::string> owned(unexpect, "error");
    auto                       copied = owned.transform([](int v) { return v; });
    CHECK(copied.error() == "error");
    CHECK(owned.error() == "error");
    auto given = std::move(owned).transform([](int v) { return v; });
    CHECK(given.error() == "error");
    CHECK(owned.error().empty()); // NOLINT(bugprone-use-after-move): the point of the test
}

TEST_CASE("R9: what leaves by exception is owned", "[rules][R9]") {
    // value() on a lent error throws a copy of the referent, in the
    // exception type of the referent, never a handle.
    int                 i = 7;
    expected<int, int&> e(unexpect, i);
    try {
        (void)e.value();
        FAIL("value() did not throw");
    } catch (const bad_expected_access<int>& ex) {
        CHECK(ex.error() == 7);
        CHECK(&ex.error() != &i);
    }

    // The copy is of the static type: a referent that is a base is sliced.
    Derived              d;
    expected<int, Base&> eb(unexpect, d);
    CHECK(std::string(eb.error().name()) == "Derived");
    try {
        (void)eb.value();
        FAIL("value() did not throw");
    } catch (const bad_expected_access<Base>& ex) {
        CHECK(std::string(ex.error().name()) == "Base");
    }
}

TEST_CASE("R10: an injection with a reference payload lends", "[rules][R10]") {
    CHECK(constructs<expected<int, int&>, unexpected<int&>>);
    CHECK(constructs<expected<int, int&>, unexpected<int&>&>);
    CHECK(constructs<expected<int, int&>, const unexpected<int&>&>);
    CHECK(constructs<expected<int, const int&>, unexpected<int&>>);
    CHECK_FALSE(constructs<expected<int, int&>, unexpected<const int&>>);
    CHECK(constructs<expected<void, int&>, unexpected<int&>>);
    CHECK(constructs<expected<int&, int&>, unexpected<int&>>);

    // unexpected(x) decays, so it owns a copy before any expected sees it.
    int i = 1;
    CHECK(std::is_same_v<decltype(unexpected(i)), unexpected<int>>);

    // The spellings that inject a lent error in a return statement.
    CHECK(&inject_by_unexpected_ref(i).error() == &i);
    CHECK(&inject_by_naming_the_type(i).error() == &i);
    // {unexpect, i} would use an explicit constructor. MSVC answers that a
    // requires-expression may copy-list-initialize through one, so the
    // check says nothing about the library there.
#if !defined(_MSC_VER) || defined(__clang__)
    CHECK_FALSE(returns_braced_unexpect<expected<int, int&>>);
#endif

    // An injection that owns its payload lends it as an lvalue, by R3 and
    // R4 as any other source does.
    CHECK(constructs<expected<int, int&>, unexpected<int>&>);
    CHECK(constructs<expected<int, const int&>, const unexpected<int>&>);
    CHECK_FALSE(constructs<expected<int, int&>, const unexpected<int>&>);
    // On its way out it is refused.
    CHECK_FALSE(constructs<expected<int, int&>, unexpected<int>>);
    CHECK_FALSE(constructs<expected<int, const int&>, unexpected<int>>);
    CHECK_FALSE(constructs<expected<int, const int&>, const unexpected<int>>);
    // The test is on types: an owned payload that is itself a handle is
    // accepted, as (unexpect, std::ref(i)) is.
    CHECK(constructs<expected<int, int&>, unexpected<std::reference_wrapper<int>>>);
    CHECK(std::is_constructible_v<expected<int, int&>, unexpect_t, std::reference_wrapper<int>>);
}

TEST_CASE("value-result-lender: a result that keeps a loan is made from an lvalue or a lender",
          "[rules][value-result-lender]") {
    // A pointer lends, but a pointer result is left to convention: an rvalue
    // owner may still return one, from transform or as a fallback.
    {
        static const char* const names[] = {"zero", "one"};
        auto                     pick    = [](int i) { return names[i]; };
        CHECK(std::string_view(expected<int, int>(1).transform(pick).value()) == "one");
        const char* fallback = "fallback";
        CHECK(std::string_view(expected<const char*, int>(unexpect, 0).value_or(fallback)) == "fallback");
    }

    struct S {
        std::string s;
    };
    constexpr auto member = [](const S& x) -> const std::string& { return x.s; };
    constexpr auto view   = [](const S& x) { return std::string_view(x.s); };

    // From an lvalue owner the reference is wrapped and the view is returned.
    expected<S, int> owner(S{"owner"});
    auto             wrapped = owner.transform(member);
    CHECK(std::is_same_v<decltype(wrapped), expected<const std::string&, int>>);
    CHECK(&*wrapped == &owner->s);
    CHECK(owner.transform(view).value() == "owner");

    // An rvalue handle reads as an lvalue, so its referent may be kept.
    S                       a{"a"};
    expected<const S&, int> handle(a);
    CHECK(&*std::move(handle).transform(member) == &a.s);

    // An rvalue owner whose value itself lends may return what it lends.
    std::string                     text = "text";
    expected<std::string_view, int> lender(text);
    CHECK(std::move(lender).transform([](std::string_view v) { return v.substr(1); }).value() == "ext");

    // The error side, the same.
    expected<int, S> error_owner(unexpect, S{"error"});
    CHECK(&error_owner.transform_error(member).error() == &error_owner.error().s);

    // A fallback that is an lvalue, itself lends, or is not of class type.
    expected<std::string_view, int> empty(unexpect, 1);
    std::string                     fallback = "fallback";
    CHECK(empty.value_or(fallback) == "fallback");
    CHECK(empty.value_or(std::string_view("view")) == "view");
    CHECK(empty.value_or("literal") == "literal");
    expected<const char*, int> no_pointer(unexpect, 1);
    CHECK(no_pointer.value_or(nullptr) == nullptr);
}
