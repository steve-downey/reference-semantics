// two views from one closure share the caller's buffer
// A record of the interface before each iterator owned its buffer, the
// ruling of 16 December 2026: it no longer compiles, and run.sh does not
// run it. See audit.md#iconv-shared-buffer.
#include <beman/transcode/transcode.hpp>
#include <cstdio>
#include <string>
#include <vector>
namespace tc = beman::transcoding;
int main() {
  std::vector<char> buf(8);
  auto c = tc::iconv_transcode("UTF-8", "UTF-8", std::span<char>(buf));
  std::string x(16, 'x'), y(16, 'y');
  auto a = x | c; auto b = y | c;
  auto ia = a.begin(); auto ib = b.begin();
  std::string ra, rb;
  for (int i = 0; i < 16; ++i) { ra += *ia; ++ia; rb += *ib; ++ib; }
  std::printf("a=%s\nb=%s\n", ra.c_str(), rb.c_str());
}
