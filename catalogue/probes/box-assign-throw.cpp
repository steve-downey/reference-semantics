#include <beman/tree_algorithms.hpp>
#include <cstdio>
#include <string>
using namespace beman::tree_algorithms;
struct P{ std::string s; static inline bool boom=false; P(const char*c):s(c){} P(const P&o):s(o.s){ if(boom) throw 1;} P& operator=(const P&)=default; };
int main(){ auto mk=[](const char*x){ return to_fix(BinaryTree<P>::node(P("r"),BinaryTree<P>::leaf(P(x)),BinaryTree<P>::leaf(P(x)))); };
  auto a=mk("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"), b=mk("bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb");
  try{ P::boom=true; a=b; }catch(int){ P::boom=false; std::puts("caught"); } }
