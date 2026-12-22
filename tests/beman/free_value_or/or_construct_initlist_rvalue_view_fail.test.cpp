// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: the initializer_list overload of or_construct, with an
// explicit span result from a vector payload, is a view into the payload of a
// temporary optional that is destroyed at the end of the full-expression.

#include <beman/free_value_or/value_or.hpp>

#include <optional>
#include <span>
#include <vector>

struct ints {
    std::span<const int> s;
    ints(std::initializer_list<int>) {}
    explicit ints(const std::vector<int>& v) : s(v) {}
};

void check() { (void)beman::free_value_or::or_construct<ints>(std::optional<std::vector<int>>{{1, 2, 3}}, {4, 5}); }
