// What a pmr::string holds on its memory resource, under Give and Own.
//   OP=1  given out of the scope of its arena, then read
//   OP=2  copied out to the default resource, then read
//   OP=3  move-assigned between resources that are not equal
//   OP=4  move-assigned between strings on one resource
#include <cstdio>
#include <memory_resource>
#include <string>
#include <utility>
namespace pmr = std::pmr;
const std::string text(64, 'x');
#if OP == 1
pmr::string make() { pmr::monotonic_buffer_resource arena; pmr::string s(text, &arena); return s; }
#elif OP == 2
pmr::string make() { pmr::monotonic_buffer_resource arena; pmr::string s(text, &arena); return pmr::string(s); }
#endif
int main() {
#if OP <= 2
  pmr::string out = make();
  std::printf("default=%d ", out.get_allocator().resource() == pmr::get_default_resource());
  std::printf("%c\n", out[0]);
#else
  pmr::monotonic_buffer_resource a, b;
  pmr::string s(text, &a);
  pmr::string t(text, OP == 3 ? &b : &a);
  const char* block = s.data();
  t = std::move(s);
  std::printf("kept-its-resource=%d took-the-block=%d\n", t.get_allocator().resource() == (OP == 3 ? &b : &a),
              t.data() == block);
#endif
}
