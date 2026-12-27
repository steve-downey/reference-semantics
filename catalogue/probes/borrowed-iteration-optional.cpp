// Whether an iterator from optional<T&> may outlive the optional, and what
// ranges algorithms and ASan say when it does; owning optional<T> for contrast.
// Cases select by CASE; the run picks std or beman optional (optional-common.hpp).
// Each case static_asserts what the library declares and prints what it saw.
#include "optional-common.hpp"
#include <algorithm>
#include <iterator>
using S = std::string;
S big(char c = 'x') { return S(64, c); }
template <class R> constexpr const char* kind() {
  return std::is_same_v<R, std::ranges::dangling> ? "dangling" : "iterator"; }
#if CASE == 0 // what the library declares
int main() {
  std::printf("range %d, borrowed %d\n", static_cast<int>(std::ranges::range<opt::optional<S&>>),
              static_cast<int>(std::ranges::enable_borrowed_range<opt::optional<S&>>)); }
#elif CASE == 1 // find on an rvalue optional<T&>; the referent outlives the iterator
int main() {
  S s = big();
  auto it = std::ranges::find(opt::optional<S&>(s), s);
  static_assert(!std::is_same_v<decltype(it), std::ranges::dangling>, "find returns dangling");
  std::printf("find: %s, %c\n", kind<decltype(it)>(), (*it)[0]); }
#elif CASE == 2 // begin() and end() of an rvalue optional<T&>, kept past the full-expression
int main() {
  S s = big();
  auto b = opt::optional<S&>(s).begin();
  auto e = opt::optional<S&>(s).end();
  std::printf("distance %ld, %c\n", static_cast<long>(e - b), (*b)[0]); }
#elif CASE == 3 // the referent is itself a temporary: construction is asked to bind it
int main() {
  auto it = std::ranges::find(opt::optional<const S&>(big()), big());
  std::printf("find: %s\n", kind<decltype(it)>()); }
#elif CASE == 4 // the referent is a temporary reached through a function: borrowed says nothing about it
struct H { S s = big(); };
opt::optional<S&> member(H&& h) { return opt::optional<S&>(h.s); }
int main() {
  auto it = std::ranges::find(member(H{}), big());
  static_assert(!std::is_same_v<decltype(it), std::ranges::dangling>, "find returns dangling");
  std::printf("find: %s, %c\n", kind<decltype(it)>(), (*it)[0]); }
#elif CASE == 5 // owning optional<T>: find on a temporary
int main() {
  auto it = std::ranges::find(opt::optional<S>(big()), big());
  static_assert(std::is_same_v<decltype(it), std::ranges::dangling>, "find returns an iterator");
  std::printf("find: %s\n", kind<decltype(it)>()); }
#elif CASE == 6 // owning optional<T>: begin() of a temporary kept past the full-expression
int main() {
  auto b = opt::optional<S>(big()).begin();
  std::printf("%c\n", (*b)[0]); }
#endif
