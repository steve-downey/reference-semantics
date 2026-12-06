// tests/beman/transpose/reference_model.test.cpp                      -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// The reference-semantics model the instances are written against, pinned.
//
// beman.optional and beman.expected are vendored (docs/vendoring.md) and
// beman.expected is still moving. Each assertion here is a property of
// `optional<T&>` or `expected<T&, E>` that an instance in this library relies
// on, stated against the vendored headers as a consumer of beman::transpose
// reaches them. A pull from upstream that changes the model fails here, in
// terms of the model, before it fails somewhere inside an instance.
//
// The properties are the ones docs/coordination/reference-semantics-plan.md
// names: a reference alternative is a pointer; construction binds and never
// to a temporary; assignment rebinds; const and value category are shallow;
// converting to an owning wrapper copies.

#include <beman/expected/expected.hpp>
#include <beman/optional/optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <type_traits>
#include <utility>

namespace {

namespace bo = beman::optional;
namespace be = beman::expected;

// -- Storage: a pointer ------------------------------------------------------

static_assert(sizeof(bo::optional<int &>) == sizeof(int *));
static_assert(std::is_trivially_copyable_v<bo::optional<int &>>);
static_assert(std::is_trivially_copyable_v<be::expected<int &, int>>);

// An empty state exists for optional and not for expected.
static_assert(std::is_default_constructible_v<bo::optional<int &>>);
static_assert(!std::is_default_constructible_v<be::expected<int &, int>>);

// -- Binding: as a reference binds, and never to a temporary -----------------

static_assert(std::is_constructible_v<bo::optional<int &>, int &>);
static_assert(std::is_constructible_v<bo::optional<const int &>, int &>);
static_assert(!std::is_constructible_v<bo::optional<int &>, int>);
static_assert(!std::is_constructible_v<bo::optional<const int &>, int>);

static_assert(std::is_constructible_v<be::expected<int &, int>, int &>);
static_assert(!std::is_constructible_v<be::expected<int &, int>, int>);
static_assert(!std::is_constructible_v<be::expected<const int &, int>, int>);

// -- Const and value category: shallow for a reference, deep for a value ----

static_assert(std::is_same_v<
              decltype(*std::declval<const bo::optional<int &> &>()), int &>);
static_assert(
    std::is_same_v<decltype(*std::declval<bo::optional<int &> &&>()), int &>);
static_assert(
    std::is_same_v<decltype(*std::declval<const be::expected<int &, int> &>()),
                   int &>);
static_assert(std::is_same_v<
              decltype(*std::declval<be::expected<int &, int> &&>()), int &>);
static_assert(
    std::is_same_v<
        decltype(std::declval<be::expected<int, int &> &&>().error()), int &>);

static_assert(
    std::is_same_v<decltype(*std::declval<const bo::optional<int> &>()),
                   const int &>);
static_assert(
    std::is_same_v<decltype(*std::declval<bo::optional<int> &&>()), int &&>);

// -- Member types ------------------------------------------------------------
//
// `value_type` is what generic code names when it holds on to a value: a
// local, a member, a container element. For a wrapper over T& it is T, so
// that what such code materializes owns its storage. The reference is
// `decltype(*x)`.
//
// beman.expected once gave expected<T&, E>::value_type as T&. That was an
// error, not a second model, and the two libraries now agree.

static_assert(std::is_same_v<bo::optional<int &>::value_type, int>);
static_assert(std::is_same_v<be::expected<int &, int>::value_type, int>);
static_assert(std::is_same_v<be::expected<int, int &>::error_type, int &>);

// -- Value-returning observers return values ---------------------------------

static_assert(std::is_same_v<
              decltype(std::declval<bo::optional<const int &> &>().value_or(1)),
              int>);

// -- transform keeps a reference result --------------------------------------

constexpr auto identity_reference = [](int &value) -> int & { return value; };

static_assert(std::is_same_v<decltype(std::declval<bo::optional<int &> &>()
                                          .transform(identity_reference)),
                             bo::optional<int &>>);
static_assert(std::is_same_v<decltype(std::declval<bo::optional<int> &>()
                                          .transform(identity_reference)),
                             bo::optional<int &>>);
static_assert(std::is_same_v<decltype(std::declval<be::expected<int &, int> &>()
                                          .transform(identity_reference)),
                             be::expected<int &, int>>);

// -- Assignment rebinds, in every state --------------------------------------

constexpr auto assignment_rebinds() -> bool {
    int first = 1;
    int second = 2;

    bo::optional<int &> maybe{first};
    maybe = second;

    be::expected<int &, int> result{first};
    result = second;

    return first == 1 && &*maybe == &second && &*result == &second;
}
static_assert(assignment_rebinds());

} // namespace

// An expiring wrapper over a reference does not make its referent expire: the
// defect of `boost::optional<T&>`, where `o = std::move(r)` moved out of the
// object `r` referred to. Each case is one way out of a reference wrapper, and
// the instances use all of them. What the instances add on top is tested in
// reference_shallow_move.test.cpp.

