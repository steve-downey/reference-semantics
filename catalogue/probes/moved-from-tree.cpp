#include <beman/fingertree.hpp>
#include <beman/tree_algorithms.hpp>
#include <cstdio>
int main(){ using T=beman::fingertree::tree::FingerTree<int>;
 auto a=T::from_sequence({1,2,3}); auto b=std::move(a);
 std::printf("empty=%d\n",a.empty()); std::fflush(stdout); std::printf("size=%zu\n",a.size()); }
