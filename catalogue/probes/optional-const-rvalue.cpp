// optional<const int&> from a const rvalue optional<S>; the wording tests const S in both the constraint and the deletion
#include "optional-common.hpp"
struct S {
  static const int g;
  operator const int&() && { return g; }               // S prvalue: no temporary
  operator int() const&& { return 1; }                 // const S prvalue: a temporary
};
const int S::g = 7;
static_assert(std::reference_constructs_from_temporary_v<const int&, const S>);
static_assert(!std::reference_constructs_from_temporary_v<const int&, S>);
int main() { const opt::optional<S> s{S{}}; opt::optional<const int&> o(std::move(s)); std::printf("%d\n", *o); }
