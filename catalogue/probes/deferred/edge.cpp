#include <beman/transpose/optional.hpp>
#include <beman/transpose/monad.hpp>
#include <memory>
#include <cstdio>
namespace bt = beman::transpose;
int main() {
  const auto& m = bt::monad<std::optional<int>>;
  std::optional<int> a{1}, b{2};
#if CASE==1  // move-only function, rvalue
  auto r = m.fmap([p = std::make_unique<int>(5)](int x) { return x + *p; }, a);
  auto s = m.invoke([p = std::make_unique<int>(5)](int x, int y) { return x + y + *p; }, a, b);
#elif CASE==2 // move-only payload
  const auto& mu = bt::monad<std::optional<std::unique_ptr<int>>>;
  std::optional<std::unique_ptr<int>> u{std::make_unique<int>(3)}, v{std::make_unique<int>(4)};
  auto r = mu.fmap([](const std::unique_ptr<int>& p) { return *p; }, u);
  auto s = mu.invoke([](const std::unique_ptr<int>& p, const std::unique_ptr<int>& q) { return *p + *q; }, u, v);
#elif CASE==3 // function with a non-const call operator, lvalue and rvalue
  int n = 0; auto f = [n](int x) mutable { return x + ++n; };
  auto r = m.fmap(f, a); auto g = [n](int x, int y) mutable { return x + y + ++n; }; auto s = m.invoke(g, a, b);
#elif CASE==5
  int n = 0; auto t = m.fmap([n](int x) mutable { return x + ++n; }, a); auto u = m.invoke([n](int x, int y) mutable { return x + y + ++n; }, a, b);
#elif CASE==4 // a non-copyable function lvalue in ap's context
  std::optional<std::unique_ptr<int>> u{std::make_unique<int>(3)};
  auto mf = m.pure([](int x) { return x; }); auto r = m.ap(mf, a); auto s = m.ap(std::move(mf), a);
#endif
  std::puts("ok");
}
