// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: a view constructed from an initializer_list refers to its
// array, which ends with the caller's full-expression.

#include <beman/free_value_or/value_or.hpp>

#include <initializer_list>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>

struct int_view {
    const int* first = nullptr;
    const int* last  = nullptr;
    int_view()       = default;
    int_view(std::initializer_list<int> il) : first(il.begin()), last(il.end()) {}
    const int* begin() const { return first; }
    const int* end() const { return last; }
};
template <>
inline constexpr bool std::ranges::enable_borrowed_range<int_view> = true;

void check() { (void)beman::free_value_or::or_construct<int_view>(std::optional<int_view>{}, {1, 2, 3}); }
