// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: transform_error on an rvalue expected<void, E> that owns its error does not wrap a reference result.
// EXPECT: "transform_error: on an rvalue expected whose error neither is a reference nor lends"
#include <beman/expected/expected.hpp>

#include <string>
#include <utility>

using namespace beman::expected;

struct named {
    std::string name;
};

void test() {
    auto r = expected<void, named>(unexpect, named{"a"}).transform_error([](named&& n) -> const std::string& {
        return n.name;
    });
    (void)r;
}
