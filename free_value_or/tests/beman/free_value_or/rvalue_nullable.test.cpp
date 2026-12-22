// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Include-guard idempotency check
#include <beman/free_value_or/value_or.hpp>
#include <beman/free_value_or/value_or.hpp>

#include "test_types.hpp"

#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

// ==========================================================================
// Rvalue nullables: the value category of the nullable reaches its payload.
//
// deref_t<T> is decltype(*declval<T>()), so an expiring nullable dereferences
// to an expiring payload and the engaged path moves rather than copies.
// value_or(std::move(o), u) matches std::move(o).value_or(u).
//
// Moving a payload is determined solely by the result of dereferencing:
//
//   optional<T>, expected<T,E>   own the value.  An rvalue of one is expiring
//                                and so is its payload -- operator* is
//                                ref-qualified, deref_t is T&&, and the
//                                engaged path MOVES.
//
//   T*, shared_ptr<T>,           dereference to T& even as rvalues, so the
//   unique_ptr<T>, optional<T&>  value-producing functions COPY.
//
// This rule says nothing about whether an rvalue wrapper may safely return a
// reference. reference_or answers that separate question with
// borrowed_nullable; raw pointers opt in, while owning smart pointers do not.
//
// The discriminator is the copy/move count on the engaged path.  A test that
// only checks the resulting value passes under both rules, which is why the
// coverage that existed before pinned nothing.
// ==========================================================================

namespace {

struct Counted {
    inline static int copies = 0;
    inline static int moves  = 0;

    int v = 0;

    Counted() = default;
    explicit Counted(int x) : v(x) {}

    Counted(const Counted& o) : v(o.v) { ++copies; }
    Counted(Counted&& o) noexcept : v(o.v) { ++moves; }

    Counted& operator=(const Counted& o) {
        v = o.v;
        ++copies;
        return *this;
    }
    Counted& operator=(Counted&& o) noexcept {
        v = o.v;
        ++moves;
        return *this;
    }

    static void reset() {
        copies = 0;
        moves  = 0;
    }
};

} // namespace

// ==========================================================================
// Return types do not depend on the value category of the nullable.
//
// common_type decays, so common_type_t<int&, int&&> and
// common_type_t<int&&, int&&> are both int -- the value-producing functions
// have identical signatures for lvalue and rvalue nullables.  reference_or
// is the one that would change: common_reference_t<int&, int&> is int&,
// while common_reference_t<int&&, int&> is const int&.
// ==========================================================================

static_assert(std::is_same_v<decltype(fvo::value_or(std::declval<std::optional<int>&>(), std::declval<int>())),
                             decltype(fvo::value_or(std::declval<std::optional<int>>(), std::declval<int>()))>);

static_assert(std::is_same_v<decltype(fvo::or_invoke(std::declval<std::optional<int>&>(), std::declval<int (*)()>())),
                             decltype(fvo::or_invoke(std::declval<std::optional<int>>(), std::declval<int (*)()>()))>);

static_assert(std::is_same_v<decltype(fvo::or_construct(std::declval<std::optional<int>&>())),
                             decltype(fvo::or_construct(std::declval<std::optional<int>>()))>);

// reference_or over an lvalue nullable stays int&.
static_assert(
    std::is_same_v<decltype(fvo::reference_or(std::declval<std::optional<int>&>(), std::declval<int&>())), int&>);

// A raw pointer explicitly models borrowed_nullable, including as an rvalue.
static_assert(std::is_same_v<decltype(fvo::reference_or(std::declval<int*>(), std::declval<int&>())), int&>);

// ==========================================================================
// A value result from an rvalue nullable that is not borrowed is the payload
// type. The alternative converts to it, or the call is ill-formed (see
// value_or_rvalue_view_fail.test.cpp): a different common type, such as
// string_view for a string payload, could refer into the expiring payload.
// ==========================================================================

// An rvalue owning nullable with an alternative whose common type is the
// payload type is unaffected.
static_assert(std::is_same_v<decltype(fvo::value_or(std::declval<std::optional<std::string>>(), "x")), std::string>);
static_assert(
    std::is_same_v<decltype(fvo::value_or(std::declval<std::optional<std::string>>(), std::declval<const char*>())),
                   std::string>);
static_assert(std::is_same_v<decltype(fvo::or_invoke(std::declval<std::optional<std::string>>(),
                                                     std::declval<const char* (*)()>())),
                             std::string>);

// An lvalue nullable is borrowed: the view is into an object the caller named.
static_assert(std::is_same_v<decltype(fvo::value_or(std::declval<std::optional<std::string>&>(),
                                                    std::declval<std::string_view>())),
                             std::string_view>);
static_assert(std::is_same_v<decltype(fvo::or_invoke(std::declval<std::optional<std::string>&>(),
                                                     std::declval<std::string_view (*)()>())),
                             std::string_view>);

// A borrowed rvalue does not own its referent, so mixed types still promote.
static_assert(std::is_same_v<decltype(fvo::value_or(std::declval<int*>(), std::declval<long>())), long>);
static_assert(std::is_same_v<decltype(fvo::value_or(std::declval<std::string*>(), std::declval<std::string_view>())),
                             std::string_view>);

