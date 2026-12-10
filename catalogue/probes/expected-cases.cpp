#include <beman/expected/expected.hpp>
#include <cstdio>
#include <string>
#include <string_view>
namespace be = beman::expected; using S = std::string; using SV = std::string_view;
S big(char c = 'x') { return S(64, c); }
struct emp { S name; };
be::expected<emp, int> find() { return emp{big()}; }
be::expected<int, emp> fail() { return be::unexpected<emp>(emp{big()}); }
#define CHECK(c) std::printf("%-58s %s\n", #c, (c) ? "holds" : "FAILS")
int main() {
#if CASE == 1  // no steal from an rvalue handle, every route
  S a = big('a'), b = big('b');
  { be::expected<S, int> o{be::expected<S&, int>(a)}; CHECK(a.size() == 64 && o->size() == 64); }
  { be::expected<S, int> o{be::expected<S&, int>(a)}; be::expected<S, int> p = std::move(be::expected<S&, int>(a)).transform([](auto&& s) { return S(std::forward<decltype(s)>(s)); }); CHECK(a.size() == 64); }
  { be::expected<int, S> o{be::expected<int, S&>(be::unexpect, b)}; CHECK(b.size() == 64 && o.error().size() == 64); }
  { be::expected<void, S> o{be::expected<void, S&>(be::unexpect, b)}; CHECK(b.size() == 64); }
  { auto e = be::expected<int, S&>(be::unexpect, b); auto r = std::move(e).or_else([](auto&& s) { S t(std::forward<decltype(s)>(s)); return be::expected<int, int>(1); }); CHECK(b.size() == 64); }
  { auto e = be::expected<int, S&>(be::unexpect, b); auto r = std::move(e).transform_error([](auto&& s) { return S(std::forward<decltype(s)>(s)); }); CHECK(b.size() == 64); }
  { auto e = be::expected<int, S&>(be::unexpect, b); S r = std::move(e).error_or(S()); CHECK(b.size() == 64 && r.size() == 64); }
  { auto e = be::expected<S&, int>(a); S r = std::move(e).value_or(S()); CHECK(a.size() == 64); }
  { try { (void)std::move(be::expected<int, S&>(be::unexpect, b)).value(); } catch (be::bad_expected_access<S>&) {} CHECK(b.size() == 64); }
  { be::expected<S&, S&> h(a); be::expected<S, S> o(std::move(h)); CHECK(a.size() == 64); }
  { auto e = be::expected<S&, S&>(be::unexpect, b); be::expected<S, S> o(std::move(e)); CHECK(b.size() == 64); }
#elif CASE == 2 // element-handover and swap and rebinding
  be::expected<S, S> o(big()); const S* seen = nullptr;
  (void)o.transform([&](const S& s) { seen = &s; return 0; }); CHECK(seen == &*o);
  be::expected<S, S> f(be::unexpect, big()); (void)f.transform_error([&](const S& s) { seen = &s; return 0; }); CHECK(seen == &f.error());
  (void)f.or_else([&](const S& s) { seen = &s; return be::expected<S, int>(S()); }); CHECK(seen == &f.error());
  S a = big('a'), b = big('b'), c = big('c');
  be::expected<S&, S&> x(a), y(be::unexpect, b);
  swap(x, y); CHECK(&y.value() == &a && &x.error() == &b && a[0] == 'a' && b[0] == 'b');
  x = y; CHECK(&x.value() == &a && a[0] == 'a' && b[0] == 'b');
  be::expected<S&, S&> z(be::unexpect, c); x = z; CHECK(&x.error() == &c && c[0] == 'c' && a[0] == 'a');
  x = a; x = b; CHECK(&*x == &b && a[0] == 'a');
  be::expected<int, S&> e(be::unexpect, a); e = be::unexpected<S&>(b); CHECK(&e.error() == &b && a[0] == 'a');
  be::expected<void, S&> v(be::unexpect, a); v = be::unexpected<S&>(c); CHECK(&v.error() == &c && a[0] == 'a');
#elif CASE == 3 // value-result-lender: value_or fallback
  be::expected<SV, int> o(be::unexpect, 1); SV r = o.value_or(big()); std::printf("%c\n", r[0]);
#elif CASE == 4 // value-result-lender: error_or fallback
  be::expected<int, SV> o(1); SV r = o.error_or(big()); std::printf("%c\n", r[0]);
#elif CASE == 5 // value-result-lender: transform returns a view by value from an rvalue owner
  auto r = find().transform([](const emp& e) { return SV(e.name); }); std::printf("%c\n", (*r)[0]);
#elif CASE == 6 // value-result-lender: and_then returns a handle by value from an rvalue owner
  auto r = find().and_then([](const emp& e) { return be::expected<const S&, int>(e.name); }); std::printf("%c\n", (*r)[0]);
#elif CASE == 7 // value-result-lender: transform_error returns a view by value from an rvalue error owner
  auto r = fail().transform_error([](const emp& e) { return SV(e.name); }); std::printf("%c\n", r.error()[0]);
#elif CASE == 8 // reference-result-wrapping: transform keeps a reference into an rvalue owner
  auto r = find().transform([](const emp& e) -> const S& { return e.name; }); std::printf("%c\n", (*r)[0]);
#elif CASE == 9 // reference-result-wrapping: transform_error keeps a reference into an rvalue error owner
  auto r = fail().transform_error([](const emp& e) -> const S& { return e.name; }); std::printf("%c\n", r.error()[0]);
#elif CASE == 10 // the trait cannot see a conversion that returns a reference into its source
  struct self_ref { S s = big(); operator const S&() const { return s; } };
  be::expected<const S&, int> h(be::expected<self_ref, int>{}); std::printf("%c\n", (*h)[0]);
#elif CASE == 11 // or_else on a handle from an rvalue owner of the error yields the value handle; the error moves
  S a = big('a'); auto r = be::expected<S&, S>(a).or_else([](S&& e) { return be::expected<S&, int>(be::unexpect, 1); }); CHECK(&*r == &a);
#endif
}
