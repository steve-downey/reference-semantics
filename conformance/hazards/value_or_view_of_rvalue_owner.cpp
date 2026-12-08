// catalogue: value-result-lender
// The control for or_construct_view_of_rvalue_owner: value_or refuses it.
//
// NEEDS: std::reference_constructs_from_temporary_v
// EXPECT: rejected
#include <beman/free_value_or/value_or.hpp>

#include <optional>
#include <string>
#include <string_view>

namespace fvo = beman::free_value_or;

constexpr bool keeps_a_view() {
    std::string_view sv = fvo::value_or(
        std::optional<std::string>{"a string too long for the small buffer"},
        std::string_view{"fallback"});
    return sv.size() == 38;
}

static_assert(keeps_a_view());

int main() {}
