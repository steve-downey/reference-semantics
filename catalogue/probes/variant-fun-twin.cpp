// variant injection: FUN with a lent const X& alternative, kept, deleted twin, ambiguous.
// See catalogue/rules.md#refusal-form.
#include <string>
#include <string_view>
#include <type_traits>
// The imaginary FUN of [variant.ctor]/14 for two alternatives, three ways.
template <class T> struct tag { using type = T; };
template <class A0, class A1> struct fun {
  static tag<A0> F(A0);
  static tag<A1> F(A1);
};
#if defined(TWIN)
// Deleted twin for each const X& alternative: an rvalue X selects it.
template <class A0, class A1> struct fun2 : fun<A0, A1> {
  using fun<A0, A1>::F;
  static void F(std::remove_reference_t<A0>&&) = delete;
};
#define FUN fun2
#else
#define FUN fun
#endif
template <class V, class T> using pick = decltype(V::F(std::declval<T>()));
#ifdef C1 // lent int beside an owned double, from an int prvalue
using r = pick<FUN<const int&, double>, int>;
#endif
#ifdef C2 // lent string beside an owned string_view, from a string prvalue
using r = pick<FUN<const std::string&, std::string_view>, std::string>;
#endif
#ifdef C3 // lent int beside an owned int, from an int prvalue
using r = pick<FUN<const int&, int>, int>;
#endif
#ifdef C4 // lent int beside an owned double, from an int lvalue
using r = pick<FUN<const int&, double>, int&>;
#endif
#ifdef C5 // lent int beside an owned long, from an int prvalue
using r = pick<FUN<const int&, long>, int>;
#endif
#ifdef REMOVED
#endif
static_assert(sizeof(r*) > 0);
int main() {}
