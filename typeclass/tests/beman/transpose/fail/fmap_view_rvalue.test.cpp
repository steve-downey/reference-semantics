// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Must NOT compile: fmap over a temporary owner, with a function returning a
// view of its element, would hold a view of a destroyed element.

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
    (void)bt::fmap([](const emp &e) { return std::string_view(e.name); },
                   find_emp());
}
