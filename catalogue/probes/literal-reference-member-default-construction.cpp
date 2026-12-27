// A reference member with no default member initializer deletes the
// defaulted default constructor, [class.default.ctor]/2.1, and an aggregate
// element of reference type with no initializer is ill-formed,
// [dcl.init.aggr]/6.3. A const pointer member behaves alike under the first
// rule and not the second.
#include <cstdio>
#include <type_traits>
struct R { int& m; };
struct C { int* const m; };
struct P { int* m; };
int main() {
#if CASE == 1
  std::printf("default-constructible R %d C %d P %d\n", std::is_default_constructible_v<R>, std::is_default_constructible_v<C>, std::is_default_constructible_v<P>);
#elif CASE == 2 // empty braces for the reference aggregate
  R r{}; (void)r;
#elif CASE == 3 // empty braces for the const pointer aggregate
  C c{}; std::printf("null %d\n", c.m == nullptr);
#endif
}
