// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: the common type of a string_view payload and a string
// fallback is string_view, a view into the fallback, a temporary destroyed at
// the end of the full-expression.

#include <beman/free_value_or/value_or.hpp>

#include <initializer_list>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>

void check() { (void)beman::free_value_or::value_or(std::optional<std::string_view>{}, std::string("a long string")); }
