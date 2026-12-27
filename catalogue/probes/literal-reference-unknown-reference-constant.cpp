// In constant evaluation a reference not usable in constant expressions is
// treated as bound to some object of its type, [expr.const.core]/9
// sentence 3, so its static properties can be used; a pointer parameter's
// value cannot be read at all.
#include <array>
#include <cstdio>
#if CASE == 1
void f(std::array<int, 3>& a) { static_assert(a.size() == 3); }
int main() { std::array<int, 3> a{}; f(a); std::printf("compiled\n"); }
#elif CASE == 2
void f(std::array<int, 3>* p) { static_assert(p->size() == 3); }
int main() { std::array<int, 3> a{}; f(&a); std::printf("compiled\n"); }
#endif
