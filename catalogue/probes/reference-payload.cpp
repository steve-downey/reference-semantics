#include <beman/tree_algorithms.hpp>
#include <beman/fingertree.hpp>
#include <string>
#include <cstdio>
using namespace beman::tree_algorithms;
int main(){ using C=const std::string&;
#ifdef BT
 auto t=BinaryTree<C>::leaf(std::string(40,'x')); std::printf("%s\n",t.value().c_str());
#elif defined(FR)
 auto t=FringeTree<C>::leaf(std::string(40,'x')); std::printf("%s\n",t.value().c_str());
#elif defined(RO)
 auto t=rose<C>(std::string(40,'x'),{}); std::printf("%s\n",t.inner.value.c_str());
#elif defined(FTREE)
 auto t=beman::fingertree::tree::FingerTree<C>::leaf(std::string(40,'x')); std::printf("%s\n",t.value().c_str());
#elif defined(BTM)
 std::string s(3,'q'); auto t=BinaryTree<std::string&>::leaf(s); std::printf("%s\n",t.value().c_str());
#endif
}
