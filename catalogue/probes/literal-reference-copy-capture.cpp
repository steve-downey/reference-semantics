// A reference captured by copy declares a member of the referenced type,
// [expr.prim.lambda.capture]/10 sentence 3: the closure copies the referent,
// where copying a pointer would copy the pointer.
#include <cstdio>
int main() {
  int i = 1; int& r = i; char c = 'a'; char& rc = c;
  auto f = [r] { return r; };
  auto g = [rc] { return rc; };
  i = 2;
  std::printf("referent %d closure %d sizeof closure over char& %zu\n", i, f(), sizeof g);
}
