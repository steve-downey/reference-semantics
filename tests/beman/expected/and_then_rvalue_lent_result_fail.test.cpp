// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: and_then on an rvalue expected that owns its value does not return an expected that lends.
// EXPECT: "and_then on an rvalue expected that owns its value cannot return an expected that lends"
#include <beman/expected/expected.hpp>

#include <string>
#include <utility>

using namespace beman::expected;

struct named {
    std::string name;
};

void test() {
    auto r = expected<named, int>(named{"a"}).and_then([](named&& n) { return expected<const named&, int>(n); });
    (void)r;
}
