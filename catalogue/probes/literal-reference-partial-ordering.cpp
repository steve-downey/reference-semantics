// Partial ordering makes T& more specialized than the forwarding reference
// T&& for an lvalue, [temp.deduct.partial]/9.1, where both deduce.
#include <cstdio>
template <class T> int f(T&) { return 1; }
template <class T> int f(T&&) { return 2; }
int main() { int i = 0; std::printf("lvalue %d rvalue %d\n", f(i), f(0)); }
