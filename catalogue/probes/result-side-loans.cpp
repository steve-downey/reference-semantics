// Loans a monadic operation of expected still lets out of an rvalue owner, and
// one it refuses though nothing dangles. The cases of the four entries opened
// on 22 December 2026.
#include <beman/expected/expected.hpp>
#include <cstdio>
#include <string>
#include <string_view>
#include <tuple>
namespace be = beman::expected; using S = std::string; using SV = std::string_view;
S big(char c = 'x') { return S(64, c); }
int main() {
#if CASE == 1 // fixed-result-side: or_else must keep T&, and the callback points it into the owned error
  auto r = be::expected<const S&, S>(be::unexpect, big()).or_else([](S&& e) { return be::expected<const S&, int>(e); });
  std::printf("%c\n", (*r)[0]);
#elif CASE == 2 // fixed-result-side: and_then must keep E&, and the callback points it into the owned value
  auto r = be::expected<S, const S&>(big()).and_then([](S&& v) { return be::expected<int, const S&>(be::unexpect, v); });
  std::printf("%c\n", r.error()[0]);
#elif CASE == 3 // wrapped-lender-result: or_else returns an expected whose error is a view into the owned error
  auto r = be::expected<int, S>(be::unexpect, big()).or_else([](S&& e) { return be::expected<int, SV>(be::unexpect, SV(e)); });
  std::printf("%c\n", r.error()[0]);
#elif CASE == 4 // wrapped-lender-result: and_then returns an expected whose value is a view into the owned value
  auto r = be::expected<S, int>(big()).and_then([](S&& v) { return be::expected<SV, int>(std::in_place, v); });
  std::printf("%c\n", (*r)[0]);
#elif CASE == 5 // owned-lender-reference: a reference to the view an rvalue expected holds, not to what it views
  static const S named = big('n');
  auto r = be::expected<SV, int>(SV(named)).transform([](const SV& v) -> const SV& { return v; });
  std::printf("%c\n", (*r)[0]);
#elif CASE == 6 // reference-product-element: a reference out of a tuple of references, from an rvalue expected
  S a = big('a');
  auto r = be::expected<std::tuple<S&>, int>(std::tuple<S&>(a)).transform([](const std::tuple<S&>& t) -> S& { return std::get<0>(t); });
  std::printf("%c\n", (*r)[0]);
#endif
}
