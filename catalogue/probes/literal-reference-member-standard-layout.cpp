// A class with a reference member is not standard-layout, [class.prop]/2.1,
// though the member is laid out as a pointer member, [class.mem.general]/7.
#include <cstdio>
#include <type_traits>
struct R { int& m; int n; };
struct P { int* m; int n; };
int main() {
  std::printf("standard-layout R %d P %d sizeof R %zu P %zu\n", std::is_standard_layout_v<R>, std::is_standard_layout_v<P>, sizeof(R), sizeof(P));
}
