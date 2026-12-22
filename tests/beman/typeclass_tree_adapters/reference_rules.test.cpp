// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// fold_map over the trees and the rope hands the function each element in the
// container, not a copy: a result that refers to an element stays good while
// the container does.

#include <catch2/catch_test_macros.hpp>

#include <functional>
#include <string>
#include <string_view>
#include <vector>

#include <beman/fingertree.hpp>
#include <beman/transpose.hpp>
#include <beman/tree_algorithms.hpp>
#include <beman/typeclass_tree_adapters/finger_tree.hpp>

namespace bt = beman::transpose;
namespace ta = beman::tree_algorithms;
namespace ft = beman::fingertree::tree;

namespace {

std::string s(char c) { return std::string(40, c); }

// The addresses the function is handed, in order; the monoid ignores them.
struct addresses {
    using value_type = std::vector<const std::string*>;
    auto identity() const -> value_type { return {}; }
    auto combine(value_type a, const value_type& b) const -> value_type {
        a.insert(a.end(), b.begin(), b.end());
        return a;
    }
};
constexpr auto address_of = [](const std::string& x) { return std::vector<const std::string*>{&x}; };

template <class C>
auto handed(const C& c) {
    return bt::foldable<C>.fold_map(address_of, c, addresses{});
}

} // namespace

TEST_CASE("fold_map hands over the elements of a binary tree", "[reference][fold_map]") {
    using B      = ta::BinaryTree<std::string>;
    const auto t = B::node(s('b'), B::leaf(s('a')), B::leaf(s('c')));
    CHECK(handed(t) == std::vector{&t.left().value(), &t.value(), &t.right().value()});
}

TEST_CASE("fold_map hands over the elements of a fringe tree", "[reference][fold_map]") {
    using B      = ta::FringeTree<std::string>;
    const auto t = B::branch(B::leaf(s('a')), B::leaf(s('c')));
    CHECK(handed(t) == std::vector{&t.left().value(), &t.right().value()});
}

TEST_CASE("fold_map hands over the elements of a rose tree", "[reference][fold_map]") {
    const auto t = ta::rose<std::string>(s('b'), {ta::rose<std::string>(s('c'))});
    CHECK(handed(t) == std::vector{&t.inner.value, &t.inner.children[0].inner.value});
}

TEST_CASE("fold_map hands over the chunks of a rope", "[reference][fold_map]") {
    const auto                      rope = ft::FingerTreeRope<>::from_chunks(std::vector<std::string>{s('a'), s('c')});
    std::vector<const std::string*> in_rope;
    rope.backing_tree().for_each([&](const std::string& x) { in_rope.push_back(&x); });
    CHECK(in_rope.size() == 2);
    CHECK(handed(rope) == in_rope);
}
