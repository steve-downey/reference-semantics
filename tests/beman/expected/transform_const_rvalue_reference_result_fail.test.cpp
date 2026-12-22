// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: transform on a const rvalue expected that owns its value does not wrap a reference result.
// The operation cannot tell a named owner that outlives the call from a temporary, so both are refused.
// EXPECT: "transform: on an rvalue expected whose value neither is a reference nor lends"
#include <beman/expected/expected.hpp>

#include <string>
#include <utility>

using namespace beman::expected;

struct named {
    std::string name;
};

void test() {
    const expected<named, int> owner(named{"a"});
    auto r = std::move(owner).transform([](const named& n) -> const std::string& { return n.name; });
    (void)r;
}
