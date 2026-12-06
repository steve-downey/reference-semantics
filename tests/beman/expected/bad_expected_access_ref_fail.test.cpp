// tests/beman/expected/bad_expected_access_ref_fail.cpp              -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: bad_expected_access<E&> is ill-formed; value() throws a copy
// EXPECT: "bad_expected_access<E> requires E not to be a reference type"
#include <beman/expected/expected.hpp>
void test() {
    auto size = sizeof(beman::expected::bad_expected_access<int&>); // must not compile
    (void)size;
}
