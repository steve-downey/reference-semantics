// catalogue: reference-result-wrapping
// The same lend through beman.optional, which has shipped.
//
// NEEDS: std::reference_constructs_from_temporary_v
// EXPECT: compiles
// EXPECT-READ: rejected
#include <beman/optional/optional.hpp>

#include <string>

namespace opt = beman::optional;

// The payload owns storage, so that a read after its destruction is a read
// of released storage. GCC 13 does not diagnose a read of a trivially
// destructible temporary after its lifetime in a constant expression.
struct payload {
    std::string value;
};

constexpr opt::optional<payload> make() { return payload{"a string too long for the small buffer"}; }

constexpr bool keeps_a_handle() {
    opt::optional<const payload&> h =
        make().transform([](const payload& p) -> const payload& { return p; });
#ifdef READ
    return h->value[0] == 'a';
#else
    return h.has_value();
#endif
}

static_assert(keeps_a_handle());

int main() {}
