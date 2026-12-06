// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: expected<void, E&> does not borrow its error from an rvalue expected<void, G> that owns it.
// The owned alternative is a temporary by the time the reference is used.
// EXPECT: "use of deleted function|call to deleted|invokes a deleted function"
// EXPECT: "attempting to reference"
#include <beman/expected/expected.hpp>

#include <utility>

using namespace beman::expected;

void test() {
    expected<void, const int&> e(expected<void, int>(unexpect, 1)); // must not compile
}
