// catalogue: temporary-refusal
// The control for transform_reference_from_rvalue_owner: the converting
// constructor refuses the same lend.
//
// EXPECT: rejected
#include <beman/expected/expected.hpp>

#include <string>

namespace ex = beman::expected;

// The payload owns storage, so that a read after its destruction is a read
// of released storage. GCC 13 does not diagnose a read of a trivially
// destructible temporary after its lifetime in a constant expression.
struct payload {
    std::string value;
};

constexpr ex::expected<payload, int> make() { return payload{"a string too long for the small buffer"}; }

constexpr bool keeps_a_handle() {
    ex::expected<const payload&, int> h = make();
    return h.has_value();
}

static_assert(keeps_a_handle());

int main() {}
