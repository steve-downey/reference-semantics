// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: expected<void, E&> cannot be constructed from an rvalue unexpected<G> that owns its error.
// The error lives in the unexpected, which is on its way out, so E& would dangle.
// The overload is deleted. An lvalue unexpected<G> lends its error, and an
// unexpected<G&> lends what it refers to in any value category.
// EXPECT: "use of deleted function|call to deleted|invokes a deleted function"
// EXPECT: "attempting to reference"
#include <beman/expected/expected.hpp>
using namespace beman::expected;
void test() {
    expected<void, int&> e = unexpected(7); // must not compile
}
