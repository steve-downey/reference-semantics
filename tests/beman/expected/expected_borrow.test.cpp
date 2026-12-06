// tests/beman/expected/expected_borrow.test.cpp                      -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Beman-only: R4 of docs/reference-semantics.md, and R10 where it rests on
// R4. A lent alternative borrows from the matching alternative of a source
// expected: from an owner that is an lvalue, and from a handle in any value
// category. An owner on its way out is refused by a deleted constructor.
//
// The xfail-compile tests named *_rvalue_owner_*_fail hold the refusals
// that have to be deleted functions and not merely absent ones.

#include <beman/expected/expected.hpp>

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <memory>
#include <string>
#include <type_traits>
#include <utility>

using namespace beman::expected;

namespace borrow_test {

template <class To, class From>
concept constructs = std::is_constructible_v<To, From>;

template <class To, class From>
concept converts = std::is_convertible_v<From, To>;

template <class To, class From>
concept nothrow_constructs = std::is_nothrow_constructible_v<To, From>;

template <class To, class From>
concept assigns = std::is_assignable_v<To&, From>;

struct Base {
    int b = 0;
};
struct Derived : Base {
    int d = 0;
};

struct FromIntRef {
    explicit FromIntRef(int&) {}
};

struct MoveOnly {
    explicit MoveOnly(int v) : value(v) {}
    MoveOnly(MoveOnly&&)                 = default;
    MoveOnly& operator=(MoveOnly&&)      = default;
    MoveOnly(const MoveOnly&)            = delete;
    MoveOnly& operator=(const MoveOnly&) = delete;
    int       value;
};

// The rule, for one alternative: X is initialized from a source alternative
// spelled SQ, and a lent X is refused when that would bind a temporary.
template <class X, class SQ>
inline constexpr bool side_ok = std::is_constructible_v<X, SQ> &&
                                !(std::is_reference_v<X> && detail::reference_constructs_from_temporary_v<X, SQ>);

// One cell of the conversion matrix: a target, a source, and the four value
// categories of the source. True when the library agrees with the rule in
// all four.
template <class T, class E, class U, class G>
inline constexpr bool cell_agrees =
    (constructs<expected<T, E>, expected<U, G>&> == (side_ok<T, U&> && side_ok<E, G&>)) &&
    (constructs<expected<T, E>, const expected<U, G>&> == (side_ok<T, const U&> && side_ok<E, const G&>)) &&
    (constructs<expected<T, E>, expected<U, G>> == (side_ok<T, U> && side_ok<E, G>)) &&
    (constructs<expected<T, E>, const expected<U, G>> == (side_ok<T, const U> && side_ok<E, const G>));

template <class E, class G>
inline constexpr bool void_cell_agrees =
    (constructs<expected<void, E>, expected<void, G>&> == side_ok<E, G&>) &&
    (constructs<expected<void, E>, const expected<void, G>&> == side_ok<E, const G&>) &&
    (constructs<expected<void, E>, expected<void, G>> == side_ok<E, G>) &&
    (constructs<expected<void, E>, const expected<void, G>> == side_ok<E, const G>);

template <class... Ts>
struct types {};

using targets = types<int, long, int&, const int&, const long&>;
using sources = types<int, int&, const int&>;

template <class T, class E, class U, class... Gs>
constexpr int disagreements_in(types<Gs...>) {
    return (0 + ... + (std::is_same_v<expected<T, E>, expected<U, Gs>> || cell_agrees<T, E, U, Gs> ? 0 : 1));
}
template <class T, class E, class... Us>
constexpr int disagreements_in(types<Us...>, sources g) {
    return (0 + ... + disagreements_in<T, E, Us>(g));
}
template <class T, class... Es>
constexpr int disagreements_for(types<Es...>) {
    return (0 + ... + disagreements_in<T, Es>(sources{}, sources{}));
}
template <class... Ts>
constexpr int disagreements(types<Ts...>) {
    return (0 + ... + disagreements_for<Ts>(targets{}));
}

template <class E, class... Gs>
constexpr int void_disagreements_in(types<Gs...>) {
    return (0 + ... + (std::is_same_v<E, Gs> || void_cell_agrees<E, Gs> ? 0 : 1));
}
template <class... Es>
constexpr int void_disagreements(types<Es...>) {
    return (0 + ... + void_disagreements_in<Es>(sources{}));
}

// Miniatures of a conditionally explicit converting constructor: defined in
// the class, defined outside it, and defined outside it with a
// requires-clause. MSVC keeps the specifier of the first and loses it for the
// other two (steve-downey/expected#23).
template <class T>
struct InClass {
    InClass() = default;
    template <class U>
    constexpr explicit(!std::is_convertible_v<const U&, T>) InClass(const InClass<U>&) {}
};
template <class T>
struct OutOfClass {
    OutOfClass() = default;
    template <class U>
    constexpr explicit(!std::is_convertible_v<const U&, T>) OutOfClass(const OutOfClass<U>&);
};
template <class T>
template <class U>
constexpr OutOfClass<T>::OutOfClass(const OutOfClass<U>&) {}
template <class T>
struct OutOfClassConstrained {
    OutOfClassConstrained() = default;
    template <class U>
        requires(std::is_constructible_v<T, const U&>)
    constexpr explicit(!std::is_convertible_v<const U&, T>) OutOfClassConstrained(const OutOfClassConstrained<U>&);
};
template <class T>
template <class U>
    requires(std::is_constructible_v<T, const U&>)
constexpr OutOfClassConstrained<T>::OutOfClassConstrained(const OutOfClassConstrained<U>&) {}

struct FromInt {
    explicit FromInt(int) {}
};

} // namespace borrow_test

