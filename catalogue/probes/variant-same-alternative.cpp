// variant's assignment between two objects holding the same alternative assigns the contained value in place.
// For a lent alternative that would write through the handle, so it has to rebind instead.
#include <cstdio>
#include <variant>
int main() {
  std::variant<int, long> a = 1, b = 2;
  const int* p = &std::get<0>(a);
  a = b;
  std::printf("in place %d value %d\n", p == &std::get<0>(a), std::get<0>(a));
}