// or_construct names its result type, so the same mandate applies to Ret (see
// or_construct_rvalue_view_fail.test.cpp). A decltype does not instantiate the
// body, so these are run in the test case below.
TEST_CASE("a result that lends keeps a fallback that cannot expire", "[rvalue][fallback]") {
    using namespace std::literals;
    static const std::string              named{"a named string, not in the small buffer"};
    const std::optional<std::string_view> none;
    // An lvalue fallback is an object the caller named.
    CHECK(fvo::value_or(none, named) == named);
    CHECK(fvo::or_invoke(none, []() -> const std::string& { return named; }) == named);
    CHECK(fvo::or_construct<std::string_view>(none, named) == named);
    // A temporary that itself lends leaves its referent alone.
    CHECK(fvo::value_or(none, "lit"sv) == "lit"sv);
    CHECK(fvo::or_invoke(none, [] { return "lit"sv; }) == "lit"sv);
    // A temporary of a non-class type owns nothing a view could be made into.
    CHECK(fvo::or_construct<std::string_view>(none, named.data(), std::size_t{7}) == "a named"sv);
    CHECK(fvo::value_or(none, "lit") == "lit"sv);
}

TEST_CASE("or_construct keeps an explicit Ret where the payload cannot expire", "[rvalue][or_construct]") {
    using namespace std::literals;
    // An rvalue owning nullable, with Ret the payload type.
    CHECK(fvo::or_construct<std::string>(std::optional<std::string>{}, "x") == "x");
    // An lvalue nullable: the view is into an object the caller named.
    const std::optional<std::string> named{"a long string, not in the small buffer"};
    CHECK(fvo::or_construct<std::string_view>(named, "x") == "a long string, not in the small buffer"sv);
    // A borrowed rvalue does not own its referent.
    int i = 4;
    CHECK(fvo::or_construct<long>(&i, 0L) == 4L);
    std::string s{"another string, also not in the small buffer"};
    CHECK(fvo::or_construct<std::string_view>(&s, "x") == "another string, also not in the small buffer"sv);
}

// ==========================================================================
// Bootstrap
// ==========================================================================

TEST_CASE("rvalue_nullable bootstrap", "[rvalue]") { CHECK(true); }

// ==========================================================================
// value_or
// ==========================================================================

TEST_CASE("value_or on an engaged rvalue optional moves the payload", "[rvalue][value_or]") {
    std::optional<Counted> o{Counted{7}};
    Counted::reset();

    auto r = fvo::value_or(std::move(o), Counted{0});

    CHECK(r.v == 7);
    CHECK(Counted::copies == 0);
    CHECK(Counted::moves == 1);
    // the optional is still engaged; its payload is moved-from, not destroyed
    CHECK(o.has_value());
}

TEST_CASE("free and member value_or agree on an rvalue optional", "[rvalue][value_or]") {
    std::optional<Counted> o{Counted{7}};
    Counted::reset();

    auto r = std::move(o).value_or(Counted{0});

    CHECK(r.v == 7);
    CHECK(Counted::copies == 0);
    CHECK(Counted::moves == 1);
}

TEST_CASE("value_or on an engaged rvalue expected moves the payload", "[rvalue][value_or]") {
#if FVO_HAS_STD_EXPECTED
    std::expected<Counted, int> e{Counted{7}};
    Counted::reset();

    auto r = fvo::value_or(std::move(e), Counted{0});

    CHECK(r.v == 7);
    CHECK(Counted::copies == 0);
    CHECK(Counted::moves == 1);
#else
    SUCCEED("std::expected unavailable on this toolchain");
#endif
}

// Handles do not own, so an rvalue handle leaves its referent alone.  These
// stay COPIES while the optional and expected cases above are MOVES.
TEST_CASE("value_or on engaged rvalue smart pointers copies the referent", "[rvalue][value_or]") {
    SECTION("shared_ptr") {
        auto p = std::make_shared<Counted>(7);
        Counted::reset();

        auto r = fvo::value_or(std::move(p), Counted{0});

        CHECK(r.v == 7);
        CHECK(Counted::copies == 1);
        CHECK(Counted::moves == 0);
    }

    SECTION("unique_ptr") {
        auto p = std::make_unique<Counted>(7);
        Counted::reset();

        auto r = fvo::value_or(std::move(p), Counted{0});

        CHECK(r.v == 7);
        CHECK(Counted::copies == 1);
        CHECK(Counted::moves == 0);
    }
}

TEST_CASE("value_or on a disengaged rvalue nullable takes the fallback", "[rvalue][value_or]") {
    std::optional<Counted> o;
    Counted::reset();

    auto r = fvo::value_or(std::move(o), Counted{3});

    CHECK(r.v == 3);
    // the fallback is an rvalue and is moved, on both sides of the question
    CHECK(Counted::copies == 0);
    CHECK(Counted::moves == 1);
}

