// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: transform_error on an rvalue expected<T&, E> does not wrap a reference result into its owned error.
// The value is lent and the error is not, and the callable reads the error.
// EXPECT: "transform_error on an rvalue expected that owns its error cannot return a reference"
#include <beman/expected/expected.hpp>

#include <string>
#include <utility>

using namespace beman::expected;

struct named {
    std::string name;
};

void test() {
    auto r = expected<int&, named>(unexpect, named{"a"}).transform_error([](named&& n) -> const std::string& {
        return n.name;
    });
    (void)r;
}
