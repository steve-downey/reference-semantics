// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: and_then on an rvalue expected that owns its value does not return a handle into it.
// EXPECT: "may not"
#include <beman/expected/expected.hpp>

#include <string>
#include <utility>

using namespace beman::expected;

struct S {
    std::string s;
};

void test() {
    expected<S, int> e(S{"x"});
    (void)std::move(e).and_then([](const S& x) { return expected<const std::string&, int>(x.s); }); // must not compile
}
