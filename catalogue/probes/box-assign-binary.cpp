#include <beman/tree_algorithms.hpp>
#include <cstdio>
using namespace beman::tree_algorithms;
int main(){ auto n=to_fix(BinaryTree<int>::node(1,BinaryTree<int>::node(2,BinaryTree<int>::leaf(4),BinaryTree<int>::leaf(5)),BinaryTree<int>::leaf(3)));
  n = std::move(*n.inner.left); std::printf("%d\n",n.inner.value); }
