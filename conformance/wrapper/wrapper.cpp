// conformance/wrapper/wrapper.cpp                                    -*-C++-*-
// The catalogue's rules for one wrapper row, selected by -DROW=<row struct>.
// Each case is named for the rule it checks: catalogue/rules.md#<slug>.

#include <conformance/check.hpp>
#include <conformance/rows.hpp>

#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace {

using R = conformance::rows::ROW;
template <class X> using lent  = typename R::template lent<X>;
template <class X> using owner = typename R::template owner<X>;

// A referent whose copy assignment is not trivial, so a write through a handle shows.
struct S {
    std::string s;
};

template <class W> using read_t = decltype(R::read(std::declval<W>()));

// Cases that apply only where the row offers an operation are templates on the
// row, so that a branch for an operation the row lacks is discarded.
template <class Rw> bool rebind_from_other_state() {
    if constexpr (requires(S& y) { Rw::other(y); }) {
        S a{"a"}, b{"b"};
        auto h = Rw::other(a);
        h      = Rw::bind(b);
        return &Rw::read(h) == &b && a.s == "a";
    } else
        return true;
}
template <class Rw> bool rebind_from_lvalue_owner() {
    using L = typename Rw::template lent<S>;
    using O = typename Rw::template owner<S>;
    if constexpr (std::is_assignable_v<L&, O&>) {
        S a{"a"};
        auto o = Rw::own(S{"o"});
        auto h = Rw::bind(a);
        h      = o;
        return &Rw::read(h) == &Rw::read(o) && a.s == "a";
    } else
        return true;
}
template <class Rw> bool rebind_from_referent() {
    using L = typename Rw::template lent<S>;
    if constexpr (std::is_assignable_v<L&, S&>) {
        S a{"a"}, b{"b"};
        auto h = Rw::bind(a);
        h      = b;
        return &Rw::read(h) == &b && a.s == "a" && b.s == "b";
    } else
        return true;
}

// handle-storage: a handle is a pointer.
// No larger than the owning form over a pointer, and a bare pointer where nothing else is held.
CONFORMANCE_STATIC("handle-storage", "size-of-a-pointer",
                   sizeof(lent<S>) <= sizeof(owner<S*>) && sizeof(lent<S>) >= sizeof(S*))
CONFORMANCE_STATIC("handle-storage", "trivially-copyable",
                   std::is_trivially_copyable_v<lent<S>> && std::is_trivially_copyable_v<lent<const S>> &&
                       std::is_trivially_copyable_v<lent<int>> && std::is_trivially_copyable_v<lent<const int>>)
CONFORMANCE_STATIC("handle-storage", "trivially-copy-assignable",
                   std::is_trivially_copy_assignable_v<lent<S>> &&
                       std::is_trivially_copy_assignable_v<lent<const S>> &&
                       std::is_trivially_copy_assignable_v<lent<int>>)
CONFORMANCE_STATIC("handle-storage", "trivially-move-assignable",
                   std::is_trivially_move_assignable_v<lent<S>> &&
                       std::is_trivially_move_assignable_v<lent<const S>> &&
                       std::is_trivially_move_assignable_v<lent<int>>)
CONFORMANCE_STATIC("handle-storage", "trivially-destructible", std::is_trivially_destructible_v<lent<S>>)
CONFORMANCE_CASE("handle-storage", "swap-exchanges-pointers") {
    S a{"a"}, b{"b"};
    auto h1 = R::bind(a), h2 = R::bind(b);
    using std::swap;
    swap(h1, h2);
    return &R::read(h1) == &b && &R::read(h2) == &a && a.s == "a" && b.s == "b";
}

// assignment-meaning: assignment rebinds, in every state, and never assigns through.
CONFORMANCE_CASE("assignment-meaning", "rebind-from-handle") {
    S a{"a"}, b{"b"};
    auto h  = R::bind(a);
    auto hb = R::bind(b);
    h       = hb;
    return &R::read(h) == &b && a.s == "a" && b.s == "b";
}
CONFORMANCE_CASE("assignment-meaning", "rebind-from-other-state") { return rebind_from_other_state<R>(); }
CONFORMANCE_CASE("assignment-meaning", "rebind-from-lvalue-owner") { return rebind_from_lvalue_owner<R>(); }
CONFORMANCE_CASE("assignment-meaning", "rebind-from-referent") { return rebind_from_referent<R>(); }
CONFORMANCE_STATIC("assignment-meaning", "rvalue-owner-refused",
                   !std::is_assignable_v<lent<const S>&, owner<S>&&> &&
                       !std::is_assignable_v<lent<const S>&, const owner<S>&&>)

