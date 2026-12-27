// An rvalue reference binds to an lvalue when the types differ, through a
// temporary of the referenced type, [dcl.init.ref]/5.4.2; with the same type
// it is ill-formed. The temporary is not const, so it can be written.
#include <cstdio>
int main() {
  int i = 1;
#if CASE == 1 // double&& from an int lvalue, then written through
  double&& r = i; r = 5; std::printf("i %d r %g\n", i, r);
#elif CASE == 2 // int&& from an int lvalue
  int&& r = i; std::printf("%d\n", r);
#endif
}
