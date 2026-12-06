// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// NEGATIVE: expected<T, E&> does not borrow its error from a const rvalue expected<U, G> that
// owns it. Without the deleted const&& overload the const& one would accept it.
// The owned alternative is a temporary by the time the reference is used.
// EXPECT: "use of deleted function|call to deleted|invokes a deleted function"
// EXPECT: "attempting to reference"
#include <beman/expected/expected.hpp>

#include <utility>

using namespace beman::expected;

void test() {
    const expected<int, int>  owner(unexpect, 1);
    expected<int, const int&> e(std::move(owner)); // must not compile
}
