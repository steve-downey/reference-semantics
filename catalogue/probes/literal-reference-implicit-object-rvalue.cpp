// A member function with no ref-qualifier binds its implicit object
// parameter, an lvalue reference to non-const, to an rvalue,
// [over.match.funcs.general]/5 sentence 3; one with & does not.
#include <cstdio>
struct S { int f() { return 1; } int g() & { return 2; } };
int main() {
#if CASE == 1
  std::printf("%d\n", S{}.f());
#elif CASE == 2
  std::printf("%d\n", S{}.g());
#endif
}
