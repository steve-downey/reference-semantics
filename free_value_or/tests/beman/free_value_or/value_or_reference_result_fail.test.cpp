// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: an explicitly named reference result binds to the
// temporary materialized from the alternative and dangles on return. The
// nullable is an lvalue so that only the reference-result Mandate applies.

#include <beman/free_value_or/value_or.hpp>

#include <optional>

void check() {
    std::optional<int> empty;
    (void)beman::free_value_or::value_or<std::optional<int>&, int, const int&>(empty, 2);
}
