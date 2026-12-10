// a user monad whose bind takes its continuation by const reference
#include <beman/transpose/monad.hpp>
#include <cstdio>
namespace bt = beman::transpose;
template <class T> struct box { using value_type = T; T v; };
struct box_impl {
  template <class V> auto pure(this auto&&, V&& v) -> box<std::remove_cvref_t<V>> { return {std::forward<V>(v)}; }
  template <class A, class F> auto bind(this auto&&, const box<A>& m, const F& f) { return f(m.v); }
};
struct box_map : bt::derive_monad<box_impl> { using box_impl::bind; using box_impl::pure; };
template <class T> inline constexpr auto bt::monad<box<T>> = box_map{};
int main() { const auto& m = bt::monad<box<int>>; box<int> a{1}, b{2};
  auto r = m.fmap([](int x) { return x + 1; }, a); auto s = m.invoke([](int x, int y) { return x + y; }, a, b);
  auto t = m.ap(m.pure([](int x) { return x * 2; }), a); std::printf("%d %d %d\n", r.v, s.v, t.v); }
