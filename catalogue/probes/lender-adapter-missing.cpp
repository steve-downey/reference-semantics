// Without free_value_or's adapter, expected<T&, E> is not declared a lender,
// and reference_or refuses an rvalue of it; with -DADAPT it compiles and runs.
// See catalogue/rules.md#lending-declaration.
#include <beman/expected/expected.hpp>
#include <beman/free_value_or/value_or.hpp>
#ifdef ADAPT
#include <beman/free_value_or/beman_expected.hpp>
#endif
#include <string>
int main() {
    std::string s = "x";
    beman::expected::expected<std::string&, int> e(s);
    std::string d = "d";
    auto&& r = beman::free_value_or::reference_or(std::move(e), d);
    return r.size() == 1 ? 0 : 1;
}
