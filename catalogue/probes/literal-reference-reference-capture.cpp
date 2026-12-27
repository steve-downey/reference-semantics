// A reference captured by reference names its referent, so the closure is
// valid as long as the referent lives and not the reference,
// [expr.prim.lambda.capture]/13. A pointer captured by reference dies with
// the pointer, though [basic.life]/3 ends a reference's lifetime as if it were
// a scalar object requiring storage.
#include <cstdio>
#if CASE == 1 // a reference parameter captured by reference, called after the function returns
auto h(int& r) { return [&] { return ++r; }; }
int main() { int x = 1; auto c = h(x); std::printf("%d\n", c()); }
#elif CASE == 2 // a pointer parameter captured by reference, called after the function returns
__attribute__((noinline)) auto h(int* p) { return [&] { return ++*p; }; }
int main() { int x = 1; auto c = h(&x); std::printf("%d\n", c()); }
#endif
