// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: the result type string_view lends, and the invocable
// returns a temporary string, destroyed at the end of the full-expression.

#include <beman/free_value_or/value_or.hpp>

#include <optional>
#include <string>
#include <string_view>

void check(const std::optional<std::string_view>& o) {
    (void)beman::free_value_or::or_invoke(o, [] { return std::string("x"); });
}