using namespace borrow_test;

TEST_CASE("borrow: the test that tells an owner on its way out from an xvalue", "[borrow][R3]") {
    static_assert(detail::reference_constructs_from_temporary_v<const int&, int>);
    static_assert(!detail::reference_constructs_from_temporary_v<const int&, int&&>);
    SUCCEED();
}

TEST_CASE("borrow: the conversion matrix agrees with the rule", "[borrow][R3][R4]") {
    // 25 targets by 9 sources by 4 value categories, less the cells where
    // source and target are one type and the copy and move constructors
    // answer. Each side is asked the same question on its own.
    CHECK(disagreements(targets{}) == 0);
    // expected<void, E> from expected<void, G>.
    CHECK(void_disagreements(targets{}) == 0);
}

TEST_CASE("borrow: the value side borrows from an lvalue owner", "[borrow][R4]") {
    expected<int, int>        owner(1);
    expected<int&, int>       h(owner);
    expected<const int&, int> ch(owner);
    CHECK(&*h == &*owner);
    CHECK(&*ch == &*owner);

    // The handle refers to the owner's contents.
    *owner = 2;
    CHECK(*h == 2);
    *h = 3;
    CHECK(*owner == 3);

    // A const owner lends a const referent and no other.
    const expected<int, int>  cowner(4);
    expected<const int&, int> from_const(cowner);
    CHECK(&*from_const == &*cowner);
    CHECK_FALSE(constructs<expected<int&, int>, const expected<int, int>&>);

    // Derived to base is a bind; long from int is not.
    expected<Derived, int> d(std::in_place);
    expected<Base&, int>   b(d);
    CHECK(&*b == static_cast<Base*>(&*d));
    CHECK_FALSE(constructs<expected<const long&, int>, expected<int, int>&>);
}

TEST_CASE("borrow: an owned error beside a lent value is copied from the source", "[borrow][R4]") {
    expected<int, std::string>  owner(unexpect, "why");
    expected<int&, std::string> h(owner);
    REQUIRE_FALSE(h.has_value());
    CHECK(h.error() == "why");
    CHECK(&h.error() != &owner.error());
    // The source is unchanged: the error was copied, not moved.
    CHECK(owner.error() == "why");

    // A move-only error cannot be copied, so the half lend is not viable.
    CHECK_FALSE(constructs<expected<int&, MoveOnly>, expected<int, MoveOnly>&>);
}

