// Whether an iterator of transcode's decode_view or encode_view may outlive
// the view, over a borrowed base (string_view) and an owning one (a string
// rvalue, held by owning_view). The views declare themselves borrowed when
// their base is; their iterators hold base iterators and a copy of the codec.
#include <beman/transcode/transcode.hpp>
#include <algorithm>
#include <cstdio>
#include <string>
#include <string_view>
namespace tc = beman::transcoding;
namespace ww = beman::transcoding::whatwg;
using utf8_dec = ww::decoder<ww::encoding::utf_8>;
using utf8_enc = ww::encoder<ww::encoding::utf_8>;
using sb_dec = ww::decoder<ww::encoding::windows_1252>;
template <class R> constexpr const char* kind() {
  return std::is_same_v<R, std::ranges::dangling> ? "dangling" : "iterator"; }
std::string bytes() { return std::string(64, 'a') + "b"; }
std::u32string points() { return std::u32string(64, U'a') + U"b"; }
#if CASE == 1 // decode over string_view: find on the temporary view, then advance the iterator
int main() {
  std::string s = bytes();
  auto it = std::ranges::find(std::string_view(s) | tc::decode(utf8_dec{}), U'a');
  static_assert(!std::is_same_v<decltype(it), std::ranges::dangling>, "find returns dangling");
  long n = 0; while (*it != U'b') { ++it; ++n; }
  std::printf("find: %s, %ld\n", kind<decltype(it)>(), n); }
#elif CASE == 2 // decode over a string rvalue: find on the temporary view
int main() {
  auto it = std::ranges::find(bytes() | tc::decode(utf8_dec{}), U'a');
  static_assert(std::is_same_v<decltype(it), std::ranges::dangling>, "find returns an iterator");
  std::printf("find: %s\n", kind<decltype(it)>()); }
#elif CASE == 3 // decode over a string rvalue: begin() kept past the view by hand, then advanced
int main() {
  auto it = (bytes() | tc::decode(utf8_dec{})).begin();
  long n = 0; while (*it != U'b') { ++it; ++n; }
  std::printf("%ld\n", n); }
#elif CASE == 4 // single-byte decode (the random-access view) over string_view
int main() {
  std::string s = bytes();
  auto it = std::ranges::find(std::string_view(s) | tc::decode(sb_dec{}), U'b');
  static_assert(!std::is_same_v<decltype(it), std::ranges::dangling>, "find returns dangling");
  std::printf("find: %s, %c\n", kind<decltype(it)>(), static_cast<char>(it[-1])); }
#elif CASE == 5 // single-byte decode over a string rvalue
int main() {
  auto it = std::ranges::find(bytes() | tc::decode(sb_dec{}), U'b');
  static_assert(std::is_same_v<decltype(it), std::ranges::dangling>, "find returns an iterator");
  std::printf("find: %s\n", kind<decltype(it)>()); }
#elif CASE == 6 // encode over u32string_view
int main() {
  std::u32string s = points();
  auto it = std::ranges::find(std::u32string_view(s) | tc::encode(utf8_enc{}), 'a');
  static_assert(!std::is_same_v<decltype(it), std::ranges::dangling>, "find returns dangling");
  long n = 0; while (*it != 'b') { ++it; ++n; }
  std::printf("find: %s, %ld\n", kind<decltype(it)>(), n); }
#elif CASE == 7 // encode over a u32string rvalue
int main() {
  auto it = std::ranges::find(points() | tc::encode(utf8_enc{}), 'a');
  static_assert(std::is_same_v<decltype(it), std::ranges::dangling>, "find returns an iterator");
  std::printf("find: %s\n", kind<decltype(it)>()); }
#elif CASE == 8 // encode over a u32string rvalue: begin() kept past the view by hand, then advanced
int main() {
  auto it = (points() | tc::encode(utf8_enc{})).begin();
  long n = 0; while (*it != 'b') { ++it; ++n; }
  std::printf("%ld\n", n); }
#endif
