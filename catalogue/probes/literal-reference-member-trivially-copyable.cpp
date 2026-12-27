// A class whose only member is a reference is trivially copyable,
// [class.prop]/1, though its assignment is deleted; copying its bytes,
// [basic.types.general]/3, then rebinds the member, which [dcl.init.ref]/2
// says cannot happen.
#include <cstdio>
#include <cstring>
#include <type_traits>
struct S { int& r; };
int main() {
  int x = 1, y = 2; S a{x}, b{y};
  std::memcpy(static_cast<void*>(&a), &b, sizeof a);
  std::printf("trivially-copyable %d copy-assignable %d a.r %d refers-to-y %d\n", std::is_trivially_copyable_v<S>, std::is_copy_assignable_v<S>, a.r, &a.r == &y);
}
