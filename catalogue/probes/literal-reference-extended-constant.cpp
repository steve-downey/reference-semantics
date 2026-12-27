// A temporary extended by a constexpr reference is part of the variable's
// value and usable in constant expressions, [expr.const.init]/1 and /8.2.
// No pointer can hold a temporary that way.
#include <cstdio>
#if CASE == 1 // namespace-scope constexpr reference to a temporary
constexpr const int& r = 42;
static_assert(r == 42);
int main() { std::printf("r %d\n", r); }
#elif CASE == 2 // the same at block scope, where the temporary is automatic
int main() { constexpr const int& r = 42; std::printf("r %d\n", r); }
#elif CASE == 3 // a constexpr pointer to the same temporary
constexpr const int* p = &static_cast<const int&>(42);
int main() { std::printf("p %d\n", *p); }
#endif
