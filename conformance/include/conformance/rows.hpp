// conformance/include/conformance/rows.hpp                           -*-C++-*-
#ifndef INCLUDED_CONFORMANCE_ROWS
#define INCLUDED_CONFORMANCE_ROWS

// One description per wrapper row of the audit matrix.
// A row names its lent form and its owning form over a referent type X,
// how a handle is bound to an lvalue, and its principal read.
// side is "value" when the lent alternative is the value, "error" when it is
// the error; the monadic operations a row offers are the ones on its side.
// converts is false for a row with no conversion between its specializations,
// as unexpected has none; the cases about lending by conversion do not apply.

#include <beman/expected/expected.hpp>
#include <beman/optional/optional.hpp>

#include <optional>
#include <type_traits>
#include <utility>

namespace conformance::rows {

struct beman_optional {
    static constexpr const char* name   = "beman-optional";
    static constexpr const char* labels = "do-not-repeat";
    static constexpr bool value_side    = true;
    static constexpr bool converts      = true;
    template <class X> using lent  = beman::optional::optional<X&>;
    template <class X> using owner = beman::optional::optional<X>;
    template <class X> static lent<X> bind(X& x) { return lent<X>(x); }
    template <class X> static owner<X> own(X x) { return owner<X>(std::move(x)); }
    template <class W> static decltype(auto) read(W&& w) { return *std::forward<W>(w); }
    template <class X> static lent<X> other(X&) { return lent<X>(); }
    template <class X, class A> static constexpr bool binds = std::is_constructible_v<lent<X>, A>;
};

struct std_optional {
    static constexpr const char* name   = "std-optional";
    static constexpr const char* labels = "do-not-repeat";
    static constexpr bool value_side    = true;
    static constexpr bool converts      = true;
    template <class X> using lent  = std::optional<X&>;
    template <class X> using owner = std::optional<X>;
    template <class X> static lent<X> bind(X& x) { return lent<X>(x); }
    template <class X> static owner<X> own(X x) { return owner<X>(std::move(x)); }
    template <class W> static decltype(auto) read(W&& w) { return *std::forward<W>(w); }
    template <class X> static lent<X> other(X&) { return lent<X>(); }
    template <class X, class A> static constexpr bool binds = std::is_constructible_v<lent<X>, A>;
};

struct expected_value {
    static constexpr const char* name   = "expected-value";
    static constexpr const char* labels = "";
    static constexpr bool value_side    = true;
    static constexpr bool converts      = true;
    template <class X> using lent  = beman::expected::expected<X&, int>;
    template <class X> using owner = beman::expected::expected<X, int>;
    template <class X> static lent<X> bind(X& x) { return lent<X>(x); }
    template <class X> static owner<X> own(X x) { return owner<X>(std::move(x)); }
    template <class W> static decltype(auto) read(W&& w) { return *std::forward<W>(w); }
    template <class X> static lent<X> other(X&) { return lent<X>(beman::expected::unexpect, 0); }
    template <class X, class A> static constexpr bool binds = std::is_constructible_v<lent<X>, A>;
};

struct expected_error {
    static constexpr const char* name   = "expected-error";
    static constexpr const char* labels = "";
    static constexpr bool value_side    = false;
    static constexpr bool converts      = true;
    template <class X> using lent  = beman::expected::expected<int, X&>;
    template <class X> using owner = beman::expected::expected<int, X>;
    template <class X> static lent<X> bind(X& x) { return lent<X>(beman::expected::unexpect, x); }
    template <class X> static owner<X> own(X x) { return owner<X>(beman::expected::unexpect, std::move(x)); }
    template <class W> static decltype(auto) read(W&& w) { return std::forward<W>(w).error(); }
    template <class X> static lent<X> other(X&) { return lent<X>(0); }
    template <class X, class A> static constexpr bool binds = std::is_constructible_v<lent<X>, beman::expected::unexpect_t, A>;
};

struct expected_void_error {
    static constexpr const char* name   = "expected-void-error";
    static constexpr const char* labels = "";
    static constexpr bool value_side    = false;
    static constexpr bool converts      = true;
    template <class X> using lent  = beman::expected::expected<void, X&>;
    template <class X> using owner = beman::expected::expected<void, X>;
    template <class X> static lent<X> bind(X& x) { return lent<X>(beman::expected::unexpect, x); }
    template <class X> static owner<X> own(X x) { return owner<X>(beman::expected::unexpect, std::move(x)); }
    template <class W> static decltype(auto) read(W&& w) { return std::forward<W>(w).error(); }
    template <class X> static lent<X> other(X&) { return lent<X>(); }
    template <class X, class A> static constexpr bool binds = std::is_constructible_v<lent<X>, beman::expected::unexpect_t, A>;
};

struct expected_both {
    static constexpr const char* name   = "expected-both";
    static constexpr const char* labels = "";
    static constexpr bool value_side    = true;
    static constexpr bool converts      = true;
    template <class X> using lent  = beman::expected::expected<X&, X&>;
    template <class X> using owner = beman::expected::expected<X, X>;
    template <class X> static lent<X> bind(X& x) { return lent<X>(x); }
    template <class X> static owner<X> own(X x) { return owner<X>(std::move(x)); }
    template <class W> static decltype(auto) read(W&& w) { return *std::forward<W>(w); }
    template <class X> static lent<X> other(X& y) { return lent<X>(beman::expected::unexpect, y); }
    template <class X, class A> static constexpr bool binds = std::is_constructible_v<lent<X>, A>;
};

struct unexpected_ref {
    static constexpr const char* name   = "unexpected";
    static constexpr const char* labels = "";
    static constexpr bool value_side    = false;
    static constexpr bool converts      = false;
    template <class X> using lent  = beman::expected::unexpected<X&>;
    template <class X> using owner = beman::expected::unexpected<X>;
    template <class X> static lent<X> bind(X& x) { return lent<X>(x); }
    template <class X> static owner<X> own(X x) { return owner<X>(std::move(x)); }
    template <class W> static decltype(auto) read(W&& w) { return std::forward<W>(w).error(); }
    template <class X, class A> static constexpr bool binds = std::is_constructible_v<lent<X>, A>;
};

} // namespace conformance::rows

#endif
