// the stored name read by the program under ASan, to show the pointer is dangling at begin()
#include <beman/transcode/iconv_real.hpp>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
namespace tc = beman::transcoding;
std::string name() { return std::string("UTF-8") + std::string(40, '\0'); }
static iconv_t open_checked(const char* to, const char* from) { std::printf("from length %zu\n", std::strlen(from)); return ::iconv_open(to, from); }
int main() {
  std::vector<char> buf(64); std::string in = "hello";
  auto v = in | tc::iconv_transcode_closure<tc::iconv_functions>{{open_checked, ::iconv, ::iconv_close}, name().c_str(), "UTF-16LE", std::span<char>(buf)};
  int n = 0; for (char c : v) { (void)c; ++n; } std::printf("%d\n", n);
}
