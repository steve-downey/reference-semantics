// optional(U&&): the constraint tests U, the effects forward u. A conversion that differs by category shows which was used.
#include "optional-common.hpp"
struct S { std::string own = std::string(64, 'o'); static std::string shared;
  operator std::string&() & { return own; } operator std::string&() && { return shared; } };
std::string S::shared(64, 's');
int main() { opt::optional<std::string&> o(S{}); std::printf("%c\n", (*o)[0]); }
