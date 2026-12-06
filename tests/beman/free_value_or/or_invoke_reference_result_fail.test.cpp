// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: an explicitly named reference result binds to the
// temporary returned by the invocable and dangles on return. The nullable is
// an lvalue so that only the reference-result Mandate applies.

#include <beman/free_value_or/value_or.hpp>

#include <optional>

using F = int (*)();
int two() { return 2; }

void check() {
    std::optional<int> empty;
    (void)beman::free_value_or::or_invoke<std::optional<int>&, F, const int&>(empty, &two);
}
