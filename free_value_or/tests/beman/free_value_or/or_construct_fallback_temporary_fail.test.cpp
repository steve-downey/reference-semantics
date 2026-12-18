// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: the string_view is constructed from a temporary string
// argument, destroyed at the end of the full-expression.

#include <beman/free_value_or/value_or.hpp>

#include <initializer_list>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>

void check() {
    (void)beman::free_value_or::or_construct<std::string_view>(std::optional<std::string_view>{},
                                                               std::string("a long string"));
}
