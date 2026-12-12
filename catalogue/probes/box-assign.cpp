// pop the outermost Succ: n = *pred(n)
#include <beman/tree_algorithms.hpp>
#include <cstdio>
using namespace beman::tree_algorithms;
int main(){ auto n=nat_from_int(3);
#ifdef COPY
  n = *std::get<Succ<Nat>>(n.inner).pred;
#else
  n = std::move(*std::get<Succ<Nat>>(n.inner).pred);
#endif
  std::printf("%d\n",nat_to_int(n)); }
