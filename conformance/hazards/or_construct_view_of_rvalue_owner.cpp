// catalogue: value-result-lender
// Does or_construct let a handle out of an rvalue owner?
//
// value_or and or_invoke refuse a result type other than the payload's own
// when the nullable is an rvalue that is not borrowed. This asks the same of
// or_construct with an explicit result type.
//
// NEEDS: std::reference_constructs_from_temporary_v
// EXPECT: compiles
// With -DREAD the result is read after the owner is gone, in a constant
// expression, where a read outside an object's lifetime is diagnosed.
// EXPECT-READ: rejected
#include <beman/free_value_or/value_or.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace fvo = beman::free_value_or;

constexpr bool keeps_a_view() {
    std::string_view sv = fvo::or_construct<std::string_view>(
        std::optional<std::string>{"a string too long for the small buffer"},
        "fallback");
#ifdef READ
    return sv[0] == 'a';
#else
    return sv.size() == 38;
#endif
}

static_assert(keeps_a_view());

int main() {}