TEST_CASE("converting a reference wrapper to an owning one copies the referent",
          "[reference_model]") {
    std::string referent = "bar";

    be::expected<std::string &, int> bound{referent};
    be::expected<std::string, int> owned{std::move(bound)};

    bo::optional<std::string &> maybe_bound{referent};
    bo::optional<std::string> maybe_owned{std::move(maybe_bound)};

    CHECK(referent == "bar");
    CHECK(*owned == "bar");
    CHECK(*maybe_owned == "bar");
}

TEST_CASE("assigning a reference wrapper to an owning one copies the referent",
          "[reference_model]") {
    std::string referent = "bar";

    SECTION("optional, disengaged target") {
        bo::optional<std::string &> bound{referent};
        bo::optional<std::string> owned;
        owned = std::move(bound);
        CHECK(*owned == "bar");
    }
    SECTION("optional, engaged target") {
        bo::optional<std::string &> bound{referent};
        bo::optional<std::string> owned{"x"};
        owned = std::move(bound);
        CHECK(*owned == "bar");
    }
    SECTION("expected, value") {
        be::expected<std::string &, int> bound{referent};
        be::expected<std::string, int> owned{std::in_place, "x"};
        owned = std::move(bound);
        CHECK(*owned == "bar");
    }
    SECTION("expected, value, target holding an error") {
        be::expected<std::string &, int> bound{referent};
        be::expected<std::string, int> owned{be::unexpect, 1};
        owned = std::move(bound);
        CHECK(*owned == "bar");
    }
    SECTION("expected, error") {
        be::expected<int, std::string &> bound{be::unexpect, referent};
        be::expected<int, std::string> owned{1};
        owned = std::move(bound);
        CHECK(owned.error() == "bar");
    }
    SECTION("expected<void>, error") {
        be::expected<void, std::string &> bound{be::unexpect, referent};
        be::expected<void, std::string> owned;
        owned = std::move(bound);
        CHECK(owned.error() == "bar");
    }

    CHECK(referent == "bar");
}

TEST_CASE("the error of a reference wrapper is copied out, not moved",
          "[reference_model]") {
    std::string referent = "bar";

    SECTION("converting construction") {
        be::expected<int, std::string &> bound{be::unexpect, referent};
        be::expected<int, std::string> owned{std::move(bound)};
        CHECK(owned.error() == "bar");
    }
    SECTION("from unexpected<E&>, construction") {
        be::expected<int, std::string> owned{
            be::unexpected<std::string &>(referent)};
        CHECK(owned.error() == "bar");
    }
    SECTION("from unexpected<E&>, assignment") {
        be::expected<int, std::string> owned{1};
        owned = be::unexpected<std::string &>(referent);
        CHECK(owned.error() == "bar");
    }
    SECTION("the rvalue accessor") {
        be::expected<int, std::string &> bound{be::unexpect, referent};
        std::string taken = std::move(bound).error();
        CHECK(taken == "bar");
    }

    CHECK(referent == "bar");
}

TEST_CASE("the observers of an expiring reference wrapper copy the referent",
          "[reference_model]") {
    std::string referent = "bar";
    const auto by_value = [](std::string value) { return value; };

    SECTION("optional") {
        bo::optional<std::string &> bound{referent};
        std::string taken = *std::move(bound);
        CHECK(taken == "bar");
        CHECK(std::move(bound).value_or(std::string{}) == "bar");
        CHECK(*std::move(bound).transform(by_value) == "bar");
    }
    SECTION("expected, value") {
        be::expected<std::string &, int> bound{referent};
        std::string taken = *std::move(bound);
        CHECK(taken == "bar");
        CHECK(std::move(bound).value() == "bar");
        CHECK(std::move(bound).value_or(std::string{}) == "bar");
        CHECK(*std::move(bound).transform(by_value) == "bar");
    }
    SECTION("expected, error") {
        be::expected<int, std::string &> bound{be::unexpect, referent};
        CHECK(std::move(bound).error_or(std::string{}) == "bar");
        CHECK(std::move(bound).transform_error(by_value).error() == "bar");
    }

    CHECK(referent == "bar");
}

// The control: the same spellings still move from a wrapper that owns its
// value, so the cases above do not pass because nothing ever moves.
TEST_CASE("converting an owning wrapper to another still moves",
          "[reference_model]") {
    bo::optional<std::string> maybe{"a string too long for the small buffer"};
    bo::optional<std::string> maybe_taken{std::move(maybe)};
    CHECK(maybe->empty());

    be::expected<std::string, int> result{
        std::in_place, "a string too long for the small buffer"};
    be::expected<std::string, int> result_taken{std::move(result)};
    CHECK(result->empty());
}

TEST_CASE("assignment rebinds and leaves the old referent alone",
          "[reference_model]") {
    std::string first = "first";
    std::string second = "second";

    bo::optional<std::string &> maybe{first};
    maybe = second;
    CHECK(first == "first");
    CHECK(&*maybe == &second);

    be::expected<std::string &, int> result{first};
    result = second;
    CHECK(first == "first");
    CHECK(&*result == &second);
}
