// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: common_type of a string payload and a string_view
// invoke result is string_view, a view into the payload of a temporary
// optional that is destroyed at the end of the full-expression.

#include <beman/free_value_or/value_or.hpp>

#include <optional>
#include <string>
#include <string_view>

void check() {
    using namespace std::literals;
    (void)beman::free_value_or::or_invoke(std::optional<std::string>{"a long string"}, [] { return "x"sv; });
}
