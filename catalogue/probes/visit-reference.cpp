// visit hands back whatever the visitor returns, so a reference into an expiring variant dangles today, with owned alternatives only.
#include <cstdio>
#include <string>
#include <variant>
int main() {
  const std::string& r = std::visit([](auto&& x) -> const std::string& { return x; },
                                    std::variant<std::string>{std::string(64, 'v')});
  std::printf("%c\n", r[0]);
}
