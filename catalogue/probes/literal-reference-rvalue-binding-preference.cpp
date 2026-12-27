// Overload resolution prefers binding an rvalue reference to an rvalue over
// binding an lvalue reference, [over.ics.rank]/3.2.3, and an lvalue
// reference to a function lvalue over an rvalue reference, /3.2.4.
#include <cstdio>
int f(const int&) { return 1; }
int f(int&&) { return 2; }
int h(void (&)()) { return 1; }
int h(void (&&)()) { return 2; }
void g() {}
int main() { std::printf("object rvalue %d function lvalue %d\n", f(0), h(g)); }
