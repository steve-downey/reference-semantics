// A union with a member of reference type is ill-formed,
// [class.union.general]/4 sentence 4; a pointer member is not.
#include <cstdio>
#if CASE == 1 // union with a reference member
union U { int& r; int* p; };
#elif CASE == 2 // union with a pointer member
union U { int* const q; int* p; };
#endif
int main() { std::printf("sizeof(U) %zu\n", sizeof(U)); }
