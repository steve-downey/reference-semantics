// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: transform on an rvalue expected that owns its value does not wrap a reference result.
// The callable returns a reference into the value, which ends with the full-expression.
// EXPECT: "transform: on an rvalue expected whose value neither is a reference nor lends"
#include <beman/expected/expected.hpp>

#include <string>
#include <utility>

using namespace beman::expected;

struct named {
    std::string name;
};

void test() {
    auto r = expected<named, int>(named{"a"}).transform([](named&& n) -> const std::string& { return n.name; });
    (void)r;
}
