// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: transform_error on an rvalue expected<void, E> that owns its error does not wrap a reference into it.
// EXPECT: "may not"
#include <beman/expected/expected.hpp>

#include <string>
#include <utility>

using namespace beman::expected;

struct S {
    std::string s;
};

void test() {
    expected<void, S> e(unexpect, S{"x"});
    (void)std::move(e).transform_error([](const S& x) -> const std::string& { return x.s; }); // must not compile
}
