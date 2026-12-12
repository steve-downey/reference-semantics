#include "optional-common.hpp"
int main() { std::string_view v; opt::optional<std::string_view&> o;
  if (o) o = v;
  std::string_view r = o.value_or(std::string(64, 'x')); std::printf("%c\n", r[0]); }
