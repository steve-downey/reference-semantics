// Uses of std::optional's transform with a callable that returns a reference,
// on an rvalue owner: the one that dangles, and two that are safe and that a
// refusal on the pair of types would also reject. The cases of the
// reference-result-wrapping log entry of 22 December 2026.
#include <cstdio>
#include <map>
#include <optional>
#include <string>
std::optional<std::string> make() { return std::string(64, 'v'); }
std::optional<int> key() { return 1; }
int main() {
#if CASE == 1 // kept in a variable: a reference into the expiring owner
  auto r = make().transform([](const std::string& s) -> const std::string& { return s; });
  std::printf("%c\n", (*r)[0]);
#elif CASE == 2 // the same call as the condition of an if
  if (auto r = make().transform([](const std::string& s) -> const std::string& { return s; })) std::printf("%c\n", (*r)[0]);
#elif CASE == 3 // safe: the reference is to something else, which outlives the call
  std::map<int, std::string> other{{1, std::string(64, 'm')}};
  auto r = key().transform([&](const int& k) -> auto& { return other.at(k); });
  std::printf("%c\n", (*r)[0]);
#elif CASE == 4 // safe: the same call as case 1 as a for-range-initializer, whose temporaries last for the loop
  for (const std::string& s : make().transform([](const std::string& s) -> const std::string& { return s; })) std::printf("%c\n", s[0]);
#endif
}
