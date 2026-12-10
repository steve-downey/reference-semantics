// at C++20 the library has no reference_constructs_from_temporary_v and beman::optional uses its fallback
#include <beman/optional/optional.hpp>
#include <cstdio>
struct IntRefConv { operator int&() const { static int g = 3; return g; } };
#ifdef __cpp_lib_reference_from_temporary
#error "trait present; fallback not used"
#endif
int main() { beman::optional::optional<const long&> o(IntRefConv{}); long x = 0; long y = *o; std::printf("%ld %ld\n", y, x); }
