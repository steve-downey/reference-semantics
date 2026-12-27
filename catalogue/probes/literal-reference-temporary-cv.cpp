// The temporary a reference materializes takes the reference's cv
// qualification, [dcl.init.ref]/5.3 sentence 2 and /5.4.2: writing through a
// cast-away const is undefined, so it fails in constant evaluation.
#include <cstdio>
constexpr int f() {
#if CASE == 1 // const int& to a prvalue, written through const_cast
  const int& x = 42; const_cast<int&>(x) = 1; return x;
#elif CASE == 2 // int&& to the same prvalue, written through
  int&& x = 42; x = 1; return x;
#endif
}
constexpr int z = f();
int main() { std::printf("z %d\n", z); }
