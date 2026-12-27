// Whether an iterator of transcode's iconv view may outlive the view.
// The iterator owns its conversion descriptor and its output buffer and holds
// base iterators; the view declares nothing for enable_borrowed_range.
#include <beman/transcode/transcode.hpp>
#include <algorithm>
#include <cstdio>
#include <string>
#include <string_view>
namespace tc = beman::transcoding;
template <class R> constexpr const char* kind() {
  return std::is_same_v<R, std::ranges::dangling> ? "dangling" : "iterator"; }
std::string bytes() { return std::string(4096, 'a') + "b"; }
#if CASE == 1 // over string_view: find on the temporary view
int main() {
  std::string s = bytes();
  auto it = std::ranges::find(std::string_view(s) | tc::iconv_transcode("UTF-8", "UTF-8"), 'b');
  static_assert(std::is_same_v<decltype(it), std::ranges::dangling>, "find returns an iterator");
  std::printf("borrowed %d, find: %s\n",
              static_cast<int>(std::ranges::borrowed_range<decltype(std::string_view(s) | tc::iconv_transcode("UTF-8", "UTF-8"))>),
              kind<decltype(it)>()); }
#elif CASE == 2 // over string_view: begin() kept past the view by hand, then advanced
int main() {
  std::string s = bytes();
  auto it = (std::string_view(s) | tc::iconv_transcode("UTF-8", "UTF-8")).begin();
  long n = 0; while (*it != 'b') { ++it; ++n; }
  std::printf("%ld\n", n); }
#elif CASE == 3 // over a string rvalue: begin() kept past the view by hand, then advanced
int main() {
  auto it = (bytes() | tc::iconv_transcode("UTF-8", "UTF-8")).begin();
  long n = 0; while (*it != 'b') { ++it; ++n; }
  std::printf("%ld\n", n); }
#endif
