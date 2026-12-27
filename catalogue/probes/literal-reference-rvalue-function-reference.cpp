// An rvalue reference to a function binds to a function lvalue and every
// expression of that type is an lvalue, [dcl.init.ref]/5.3.1, [expr.call]/15,
// [expr.static.cast]: the rvalue reference to function is an lvalue reference.
#include <cstdio>
#include <type_traits>
#include <utility>
void g() {}
void (&&rf)() = g;
static_assert(std::is_same_v<decltype((std::move(g))), void (&)()>);
static_assert(std::is_same_v<decltype((static_cast<void (&&)()>(g))), void (&)()>);
int main() { std::printf("rf is g %d\n", &rf == &g); }