TEST_CASE("borrow: the error side borrows from an lvalue owner", "[borrow][R4]") {
    expected<int, int>        owner(unexpect, 1);
    expected<int, int&>       h(owner);
    expected<int, const int&> ch(owner);
    REQUIRE_FALSE(h.has_value());
    CHECK(&h.error() == &owner.error());
    CHECK(&ch.error() == &owner.error());

    owner.error() = 2;
    CHECK(h.error() == 2);

    // An owned value beside a lent error is copied.
    expected<std::string, int>  vowner("v");
    expected<std::string, int&> vh(vowner);
    REQUIRE(vh.has_value());
    CHECK(*vh == "v");
    CHECK(*vowner == "v");

    const expected<int, int>  cowner(unexpect, 3);
    expected<int, const int&> from_const(cowner);
    CHECK(&from_const.error() == &cowner.error());
    CHECK_FALSE(constructs<expected<int, int&>, const expected<int, int>&>);
}

TEST_CASE("borrow: both sides lent is the full lend", "[borrow][R4]") {
    expected<int, int>   with_value(1);
    expected<int, int>   with_error(unexpect, 2);
    expected<int&, int&> hv(with_value);
    expected<int&, int&> he(with_error);
    CHECK(&*hv == &*with_value);
    CHECK(&he.error() == &with_error.error());

    // Nothing is copied, so a move-only error is no obstacle.
    expected<int, MoveOnly>   mo(unexpect, 7);
    expected<int&, MoveOnly&> hmo(mo);
    CHECK(&hmo.error() == &mo.error());
    CHECK(mo.error().value == 7);
    CHECK(nothrow_constructs<expected<int&, MoveOnly&>, expected<int, MoveOnly>&>);
    CHECK(nothrow_constructs<expected<const int&, const int&>, const expected<int, int>&>);
}

TEST_CASE("borrow: expected<void, E&> borrows as optional<E&> does", "[borrow][R4]") {
    expected<void, int>        owner(unexpect, 1);
    expected<void, int&>       h(owner);
    expected<void, const int&> ch(owner);
    REQUIRE_FALSE(h.has_value());
    CHECK(&h.error() == &owner.error());
    CHECK(&ch.error() == &owner.error());

    expected<void, int>  ok;
    expected<void, int&> hok(ok);
    CHECK(hok.has_value());

    CHECK(constructs<expected<void, const int&>, const expected<void, int>&>);
    CHECK_FALSE(constructs<expected<void, int&>, const expected<void, int>&>);
    CHECK_FALSE(constructs<expected<void, const long&>, expected<void, int>&>);
    CHECK(nothrow_constructs<expected<void, int&>, expected<void, int>&>);
}

TEST_CASE("borrow: a source that is a handle on one side and an owner on the other", "[borrow][R4]") {
    int                              i = 1;
    expected<int&, int>              value_handle(i);
    expected<int&, int>              value_handle_err(unexpect, 2);
    expected<const int&, const int&> a(value_handle);
    expected<const int&, const int&> b(value_handle_err);
    CHECK(&*a == &i);
    CHECK(&b.error() == &value_handle_err.error());

    int                              e = 3;
    expected<int, int&>              error_handle(unexpect, e);
    expected<int, int&>              error_handle_val(4);
    expected<const int&, const int&> c(error_handle);
    expected<const int&, const int&> d(error_handle_val);
    CHECK(&c.error() == &e);
    CHECK(&*d == &*error_handle_val);

    // The handle side lends in any category. The owner side lends only as
    // an lvalue, so the rvalue source is refused whichever side it holds.
    CHECK_FALSE(constructs<expected<const int&, const int&>, expected<int&, int>>);
    CHECK_FALSE(constructs<expected<const int&, const int&>, expected<int, int&>>);
    CHECK(constructs<expected<const int&, int>, expected<int&, int>>);
    CHECK(constructs<expected<int, const int&>, expected<int, int&>>);
}

TEST_CASE("borrow: a handle source lends in every value category", "[borrow][R4]") {
    int                  i = 1;
    int                  e = 2;
    expected<int&, int&> hv(i);
    expected<int&, int&> he(unexpect, e);
    const auto&          chv = hv;
    const auto&          che = he;

    expected<const int&, const int&> a(hv);
    expected<const int&, const int&> b(chv);
    expected<const int&, const int&> c(std::move(hv));
    expected<const int&, const int&> d(static_cast<const expected<int&, int&>&&>(chv));
    CHECK(&*a == &i);
    CHECK(&*b == &i);
    CHECK(&*c == &i);
    CHECK(&*d == &i);

    expected<const int&, const int&> p(he);
    expected<const int&, const int&> q(che);
    expected<const int&, const int&> r(std::move(he));
    expected<const int&, const int&> s(static_cast<const expected<int&, int&>&&>(che));
    CHECK(&p.error() == &e);
    CHECK(&q.error() == &e);
    CHECK(&r.error() == &e);
    CHECK(&s.error() == &e);
    // Nothing a handle refers to is moved from.
    CHECK(i == 1);
    CHECK(e == 2);
}

