// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: a function returning expected<T&, E> cannot return a local expected<U, G> that
// owns its value. The operand of the return is an rvalue, so the deleted constructor is
// selected; the lvalue constructor, which would return a dangling reference, is not tried.
// EXPECT: "use of deleted function|call to deleted|invokes a deleted function"
// EXPECT: "attempting to reference"
#include <beman/expected/expected.hpp>

using namespace beman::expected;

expected<const int&, int> test() {
    expected<int, int> local(1);
    return local; // must not compile
}
