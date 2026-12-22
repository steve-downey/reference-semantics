// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: error_or does not make a result that lends from a temporary alternative that does not.
// The error is a string_view, which would refer into the std::string.
// EXPECT: "error_or.s result type lends, and the alternative is a temporary that does not"
#include <beman/expected/expected.hpp>

#include <string>
#include <string_view>

using namespace beman::expected;

void test() {
    int  x = 0;
    auto r = expected<int&, std::string_view>(x).error_or(std::string("alternative"));
    (void)r;
}
