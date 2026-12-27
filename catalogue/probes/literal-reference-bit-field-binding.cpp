// A reference to const bound to a bit-field binds to a copy of its value,
// [class.bit]/3, though the types are the same; a non-const one is
// ill-formed, as a pointer to a bit-field is.
#include <cstdio>
struct S { int b : 4; };
int main() {
  S s{1};
#if CASE == 1 // const int& to an int bit-field, then the bit-field is written
  const int& r = s.b; s.b = 2; std::printf("bit-field %d reference %d\n", (int)s.b, r);
#elif CASE == 2 // int& to the bit-field
  int& r = s.b; std::printf("%d\n", r);
#endif
}
