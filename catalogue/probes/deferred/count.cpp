#include <beman/transpose/optional.hpp>
#include <beman/transpose/expected.hpp>
#include <beman/transpose/monad.hpp>
#include <cstdio>
#include <string>
namespace bt = beman::transpose;
struct ctr { int c = 0, m = 0; };
ctr pc, fc;
struct P { int v = 1; P() = default; P(int x) : v(x) {} P(const P& o) : v(o.v) { ++pc.c; } P(P&& o) noexcept : v(o.v) { ++pc.m; }
  P& operator=(const P&) = default; P& operator=(P&&) = default; };
struct Fn { std::string s = std::string(32, 'f'); Fn() = default; Fn(const Fn& o) : s(o.s) { ++fc.c; } Fn(Fn&& o) noexcept : s(std::move(o.s)) { ++fc.m; }
  int operator()(const P& a) const { return a.v; }
  int operator()(const P& a, const P& b) const { return a.v + b.v; }
  int operator()(const P& a, const P& b, const P& c) const { return a.v + b.v + c.v; } };
#ifdef EXP
template <class T> using W = std::expected<T, int>;
#else
template <class T> using W = std::optional<T>;
#endif
template <class F> void row(const char* n, F f) { pc = {}; fc = {}; f(); std::printf("%-30s P copy %d move %d | Fn copy %d move %d\n", n, pc.c, pc.m, fc.c, fc.m); }
int main() {
  const auto& m = bt::monad<W<P>>;
  W<P> a{P{1}}, b{P{2}}, c{P{3}}; Fn fn; W<Fn> mf{Fn{}};
  pc = {}; fc = {};
  row("fmap lvalues", [&] { auto r = m.fmap(fn, a); });
  row("fmap rvalues", [&] { auto r = m.fmap(Fn{}, W<P>{P{1}}); });
  row("invoke 2 lvalues", [&] { auto r = m.invoke(fn, a, b); });
  row("invoke 3 lvalues", [&] { auto r = m.invoke(fn, a, b, c); });
  row("invoke 3 rvalues", [&] { auto r = m.invoke(Fn{}, W<P>{P{1}}, W<P>{P{2}}, W<P>{P{3}}); });
  row("ap lvalues", [&] { auto r = m.ap(mf, a); });
  row("ap rvalues", [&] { auto r = m.ap(W<Fn>{Fn{}}, W<P>{P{1}}); });
}
