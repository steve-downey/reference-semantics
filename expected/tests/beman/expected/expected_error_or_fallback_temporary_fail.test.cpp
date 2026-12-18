// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: error_or does not make a string_view from a temporary string fallback.
// EXPECT: "may not"
#include <beman/expected/expected.hpp>

#include <string>
#include <string_view>

using namespace beman::expected;

void test() {
    expected<int, std::string_view> e(1);
    (void)e.error_or(std::string("fallback")); // must not compile
}
