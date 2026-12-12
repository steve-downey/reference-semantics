// a conversion that throws, from an rvalue optional<U>: wording says the constructor is noexcept(false)
#include "optional-common.hpp"
#include <stdexcept>
struct S { int i = 0; operator int&() && { throw std::runtime_error("conv"); } };
int main() {
  opt::optional<S> s{S{}};
  try { opt::optional<int&> o(std::move(s)); std::puts("no throw"); }
  catch (const std::exception& e) { std::printf("caught %s\n", e.what()); }
}
