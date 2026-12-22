// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: the result type lends, and an initializer_list refers to
// an array that ends with the full-expression.

#include <beman/free_value_or/value_or.hpp>

#include <initializer_list>
#include <optional>
#include <ranges>

struct ints_view {
    const int* first = nullptr;
    const int* last  = nullptr;
    ints_view()      = default;
    ints_view(std::initializer_list<int> il) : first(il.begin()), last(il.end()) {}
    const int* begin() const { return first; }
    const int* end() const { return last; }
};
template <>
inline constexpr bool std::ranges::enable_borrowed_range<ints_view> = true;

void check(const std::optional<ints_view>& o) { (void)beman::free_value_or::or_construct(o, {1, 2, 3}); }
