#include <beman/typeclass_tree_adapters/finger_tree.hpp>
#include <beman/fingertree.hpp>
#include <algorithm>
#include <functional>
#include <string>
#include <cstdio>
int main(){ using T=beman::fingertree::tree::FingerTree<std::string>;
 auto t=T::from_sequence({std::string(40,'z'),std::string(40,'b'),std::string(40,'a'),std::string(40,'c')});
 auto r=beman::tree_algorithms::fold_map<std::string>(std::identity{}, MAX, std::string{}, t);
 std::printf("%s\n",r.c_str()); }
