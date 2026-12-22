// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: the result type string_view lends, and the constructor
// argument is a temporary string, destroyed at the end of the full-expression.

#include <beman/free_value_or/value_or.hpp>

#include <optional>
#include <string>
#include <string_view>

void check(const std::optional<std::string_view>& o) {
    (void)beman::free_value_or::or_construct<std::string_view>(o, std::string("x"));
}
