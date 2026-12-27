// In a contract predicate a variable of type reference to T reads as const T,
// [expr.prim.id.unqual]/7.2, while a pointer is const only at the top level:
// the referent is made const, the pointee is not. A result binding of a
// function returning a reference is const T, [expr.prim.id.unqual]/6.1.
#include <cstdio>
#if __cpp_contracts
#include <contracts>
void handle_contract_violation(const std::contracts::contract_violation&) {}
#endif
#if CASE == 1 // modify through a reference parameter in a precondition
void f(int& r) pre(++r > 0) {}
#elif CASE == 2 // modify through a pointer parameter in a precondition
void f(int* p) pre(++*p > 0) {}
#elif CASE == 3 // modify through the result binding of a reference-returning function
int& f(int& x) post(r : ++r > 0) { return x; }
#endif
int main() { std::printf("compiled\n"); }
