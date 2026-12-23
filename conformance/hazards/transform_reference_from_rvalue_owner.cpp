// catalogue: reference-result-wrapping
// A member transform on an rvalue owner, with a callable that returns a
// reference to its argument, yields a handle. Is it refused, as the
// converting constructor from the same rvalue owner is?
//
// It is not: from 10 to 23 December 2026 it was, and the ruling of
// 23 December accepts it and states the caller's obligation.
//
// EXPECT: compiles
// EXPECT-READ: rejected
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
    ex::expected<const payload&, int> h =
        make().transform([](const payload& p) -> const payload& { return p; });
#ifdef READ
    return h->value[0] == 'a';
#else
    return h.has_value();
#endif
}

static_assert(keeps_a_handle());

int main() {}