// ==========================================================================
// or_invoke
// ==========================================================================

TEST_CASE("or_invoke on an engaged rvalue nullable moves the payload", "[rvalue][or_invoke]") {
    std::optional<Counted> o{Counted{7}};
    Counted::reset();

    auto r = fvo::or_invoke(std::move(o), [] { return Counted{0}; });

    CHECK(r.v == 7);
    CHECK(Counted::copies == 0);
    CHECK(Counted::moves == 1);
    CHECK(o.has_value());
}

// ==========================================================================
// or_construct
// ==========================================================================

TEST_CASE("or_construct on an engaged rvalue nullable moves the payload", "[rvalue][or_construct]") {
    std::optional<Counted> o{Counted{7}};
    Counted::reset();

    auto r = fvo::or_construct(std::move(o), 0);

    CHECK(r.v == 7);
    CHECK(Counted::copies == 0);
    CHECK(Counted::moves == 1);
    CHECK(o.has_value());
}

TEST_CASE("or_construct initializer_list overload, engaged rvalue nullable", "[rvalue][or_construct]") {
    struct FromList {
        int n = 0;
        FromList(std::initializer_list<int> il, int extra) : n(static_cast<int>(il.size()) + extra) {}
    };

    std::optional<FromList> o{FromList{{1, 2, 3}, 0}};

    auto r = fvo::or_construct(std::move(o), {1, 2}, 10);

    // engaged: the payload comes through, the list is never used
    CHECK(r.n == 3);
    CHECK(o.has_value());
}

TEST_CASE("or_invoke on a disengaged rvalue nullable calls the invocable", "[rvalue][or_invoke]") {
    std::optional<Counted> o;
    int                    calls = 0;
    Counted::reset();

    auto r = fvo::or_invoke(std::move(o), [&] {
        ++calls;
        return Counted{3};
    });

    CHECK(r.v == 3);
    CHECK(calls == 1);
}

TEST_CASE("or_construct on a disengaged rvalue nullable builds the fallback", "[rvalue][or_construct]") {
    std::optional<Counted> o;
    Counted::reset();

    auto r = fvo::or_construct(std::move(o), 3);

    CHECK(r.v == 3);
    // built in place from the arguments: neither copied nor moved
    CHECK(Counted::copies == 0);
    CHECK(Counted::moves == 0);
}

TEST_CASE("or_construct initializer_list overload, disengaged rvalue nullable", "[rvalue][or_construct]") {
    struct FromList {
        int n = 0;
        FromList(std::initializer_list<int> il, int extra) : n(static_cast<int>(il.size()) + extra) {}
    };

    std::optional<FromList> o;

    auto r = fvo::or_construct(std::move(o), {1, 2}, 10);

    CHECK(r.n == 12);
}

// ==========================================================================
// reference_or
// ==========================================================================

TEST_CASE("reference_or on an rvalue raw pointer stays a mutable reference", "[rvalue][reference_or]") {
    Counted  owned{7};
    Counted  fallback{3};
    Counted* p = &owned;
    Counted::reset();

    decltype(auto) r = fvo::reference_or(std::move(p), fallback);

    // Raw pointers opt in: destroying the pointer cannot destroy its referent.
    STATIC_REQUIRE(std::is_same_v<decltype(r), Counted&>);
    CHECK(Counted::copies == 0);
    CHECK(Counted::moves == 0);
    CHECK(&r == &owned);

    r.v = 11;
    CHECK(owned.v == 11);
}

// ==========================================================================
// A result that lends is made from an rvalue that lends: a payload that is
// itself a view, a fallback that is an lvalue, a literal or a view. A result
// that does not lend is made from anything, and a pointer result is left to
// convention.
// ==========================================================================

TEST_CASE("a result that lends is made from sources that lend", "[rvalue][lends]") {
    using namespace std::literals;
    const std::string named = "named";

    CHECK(fvo::value_or(std::optional<std::string_view>{"payload"sv}, named) == "payload");
    CHECK(fvo::value_or(std::optional<std::string_view>{}, named) == "named");
    CHECK(fvo::value_or(std::optional<std::string_view>{}, "literal") == "literal");
    CHECK(fvo::value_or(std::optional<std::string_view>{}, "view"sv) == "view");
    CHECK(fvo::or_invoke(std::optional<std::string_view>{}, [&] { return std::string_view(named); }) == "named");
    CHECK(fvo::or_construct<std::string_view>(std::optional<std::string_view>{}, named) == "named");
    CHECK(fvo::or_construct<std::string_view>(std::optional<std::string_view>{}, named.data(), 3) == "nam");

    std::optional<std::string> owner{"owner"};
    CHECK(fvo::or_construct<std::string_view>(owner, "d") == "owner");

    CHECK(fvo::value_or(std::optional<std::string>{}, std::string("owned")) == "owned");
    CHECK(fvo::value_or(std::optional<long>{}, 3) == 3L);

    static const char* const names[] = {"zero", "one"};
    CHECK(std::string_view(fvo::value_or(std::optional<const char*>{}, names[1])) == "one");
}