TEST_CASE("borrow: a later assignment rebinds and does not write through", "[borrow][R1][R4]") {
    expected<int, int>  owner(1);
    expected<int, int>  other(2);
    expected<int&, int> h(owner);
    // No converting assignment: this converts, then move-assigns.
    h = other;
    CHECK(&*h == &*other);
    CHECK(*owner == 1);
    CHECK(std::is_nothrow_assignable_v<expected<int&, int&>&, expected<int, int>&>);

    expected<int, int>  eowner(unexpect, 3);
    expected<int, int>  eother(unexpect, 4);
    expected<int, int&> eh(eowner);
    eh = eother;
    CHECK(&eh.error() == &eother.error());
    CHECK(eowner.error() == 3);
}

TEST_CASE("borrow: an owner on its way out does not lend", "[borrow][R3]") {
    // Decided on types, so whichever alternative the source holds.
    CHECK_FALSE(constructs<expected<const int&, int>, expected<int, int>>);
    CHECK_FALSE(constructs<expected<const int&, int>, const expected<int, int>>);
    CHECK_FALSE(constructs<expected<int, const int&>, expected<int, int>>);
    CHECK_FALSE(constructs<expected<int, const int&>, const expected<int, int>>);
    CHECK_FALSE(constructs<expected<void, const int&>, expected<void, int>>);
    CHECK_FALSE(constructs<expected<void, const int&>, const expected<void, int>>);
    CHECK_FALSE(constructs<expected<const int&, const int&>, expected<int, int>>);

    // An owned alternative that is itself a handle is not a temporary's
    // worth of anything, and lends on its way out too.
    CHECK(constructs<expected<int&, int>, expected<std::reference_wrapper<int>, int>>);
    CHECK(constructs<expected<int, int&>, expected<int, std::reference_wrapper<int>>>);
}

TEST_CASE("borrow: explicit exactly when either side's conversion is", "[borrow][R4]") {
    CHECK(converts<expected<int&, int>, expected<int, int>&>);
    CHECK(converts<expected<int, int&>, expected<int, int>&>);
    CHECK(converts<expected<int&, int&>, expected<int, int>&>);
    CHECK(converts<expected<void, int&>, expected<void, int>&>);
    CHECK(constructs<expected<int&, FromIntRef>, expected<int, int>&>);
    CHECK(constructs<expected<int, FromIntRef>, expected<int&, int&>&>);
    CHECK_FALSE(converts<FromIntRef, int&>);
    CHECK_FALSE(converts<InClass<FromInt>, const InClass<int>&>);

    // MSVC loses the explicit-specifier of a constructor template that is
    // defined outside its class: OutOfClass shows it without expected. Every
    // conditionally explicit constructor of expected is defined that way, the
    // working draft's own included, so on MSVC they are all implicit. That is
    // steve-downey/expected#23, and it is older than these constructors. The
    // checks below are for the compilers that keep the specifier; they come
    // out from under the guard when that issue is fixed.
#if !defined(_MSC_VER) || defined(__clang__)
    CHECK_FALSE(converts<OutOfClass<FromInt>, const OutOfClass<int>&>);
    CHECK_FALSE(converts<OutOfClassConstrained<FromInt>, const OutOfClassConstrained<int>&>);
    // Constructors the working draft has.
    CHECK_FALSE(converts<expected<int, FromInt>, const expected<int, int>&>);
    CHECK_FALSE(converts<expected<FromInt, int>, const expected<int, int>&>);
    CHECK_FALSE(converts<expected<int, FromIntRef>, expected<int&, int&>&>);
    // The borrowing constructor.
    CHECK_FALSE(converts<expected<int&, FromIntRef>, expected<int, int>&>);
#endif
}

