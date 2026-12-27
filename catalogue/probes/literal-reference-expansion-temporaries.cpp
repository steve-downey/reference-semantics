// Whether a temporary made in an expansion statement's initializer and not
// bound to its reference persists for the reference's lifetime,
// [class.temporary]/8 for the enumerating form and /9 for the destructuring
// form. Each line prints whether the temporary was still alive in the body.
#include <cstdio>
struct X { int v; bool live = true; ~X() { live = false; std::printf("~X%d ", v); } };
struct P { X a, b; };
const X& pass(const X& x) { return x; }
const P& pass(const P& p) { return p; }
int main() {
#if CASE == 1 // enumerating: each element's temporary is passed through a function, not bound
  template for (const X& x : {pass(X{1}), pass(X{2})}) std::printf("body%d:%s ", x.v, x.live ? "live" : "dead");
#elif CASE == 2 // destructuring: the aggregate temporary is passed through a function, not bound
  template for (const X& x : pass(P{X{1}, X{2}})) std::printf("body%d:%s ", x.v, x.live ? "live" : "dead");
#elif CASE == 3 // control: the same structured binding outside an expansion statement, [class.temporary]/10
  { const auto& [a, b] = pass(P{X{1}, X{2}}); std::printf("body:%s ", a.live ? "live" : "dead"); }
#endif
  std::printf("\n");
}
