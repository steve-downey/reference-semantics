// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: the result is a string_view into the string the
// invocable returns, a temporary destroyed before or_invoke returns.

#include <beman/free_value_or/value_or.hpp>

#include <initializer_list>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>

void check() {
    (void)beman::free_value_or::or_invoke(std::optional<std::string_view>{},
                                          [] { return std::string("a long string"); });
}
