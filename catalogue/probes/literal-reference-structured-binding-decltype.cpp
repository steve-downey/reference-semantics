// decltype of a structured binding is its referenced type,
// [dcl.type.decltype]/1.1: an invented reference is hidden in the tuple case,
// [dcl.struct.bind]/7, and a member's reference type shows in the class case,
// [dcl.struct.bind]/8, though the name is an lvalue.
#include <cstdio>
#include <tuple>
#include <type_traits>
#include <utility>
struct S { int&& m; };
int main() {
  std::tuple<int> t{1}; auto& [a] = t;
  int i = 2; auto [m] = S{std::move(i)};
  static_assert(std::is_same_v<decltype(a), int>);
  static_assert(std::is_same_v<decltype(m), int&&>);
  static_assert(std::is_same_v<decltype((m)), int&>);
  std::printf("a %d m %d\n", a, m);
}
