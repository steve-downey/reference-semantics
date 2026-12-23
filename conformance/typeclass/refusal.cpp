// conformance/typeclass/refusal.cpp                                   -*-C++-*-
// Calls to the typeclass verbs with a function whose result lends, one per
// compilation, selected by -DCASE_<name>.  With -DCONTROL the operand is an
// lvalue.  Since 23 December 2026 the rule is that fmap and bind accept each
// of these from an rvalue as from an lvalue, so both compilations must
// succeed; until then the rvalue one was a refusal.
// catalogue/rules.md#value-result-lender, "What a function returns".

#include <beman/transpose/optional.hpp>

#include <optional>
#include <string>
#include <string_view>
#include <utility>

namespace bt = beman::transpose;

namespace {

struct emp {
    std::string name;
};
std::optional<emp>                find(int) { return emp{std::string(64, 'x')}; }
std::optional<const std::string&> name(const emp& e) { return e.name; }

#ifdef CONTROL
#define OPERAND(x) (x)
#else
#define OPERAND(x) std::move(x)
#endif

[[maybe_unused]] void run() {
    auto o = find(1);
#if defined(CASE_bind_handle)
    // A function returning a lent handle into the element, bound over an rvalue owner.
    (void)bt::bind(OPERAND(o), name);
#elif defined(CASE_fmap_view)
    // A function returning a borrowed view into the element, mapped over an rvalue owner.
    (void)bt::fmap([](const emp& e) { return std::string_view(e.name); }, OPERAND(o));
#elif defined(CASE_fmap_handle)
    // A function returning a lent handle into the element, mapped over an rvalue owner.
    (void)bt::fmap(name, OPERAND(o));
#else
#error "no case selected"
#endif
}

} // namespace

int main() { run(); }
