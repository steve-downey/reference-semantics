// variant injection: what FUN selects with the lent candidate kept and left out.
// See catalogue/rules.md#refusal-form.
#include <string>
#include <string_view>
#include <cstdio>
#include <typeinfo>
template <class T> struct tag {};
template <class... A> struct fun { };
template <class A0> struct fun<A0> { static tag<A0> F(A0); };
template <class A0, class A1> struct fun<A0, A1> { static tag<A0> F(A0); static tag<A1> F(A1); };
template <class T> const char* name(tag<T>) {
  if constexpr (std::is_same_v<T, const int&>) return "const int& (dangles)";
  else if constexpr (std::is_same_v<T, const std::string&>) return "const string& (dangles)";
  else if constexpr (std::is_same_v<T, std::string_view>) return "string_view (dangles)";
  else if constexpr (std::is_same_v<T, double>) return "double (silent fallback)";
  else if constexpr (std::is_same_v<T, long>) return "long (silent fallback)";
  else return "other";
}
template <class V, class T> void show(const char* l) { std::printf("%-36s %s\n", l, name(decltype(V::F(std::declval<T>())){})); }
int main() {
  std::puts("-- lent candidate in FUN, no twin");
  show<fun<const int&, double>, int>("C1 <const int&, double> from int");
  show<fun<const std::string&, std::string_view>, std::string>("C2 <const string&, string_view>");
  show<fun<const int&, long>, int>("C5 <const int&, long> from int");
  std::puts("-- lent candidate left out of FUN for an rvalue");
  show<fun<double>, int>("C1");
  show<fun<std::string_view>, std::string>("C2");
  show<fun<long>, int>("C5");
}
