// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: value_or does not make a result that lends from a temporary alternative that does not.
// The string_view would refer into the std::string, which ends with the full-expression.
// EXPECT: "value_or.s result type lends, and the alternative is a temporary that does not"
#include <beman/expected/expected.hpp>

#include <string>
#include <string_view>

using namespace beman::expected;

void test() {
    auto r = expected<std::string_view&, int>(unexpect, 1).value_or(std::string("alternative"));
    (void)r;
}
