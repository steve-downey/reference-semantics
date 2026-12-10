#include <beman/tree_algorithms.hpp>
#include <cstdio>
using namespace beman::tree_algorithms;
void read(const Nat& n){ *std::get<Succ<Nat>>(n.inner).pred = make_zero(); }
int main(){ const auto n=nat_from_int(3); read(n); std::printf("const tree now %d\n",nat_to_int(n));
 static_assert(std::is_same_v<decltype(*std::declval<const Box<int>&>()),int&>); static_assert(std::is_same_v<decltype(*std::declval<Box<int>&&>()),int&>); }
