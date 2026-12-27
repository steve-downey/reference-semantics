// Whether an iterator of fingertree may outlive the tree it came from, and a
// reference read from it the iterator. The iterator holds a shared_ptr to a
// copy of the tree (d_root_keepalive); the tree declares nothing for
// enable_borrowed_range. fingertree is vendored inside typeclass/include.
#include <beman/fingertree.hpp>
#include <algorithm>
#include <cstdio>
#include <string>
using S = std::string;
using T = beman::fingertree::tree::FingerTree<S>;
S big(char c) { return S(64, c); }
T tree() { return T::from_sequence({big('a'), big('b'), big('c'), big('d'), big('e'), big('f'), big('g'), big('h'), big('i')}); }
template <class R> constexpr const char* kind() {
  return std::is_same_v<R, std::ranges::dangling> ? "dangling" : "iterator"; }
#if CASE == 1 // what the type declares, and find on a temporary tree
int main() {
  auto it = std::ranges::find(tree(), big('h'));
  static_assert(std::is_same_v<decltype(it), std::ranges::dangling>, "find returns an iterator");
  std::printf("range %d, borrowed %d, find: %s\n", static_cast<int>(std::ranges::range<T>),
              static_cast<int>(std::ranges::enable_borrowed_range<T>), kind<decltype(it)>()); }
#elif CASE == 2 // begin() of a temporary tree kept past the full-expression, then advanced
int main() {
  auto it = tree().begin();
  int n = 0; while ((*it)[0] != 'h') { ++it; ++n; }
  std::printf("%d %c\n", n, (*it)[0]); }
#elif CASE == 3 // a reference read from a temporary iterator of a temporary tree
int main() {
  const S& r = *tree().begin();
  std::printf("%c\n", r[0]); }
#elif CASE == 4 // a reference read from a temporary iterator of a tree that lives
int main() {
  T t = tree();
  const S& r = *t.begin();
  std::printf("%c\n", r[0]); }
#endif
