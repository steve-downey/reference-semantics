#include <beman/tree_algorithms.hpp>
#include <beman/fingertree.hpp>
#include <beman/transpose.hpp>
#include <algorithm>
#include <string>
#include <string_view>
#include <cstdio>
struct maxsv{ using value_type=std::string_view; auto identity()const->std::string_view{return {};} auto combine(std::string_view a,std::string_view b)const->std::string_view{return std::max(a,b);} };
std::string s(char c){return std::string(40,c);}
int main(){
#if defined(BT)
 using B=beman::tree_algorithms::BinaryTree<std::string>; auto t=B::node(s('b'),B::leaf(s('a')),B::leaf(s('c')));
#elif defined(FR)
 using B=beman::tree_algorithms::FringeTree<std::string>; auto t=B::branch(B::leaf(s('a')),B::leaf(s('c')));
#elif defined(RO)
 auto t=beman::tree_algorithms::rose<std::string>(s('b'),{beman::tree_algorithms::rose<std::string>(s('c'))});
#elif defined(ROPE)
 auto t=beman::fingertree::tree::FingerTreeRope<>::from_chunks({s('a'),s('c')});
#elif defined(FTREE)
 auto t=beman::fingertree::tree::FingerTree<std::string>::from_sequence({s('a'),s('c')});
#else
 std::vector<std::string> t{s('a'),s('c')};
#endif
 auto r=beman::transpose::foldable<decltype(t)>.fold_map([](const std::string& x)->std::string_view{return x;}, t, maxsv{});
 std::printf("%.*s\n",(int)r.size(),r.data()); }
