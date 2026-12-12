// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: or_else on an rvalue expected that owns its error does not return a handle into it.
// EXPECT: "may not"
#include <beman/expected/expected.hpp>

#include <string>
#include <utility>

using namespace beman::expected;

struct S {
    std::string s;
};

void test() {
    expected<int, S> e(unexpect, S{"x"});
    (void)std::move(e).or_else(
        [](const S& x) { return expected<int, const std::string&>(unexpect, x.s); }); // must not compile
}
