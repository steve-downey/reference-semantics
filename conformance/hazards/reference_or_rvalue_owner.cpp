// catalogue: temporary-refusal, lending-declaration
// reference_or tests reference_constructs_from_temporary on what the
// accessor yields, the form that refuses nothing for an rvalue owner.
// Does anything else refuse the rvalue owner?
//
// NEEDS: std::reference_constructs_from_temporary_v
// EXPECT: rejected
#include <beman/free_value_or/value_or.hpp>

#include <optional>
#include <string>

namespace fvo = beman::free_value_or;

const std::string& keeps_a_reference(const std::string& fallback) {
    return fvo::reference_or(std::optional<std::string>{"owned"}, fallback);
}

int main() {}
