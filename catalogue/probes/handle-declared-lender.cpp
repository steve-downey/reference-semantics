// Whether a result of std::optional<T&> made from an rvalue owner is refused,
// which depends on the standard library declaring that type a borrowed range.
// The cases of the lending-declaration log entry of 22 December 2026.
#include <cstdio>
#include <optional>
#include <ranges>
#include <string>
using S = std::string;
S big(char c = 'x') { return S(64, c); }
#if CASE == 0 // what the library declares
int main() {
  S s = big(); std::optional<const S&> o(s);
  std::printf("optional<T&> %ld, borrowed range %d\n", static_cast<long>(__cpp_lib_optional),
              static_cast<int>(std::ranges::enable_borrowed_range<std::optional<const S&>>));
}
#elif CASE == 1 // expected: transform returns a handle into the owned value
#include <beman/expected/expected.hpp>
int main() {
  auto r = beman::expected::expected<S, int>(big()).transform([](S&& v) { return std::optional<const S&>(v); });
  std::printf("%c\n", (**r)[0]);
}
#elif CASE == 2 // typeclass: fmap returns a handle into the owned element
#include <beman/transpose/monad.hpp>
#include <beman/transpose/optional.hpp>
int main() {
  auto r = beman::transpose::fmap([](const S& v) { return std::optional<const S&>(v); }, std::optional<S>(big()));
  std::printf("%c\n", (**r)[0]);
}
#elif CASE == 3 // free_value_or: a handle built from the owned element; the library declares optional<T&> itself
#include <beman/free_value_or/value_or.hpp>
struct W { S s; operator const S&() const { return s; } };
int main() {
  auto r = beman::free_value_or::or_construct<std::optional<const S&>>(std::optional<W>(W{big()}));
  std::printf("%c\n", (*r)[0]);
}
#endif
