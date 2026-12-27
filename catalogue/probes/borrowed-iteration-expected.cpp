// Whether beman expected<T&, E> and expected<T, E> are ranges at all,
// and so whether borrowed iteration is a question for them.
#include <beman/expected/expected.hpp>
#include <cstdio>
#include <ranges>
#include <string>
using S = std::string;
template <class X> void show(const char* n) {
  std::printf("%s: range %d, borrowed %d\n", n, static_cast<int>(std::ranges::range<X>),
              static_cast<int>(std::ranges::enable_borrowed_range<X>)); }
int main() {
  static_assert(!std::ranges::range<beman::expected::expected<S&, int>>, "expected<T&, E> is a range");
  static_assert(!std::ranges::range<beman::expected::expected<S, int>>, "expected<T, E> is a range");
  show<beman::expected::expected<S&, int>>("expected<S&, int>");
  show<beman::expected::expected<S, int>>("expected<S, int>"); }
