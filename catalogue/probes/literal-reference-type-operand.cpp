// sizeof, alignof and typeid applied to a reference type answer for the
// referenced type, [expr.sizeof]/2, [expr.alignof]/3, [expr.typeid]/5, while a
// reference member occupies a pointer's storage, [class.mem.general]/7.
#include <cstdio>
#include <typeinfo>
struct M { char& r; };
int main() {
  std::printf("char&: sizeof %zu alignof %zu; M: sizeof %zu alignof %zu; typeid same %d\n",
              sizeof(char&), alignof(char&), sizeof(M), alignof(M), typeid(const int&) == typeid(int));
}
