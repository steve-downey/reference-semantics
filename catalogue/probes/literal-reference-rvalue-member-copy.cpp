// A member of rvalue reference type deletes the defaulted copy constructor,
// [class.copy.ctor]/10.3, and the defaulted move constructor casts it,
// [class.copy.ctor]/15.2.
#include <cstdio>
#include <type_traits>
#include <utility>
struct S { int&& m; };
int main() {
  int i = 1;
#if CASE == 1
  S a{std::move(i)}; S b = std::move(a);
  std::printf("copy-constructible %d move-constructible %d same referent %d\n", std::is_copy_constructible_v<S>, std::is_move_constructible_v<S>, &b.m == &i);
#elif CASE == 2 // copy from an lvalue
  S a{std::move(i)}; S b = a; (void)b;
#endif
}
