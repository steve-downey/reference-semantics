// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: expected<T, E&> does not borrow its error from an rvalue expected<U, G> that owns it.
// The owned alternative is a temporary by the time the reference is used.
// EXPECT: "use of deleted function|call to deleted|invokes a deleted function"
// EXPECT: "attempting to reference"
#include <beman/expected/expected.hpp>

#include <utility>

using namespace beman::expected;

void test() {
    expected<int, const int&> e(expected<int, int>(unexpect, 1)); // must not compile
}