TEST_CASE("borrow: the copy and move constructors still answer for the type itself", "[borrow]") {
    CHECK(std::is_trivially_copy_constructible_v<expected<int&, int>>);
    CHECK(std::is_trivially_copy_constructible_v<expected<int&, int&>>);
    CHECK(std::is_trivially_copy_constructible_v<expected<int, int&>>);
    CHECK(std::is_trivially_copy_constructible_v<expected<void, int&>>);

    int                  i = 1;
    expected<int&, int&> h(i);
    expected<int&, int&> copy(h);
    const auto&          ch = h;
    // A cast, not std::move: moving a const lvalue is what -Wredundant-move reports.
    expected<int&, int&> from_const_rvalue(static_cast<const expected<int&, int&>&&>(ch));
    CHECK(&*copy == &i);
    CHECK(&*from_const_rvalue == &i);

    // A target whose referent type is the source type binds to the source,
    // and does not look inside it.
    expected<int, int>                       inner(5);
    expected<const expected<int, int>&, int> outer(inner);
    CHECK(&*outer == &inner);
}

TEST_CASE("borrow: an lvalue unexpected that owns its error lends it", "[borrow][R10]") {
    unexpected<int>       u(1);
    const unexpected<int> cu(2);

    expected<int, int&>        a(u);
    expected<int, const int&>  b(cu);
    expected<void, int&>       c(u);
    expected<int&, const int&> d(cu);
    CHECK(&a.error() == &u.error());
    CHECK(&b.error() == &cu.error());
    CHECK(&c.error() == &u.error());
    CHECK(&d.error() == &cu.error());

    CHECK_FALSE(constructs<expected<int, int&>, const unexpected<int>&>);
    CHECK_FALSE(constructs<expected<int, const long&>, unexpected<int>&>);

    // On its way out it does not.
    CHECK_FALSE(constructs<expected<int, const int&>, unexpected<int>>);
    CHECK_FALSE(constructs<expected<int, const int&>, const unexpected<int>>);
    CHECK_FALSE(constructs<expected<void, const int&>, unexpected<int>>);
    CHECK_FALSE(constructs<expected<int&, const int&>, unexpected<int>>);

    // The two spellings of an injection agree: a payload that is itself a
    // handle is accepted by both.
    int i = 3;
    CHECK(std::is_constructible_v<expected<int, int&>, unexpect_t, std::reference_wrapper<int>>);
    CHECK(constructs<expected<int, int&>, unexpected<std::reference_wrapper<int>>>);
    expected<int, int&> w(unexpected(std::ref(i)));
    CHECK(&w.error() == &i);
}

TEST_CASE("borrow: assignment from an lvalue unexpected rebinds to its error", "[borrow][R1][R10]") {
    unexpected<int> u(1);
    unexpected<int> v(2);

    expected<int, int&> a(42);
    a = u;
    REQUIRE_FALSE(a.has_value());
    CHECK(&a.error() == &u.error());
    a = v;
    CHECK(&a.error() == &v.error());
    CHECK(u.error() == 1);

    expected<void, int&> b;
    b = u;
    CHECK(&b.error() == &u.error());

    int                  i = 0;
    expected<int&, int&> c(i);
    c = u;
    CHECK(&c.error() == &u.error());

    CHECK(std::is_nothrow_assignable_v<expected<int, int&>&, unexpected<int>&>);
    CHECK(assigns<expected<int, const int&>, const unexpected<int>&>);
    CHECK_FALSE(assigns<expected<int, int&>, const unexpected<int>&>);
    CHECK_FALSE(assigns<expected<int, const int&>, unexpected<int>>);
    CHECK_FALSE(assigns<expected<void, const int&>, unexpected<int>>);
    CHECK_FALSE(assigns<expected<int&, const int&>, const unexpected<int>>);
    CHECK(assigns<expected<int, int&>, unexpected<std::reference_wrapper<int>>>);
}

TEST_CASE("borrow: constant evaluation", "[borrow][constexpr]") {
    static constexpr expected<int, int>        owner(7);
    static constexpr expected<int, int>        failed(unexpect, 8);
    constexpr expected<const int&, const int&> hv(owner);
    constexpr expected<const int&, const int&> he(failed);
    static_assert(&*hv == &*owner);
    static_assert(&he.error() == &failed.error());
    static constexpr expected<void, int> void_failed(unexpect, 9);
    constexpr expected<void, const int&> hvoid(void_failed);
    static_assert(&hvoid.error() == &void_failed.error());
    SUCCEED();
}
