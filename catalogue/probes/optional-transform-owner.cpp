#include "optional-common.hpp"
struct emp { std::string name = std::string(64, 'n'); };
opt::optional<emp> find() { return emp{}; }
int main() {
#ifdef AND_THEN
  auto r = find().and_then([](const emp& e) { return opt::optional<const std::string&>(e.name); });
#else
  auto r = find().transform([](const emp& e) -> const std::string& { return e.name; });
#endif
  static_assert(std::is_same_v<decltype(r), opt::optional<const std::string&>>);
  std::printf("%c\n", (*r)[0]); }
