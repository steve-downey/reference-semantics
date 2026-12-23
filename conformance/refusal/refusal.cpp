// conformance/refusal/refusal.cpp                                     -*-C++-*-
// Calls a rule says are ill-formed, and calls a rule says an operation accepts
// from an rvalue, one per compilation, selected by -DROW=<row struct> and
// -DCASE_<name>.  With -DCONTROL the same call is made from an lvalue, and must
// compile: for a refusal that is what shows the case fails for the reason the
// rule gives and not for another.  Which a case is, a refusal or an
// acceptance, is said where it is registered, in ../CMakeLists.txt.
// catalogue/rules.md#refusal-form, #value-result-lender, #reference-result-wrapping.

#include <conformance/rows.hpp>

#include <string>
#include <string_view>
#include <utility>

namespace {

using R = conformance::rows::ROW;
template <class X> using lent  = typename R::template lent<X>;
template <class X> using owner = typename R::template owner<X>;

struct S {
    std::string s;
};

#ifdef CONTROL
#define OPERAND(x) (x)
#else
#define OPERAND(x) std::move(x)
#endif

template <class X, class A> lent<X> make_lent(A&& a) {
    if constexpr (R::value_side || !R::converts)
        return lent<X>(std::forward<A>(a));
    else
        return lent<X>(beman::expected::unexpect, std::forward<A>(a));
}

template <class W, class F> auto side_transform(W&& w, F f) {
    if constexpr (R::value_side)
        return std::forward<W>(w).transform(f);
    else
        return std::forward<W>(w).transform_error(f);
}

template <class W, class F> auto side_and_then(W&& w, F f) {
    if constexpr (R::value_side)
        return std::forward<W>(w).and_then(f);
    else
        return std::forward<W>(w).or_else(f);
}

// A template, so that a branch for the other side is discarded.
template <class Rw> [[maybe_unused]] void run() {
#if defined(CASE_names_deleted)
    // refusal-form: a handle from a temporary referent is a deleted overload.
    S x{"x"};
    auto h = make_lent<const S>(OPERAND(x));
#elif defined(CASE_fallback_temporary)
    // value-result-lender: a fallback temporary may not become a borrowed result.
    auto o = Rw::template own<std::string_view>(std::string_view("o"));
    std::string fallback("fallback");
    if constexpr (Rw::value_side)
        (void)o.value_or(OPERAND(fallback));
    else
        (void)o.error_or(OPERAND(fallback));
#elif defined(CASE_transform_handle)
    // value-result-lender, "What a function returns": a borrowed result made
    // from an rvalue owner is accepted, and is the caller's to keep.
    auto o = R::own(S{"o"});
    (void)side_transform(OPERAND(o), [](const S& s) { return std::string_view(s.s); });
#elif defined(CASE_and_then_handle)
    // value-result-lender, "What a function returns": a lent handle returned
    // from an rvalue owner's continuation is accepted.
    auto o = R::own(S{"o"});
    (void)side_and_then(OPERAND(o), [](const S& s) { return make_lent<const std::string>(s.s); });
#elif defined(CASE_transform_reference)
    // reference-result-wrapping: a reference result on an rvalue owner is
    // wrapped, as on an lvalue.
    auto o = R::own(S{"o"});
    (void)side_transform(OPERAND(o), [](const S& s) -> const std::string& { return s.s; });
#else
#error "no case selected"
#endif
}

} // namespace

int main() { run<R>(); }