// read-category: a handle's read is an lvalue in every category; an rvalue handle does not give.
CONFORMANCE_STATIC("read-category", "lvalue-in-every-category",
                   std::is_same_v<read_t<lent<S>&>, S&> && std::is_same_v<read_t<const lent<S>&>, S&> &&
                       std::is_same_v<read_t<lent<S>&&>, S&> && std::is_same_v<read_t<const lent<S>&&>, S&>)
CONFORMANCE_STATIC("read-category", "const-referent",
                   std::is_same_v<read_t<lent<const S>&&>, const S&> &&
                       std::is_same_v<read_t<lent<const S>&>, const S&>)

// temporary-refusal: an rvalue owner can give and cannot lend.
CONFORMANCE_STATIC("temporary-refusal", "prvalue-referent-refused", !R::template binds<const S, S>)
CONFORMANCE_STATIC("temporary-refusal", "xvalue-referent-refused", !R::template binds<const S, S&&>)
CONFORMANCE_STATIC("temporary-refusal", "lvalue-referent-binds",
                   R::template binds<S, S&> && R::template binds<const S, const S&>)
CONFORMANCE_STATIC("temporary-refusal", "rvalue-owner-refused",
                   !std::is_constructible_v<lent<const S>, owner<S>&&> &&
                       !std::is_constructible_v<lent<const S>, const owner<S>&&> &&
                       !std::is_constructible_v<lent<S>, owner<S>&&>)
CONFORMANCE_STATIC("temporary-refusal", "lvalue-owner-lends",
                   !R::converts ||
                   std::is_constructible_v<lent<S>, owner<S>&> &&
                       std::is_constructible_v<lent<const S>, const owner<S>&>)

// loan-passes-on: a handle lends on in every category; no conversion adds a right.
CONFORMANCE_STATIC("loan-passes-on", "handle-lends-on",
                   !R::converts ||
                   std::is_constructible_v<lent<const S>, lent<S>&> &&
                       std::is_constructible_v<lent<const S>, lent<S>&&> &&
                       std::is_constructible_v<lent<const S>, const lent<S>&> &&
                       std::is_constructible_v<lent<const S>, const lent<S>&&>)
CONFORMANCE_STATIC("loan-passes-on", "no-added-right",
                   !R::converts ||
                   !std::is_constructible_v<lent<S>, lent<const S>&> &&
                       !std::is_constructible_v<lent<S>, lent<const S>&&>)

// reference-result-wrapping: on an lvalue owner the member operation wraps the reference.
constexpr auto member_of = [](const S& s) -> const std::string& { return s.s; };
// The member transform on the row's lent side: transform for the value, transform_error for the error.
struct transform_side_fn {
    template <class W>
        requires(R::value_side && requires(W&& w) { std::forward<W>(w).transform(member_of); })
    constexpr auto operator()(W&& w) const {
        return std::forward<W>(w).transform(member_of);
    }
    template <class W>
        requires(!R::value_side && requires(W&& w) { std::forward<W>(w).transform_error(member_of); })
    constexpr auto operator()(W&& w) const {
        return std::forward<W>(w).transform_error(member_of);
    }
};
constexpr transform_side_fn transform_side{};
template <class Rw> bool wraps_and_refers() {
    if constexpr (std::is_invocable_v<transform_side_fn, typename Rw::template owner<S>&>) {
        auto o = Rw::own(S{"o"});
        auto r = transform_side(o);
        return std::is_same_v<decltype(Rw::read(r)), const std::string&> && &Rw::read(r) == &Rw::read(o).s;
    } else
        return true;
}
CONFORMANCE_CASE("reference-result-wrapping", "lvalue-owner-wraps") { return wraps_and_refers<R>(); }

} // namespace

int main(int argc, char** argv) { return conformance::main(argc, argv, R::name, R::labels); }
