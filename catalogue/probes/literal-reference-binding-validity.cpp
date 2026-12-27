// Whether binding a reference to a place with no suitable object is itself
// the undefined act, [dcl.ref]/6, where forming a pointer to the same place
// is not: the sanitizer checks the binding and not the pointer.
#include <cstdio>
int main() {
  int* volatile np = nullptr;
  alignas(int) char buf[2 * sizeof(int)] = {};
  char* volatile odd = buf + 1;
#if CASE == 1 // a reference bound through a null pointer, never read
  int& r = *np; std::printf("bound %p\n", (void*)&r);
#elif CASE == 2 // a pointer copied from the null pointer, never read
  int* q = np; std::printf("formed %p\n", (void*)q);
#elif CASE == 3 // a reference bound to a misaligned place, never read
  int& r = *reinterpret_cast<int*>(odd); std::printf("bound %p\n", (void*)&r);
#elif CASE == 4 // a pointer to the same misaligned place, never read
  int* q = reinterpret_cast<int*>(odd); std::printf("formed %p\n", (void*)q);
#endif
}
