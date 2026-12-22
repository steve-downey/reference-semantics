// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: value_or does not make a string_view from a temporary string fallback:
// the result would view a string destroyed at the end of the full-expression.
// EXPECT: "may not"
#include <beman/expected/expected.hpp>

#include <string>
#include <string_view>

using namespace beman::expected;

void test() {
    expected<std::string_view, int> e(unexpect, 1);
    (void)e.value_or(std::string("fallback")); // must not compile
}
