// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Standard and framework headers precede the library's own: under the module
// build the library headers are imports, and gcc and msvc cannot include a
// standard header after an import.
#include <catch2/catch_test_macros.hpp>

#include <string>
#include <type_traits>
#include <utility>

#include <beman/tree_algorithms/box.hpp>
#include <beman/tree_algorithms/box.hpp> // Re-inclusion: verifies include guard

using beman::tree_algorithms::Box;
using beman::tree_algorithms::make_box;

static_assert(std::is_default_constructible_v<Box<int>>);

namespace {

// Box is aggregate-friendly: a struct holding a Box stays an aggregate and
// can be aggregate-initialised (nullable default, no explicit default ctor).
struct BoxAggregate {
    Box<int> boxed;
    int      tag = 0;
};

static_assert(std::is_aggregate_v<BoxAggregate>);
static_assert(BoxAggregate{}.tag == 0);
static_assert(BoxAggregate{}.boxed.ptr == nullptr);
static_assert(BoxAggregate{Box<int>{}, 3}.tag == 3);

constexpr auto box_deep_copy_roundtrip() -> bool {
    auto     b1 = make_box<int>(7);
    Box<int> b2 = b1;
    bool     ok = (*b1 == *b2) && (b1 == b2);
    *b2         = 99;
    ok          = ok && (*b1 == 7) && (*b2 == 99) && !(b1 == b2);
    return ok;
}

static_assert(box_deep_copy_roundtrip());

// A node that holds its successor through a Box.
struct Chain {
    int        value = 0;
    Box<Chain> next;
};

// Replacing a node by its successor assigns from inside what the Box holds.
constexpr auto box_assign_from_inside(bool by_move) -> int {
    Chain chain{1, make_box<Chain>(2, make_box<Chain>(3, Box<Chain>{}))};
    if (by_move)
        chain = std::move(*chain.next);
    else
        chain = *chain.next;
    return chain.value * 10 + chain.next->value;
}

static_assert(box_assign_from_inside(true) == 23);
static_assert(box_assign_from_inside(false) == 23);

// Copying throws when armed, to check what a failed assignment leaves.
struct ThrowOnCopy {
    inline static bool armed = false;
    std::string        text;
    explicit ThrowOnCopy(std::string t) : text(std::move(t)) {}
    ThrowOnCopy(const ThrowOnCopy& other) : text(other.text) {
        if (armed)
            throw 1;
    }
};

} // namespace

TEST_CASE("Box - MakeBoxInt", "[tree_algorithms::box]") {
    auto b = make_box<int>(42);
    CHECK(*b == 42);
}

TEST_CASE("Box - MakeBoxString", "[tree_algorithms::box]") {
    auto b = make_box<std::string>("hello");
    CHECK(*b == "hello");
}

TEST_CASE("Box - DeepCopyOnCopy", "[tree_algorithms::box]") {
    auto     b1 = make_box<int>(7);
    Box<int> b2 = b1;
    CHECK(*b1 == *b2);
    *b2 = 99;
    CHECK(*b1 == 7);
    CHECK(*b2 == 99);
}

TEST_CASE("Box - AssignFromInsideWhatItHolds", "[tree_algorithms::box]") {
    CHECK(box_assign_from_inside(true) == 23);
    CHECK(box_assign_from_inside(false) == 23);
}

TEST_CASE("Box - ThrowingCopyLeavesTargetUnchanged", "[tree_algorithms::box]") {
    auto target        = make_box<ThrowOnCopy>(std::string(40, 't'));
    auto source        = make_box<ThrowOnCopy>(std::string(40, 's'));
    ThrowOnCopy::armed = true;
    CHECK_THROWS(target = source);
    ThrowOnCopy::armed = false;
    CHECK(target->text == std::string(40, 't'));
}
