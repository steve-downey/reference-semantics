// A handler may not declare an rvalue reference, [except.handle]/1
// sentence 2; an lvalue reference handler names the exception object.
#include <cstdio>
int main() {
  try { throw 1; }
#if CASE == 1
  catch (int&& e) { std::printf("%d\n", e); }
#elif CASE == 2
  catch (int& e) { std::printf("%d\n", e); }
#endif
}
