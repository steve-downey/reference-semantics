// conformance/free_value_or/runtime.cpp                               -*-C++-*-
// The free_value_or functions: what they declare and what they do to a lender.
// catalogue/rules.md#lending-declaration, #consumer-conduct.

#include <conformance/check.hpp>

#include <beman/expected/expected.hpp>
#include <beman/optional/optional.hpp>
#include <beman/free_value_or/free_value_or.hpp>
// The declarations for the beman types are made by these adapters, not by the types' own headers.
#include <beman/free_value_or/beman_expected.hpp>
#include <beman/free_value_or/beman_optional.hpp>

#include <optional>
#include <string>
#include <utility>

namespace fvo = beman::free_value_or;

namespace {

struct S {
    std::string s;
};

// lending-declaration: the handles declare that they lend; owners do not.
CONFORMANCE_STATIC("lending-declaration", "handles-declare",
                   fvo::borrowed_nullable<std::optional<S&>> && fvo::borrowed_nullable<S*> &&
                       fvo::borrowed_nullable<beman::optional::optional<S&>> &&
                       fvo::borrowed_nullable<beman::expected::expected<S&, int>>)
CONFORMANCE_STATIC("lending-declaration", "rvalue-handles-declare",
                   fvo::borrowed_nullable<std::optional<S&>&&> &&
                       fvo::borrowed_nullable<beman::expected::expected<S&, int>&&>)
CONFORMANCE_STATIC("lending-declaration", "owners-do-not",
                   !fvo::borrowed_nullable<std::optional<S>> && !fvo::borrowed_nullable<std::optional<S>&&> &&
                       !fvo::borrowed_nullable<beman::expected::expected<S, int>>)
// An lvalue's own lifetime stands in for the loan's term (catalogue: lending-default).
CONFORMANCE_STATIC("lending-declaration", "lvalue-owner-is-borrowed", fvo::borrowed_nullable<std::optional<S>&>)

// consumer-conduct: an rvalue handle reads as an lvalue, so nothing is moved from the referent.
template <class H> bool no_steal(H&& make) {
    S    a{std::string(64, 'x')};
    auto v = fvo::value_or(make(a), S{"d"});
    auto w = fvo::or_invoke(make(a), [] { return S{"d"}; });
    auto x = fvo::or_construct(make(a));
    return a.s.size() == 64 && v.s.size() == 64 && w.s.size() == 64 && x.s.size() == 64;
}
CONFORMANCE_CASE("consumer-conduct", "no-steal-std-optional") {
    return no_steal([](S& a) { return std::optional<S&>(a); });
}
CONFORMANCE_CASE("consumer-conduct", "no-steal-beman-optional") {
    return no_steal([](S& a) { return beman::optional::optional<S&>(a); });
}
CONFORMANCE_CASE("consumer-conduct", "no-steal-expected") {
    return no_steal([](S& a) { return beman::expected::expected<S&, int>(a); });
}
CONFORMANCE_CASE("consumer-conduct", "no-steal-pointer") {
    return no_steal([](S& a) { return &a; });
}

// reference_or returns the referent, or the fallback, itself.
CONFORMANCE_CASE("temporary-refusal", "reference-or-refers") {
    S                 a{"a"}, f{"f"};
    std::optional<S&> h(a), e;
    return &fvo::reference_or(h, f) == &a && &fvo::reference_or(e, f) == &f;
}

} // namespace

int main(int argc, char** argv) { return conformance::main(argc, argv, "free-value-or", ""); }
