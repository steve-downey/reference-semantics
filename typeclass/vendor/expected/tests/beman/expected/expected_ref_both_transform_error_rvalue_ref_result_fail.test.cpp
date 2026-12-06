// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: transform_error on expected<T&,E&> Mandates that G is a valid argument for
// unexpected. An lvalue reference is one; an rvalue reference is not.
// EXPECT: "G must be an object type or an lvalue reference to one"
#include <beman/expected/expected.hpp>
#include <utility>
void test() {
    static int                            s   = 0;
    int                                   err = 0;
    beman::expected::expected<int&, int&> e(beman::expected::unexpect, err);
    // G = int&&
    e.transform_error([](int&) -> int&& { return std::move(s); });
}
