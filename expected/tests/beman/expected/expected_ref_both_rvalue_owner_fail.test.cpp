// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: expected<T&, E&> does not borrow from an rvalue expected<U, G> that owns either side,
// whichever alternative it holds: the refusal is decided on types.
// The owned alternative is a temporary by the time the reference is used.
// EXPECT: "use of deleted function|call to deleted|invokes a deleted function"
// EXPECT: "attempting to reference"
#include <beman/expected/expected.hpp>

#include <utility>

using namespace beman::expected;

void test() {
    int                              i = 1;
    expected<int&, int>              source(i);
    expected<const int&, const int&> e(std::move(source)); // must not compile
}
