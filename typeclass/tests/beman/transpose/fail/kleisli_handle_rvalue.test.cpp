// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: the composition binds f's temporary result with g, which
// returns a handle into its element.

#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include <beman/transpose/monad.hpp>
#include <beman/transpose/optional.hpp>

namespace bt = beman::transpose;

namespace {
struct emp {
    std::string name;
};
std::optional<emp> find_emp() { return emp{std::string(64, 'x')}; }
std::optional<const std::string &> name(const emp &e) { return e.name; }
} // namespace

void check() {
    const auto &m = bt::monad<std::optional<emp>>;
    auto k = m.kleisli([](int) { return find_emp(); }, name);
    (void)k(1);
}
