// tests/beman/transpose/reference_shallow_move.test.cpp              -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// An expiring wrapper over a reference does not make its referent expire.
//
// `optional<T&>` and `expected<T&, E>` lend an object they do not own, so an
// rvalue wrapper says nothing about the object: `*std::move(o)` is `T&`. Code
// that reads the wrapper first and moves the result, `std::move(*o)`, moves
// from the lender's object instead. That is the `boost::optional<T&>` defect,
// where assigning an expiring `optional<T&>` to an `optional<U>` moved out of
// the referent. The two spellings are the same for a wrapper that owns its
// value and cannot be told apart by reading them, so what is tested is the
// referent afterwards.
//
// Unlike reference_current_state.test.cpp this file is permanent. No open
// question in docs/transpose/decisions.md has an answer that lets an instance
// move from a referent; the rulings change what a callable is handed and what
// a result holds, and every one of them leaves the lender's object alone. A
// stage that makes a new path reachable for a reference context adds its case
// here.
//
// The std half needs `std::optional<T&>`, as the first half of the
// current-state file does. The instances have no beman half yet
// (docs/transpose/decisions.md#context-family-keying); the wrappers' own
// conversions are in reference_model.test.cpp.

#include <beman/transpose.hpp>

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <utility>

namespace bt = beman::transpose;

namespace {

// Says whether it was moved from, where a moved-from std::string only
// usually does.
struct lent {
    int payload = 0;
    bool moved_from = false;

    explicit lent(int value) : payload(value) {}
    lent(const lent &other) = default;
    lent(lent &&other) noexcept : payload(other.payload) {
        other.moved_from = true;
    }
    auto operator=(const lent &other) -> lent & = default;
    auto operator=(lent &&other) noexcept -> lent & {
        payload = other.payload;
        other.moved_from = true;
        return *this;
    }
};

// Takes its argument by value: handed an rvalue it moves, handed an lvalue it
// copies. This is the callable that finds a stolen referent.
[[maybe_unused]] auto keep(lent value) -> lent { return value; }

[[maybe_unused]] auto keep_optional(lent value) -> std::optional<lent> {
    return std::optional<lent>{std::move(value)};
}

[[maybe_unused]] auto keep_both(lent first, lent second) -> int {
    return first.payload + second.payload;
}

} // namespace

// The control. An rvalue operand that owns its value is moved from, which is
// what `invoke` documents, so the cases below do not pass because nothing
// ever moves.
TEST_CASE("invoke moves from an expiring owning operand",
          "[reference_shallow_move]") {
    std::optional<lent> owner{std::in_place, 1};

    auto result =
        bt::applicative<std::optional<lent>>.invoke(keep, std::move(owner));

    REQUIRE(result.has_value());
    CHECK(result->payload == 1);
    CHECK(owner->moved_from);
}

#if defined(__cpp_lib_optional) && __cpp_lib_optional >= 202506L

// What an rvalue reference operand presents is the referent as an lvalue.
static_assert(
    std::is_same_v<bt::detail::contained_ref_t<std::optional<lent &>>, lent &>);
static_assert(
    std::is_same_v<bt::detail::contained_ref_t<std::optional<lent>>, lent &&>);

TEST_CASE("invoke does not move from the referent of an expiring operand",
          "[reference_shallow_move]") {
    lent referent{1};
    std::optional<lent &> borrowed{referent};

    auto result = bt::applicative<std::optional<lent &>>.invoke(
        keep, std::move(borrowed));

    REQUIRE(result.has_value());
    CHECK(result->payload == 1);
    CHECK_FALSE(referent.moved_from);
}

TEST_CASE("invoke moves from the owning operand and not from the referent",
          "[reference_shallow_move]") {
    lent referent{1};
    std::optional<lent &> borrowed{referent};
    std::optional<lent> owner{std::in_place, 2};

    auto result = bt::applicative<std::optional<lent>>.invoke(
        keep_both, std::move(owner), std::move(borrowed));

    REQUIRE(result.has_value());
    CHECK(*result == 3);
    CHECK(owner->moved_from);
    CHECK_FALSE(referent.moved_from);
}

TEST_CASE("fmap does not move from the referent of an expiring operand",
          "[reference_shallow_move]") {
    lent referent{1};
    std::optional<lent &> borrowed{referent};

    auto through_object =
        bt::functor<std::optional<lent &>>.fmap(keep, std::move(borrowed));
    CHECK(through_object.has_value());
    CHECK_FALSE(referent.moved_from);

    borrowed = referent;
    auto through_operation = bt::fmap(keep, std::move(borrowed));
    CHECK(through_operation.has_value());
    CHECK_FALSE(referent.moved_from);
}

TEST_CASE("bind does not move from the referent of an expiring operand",
          "[reference_shallow_move]") {
    lent referent{1};
    std::optional<lent &> borrowed{referent};

    auto result = bt::monad<std::optional<lent &>>.bind(std::move(borrowed),
                                                        keep_optional);

    REQUIRE(result.has_value());
    CHECK(result->payload == 1);
    CHECK_FALSE(referent.moved_from);
}

#endif // optional<T&> in the standard library
