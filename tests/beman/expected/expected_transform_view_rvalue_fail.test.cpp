// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: transform on an rvalue expected that owns its value does not return a view into it.
// EXPECT: "may not"
#include <beman/expected/expected.hpp>

#include <string>
#include <string_view>
#include <utility>

using namespace beman::expected;

struct S {
    std::string s;
};

void test() {
    expected<S, int> e(S{"x"});
    (void)std::move(e).transform([](const S& x) { return std::string_view(x.s); }); // must not compile
}
