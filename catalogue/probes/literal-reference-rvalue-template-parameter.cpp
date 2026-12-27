// An lvalue reference is a structural type and an rvalue reference is not,
// [temp.param]/12.2, so only the first can be a constant template parameter.
#include <cstdio>
int g = 1;
#if CASE == 1
template <int&& R> int f() { return R; }
int main() { std::printf("%d\n", f<static_cast<int&&>(g)>()); }
#elif CASE == 2
template <int& R> int f() { return R; }
int main() { std::printf("%d\n", f<g>()); }
#endif
