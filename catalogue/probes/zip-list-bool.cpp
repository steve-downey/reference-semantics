#include <beman/transpose.hpp>
#include <beman/transpose/zip_list.hpp>
#include <cstdio>
namespace bt=beman::transpose;
int main(){ bt::zip_list<int> z{{1,2,3}}; auto&a=bt::applicative<bt::zip_list<int>>;
 auto b=a.invoke([](int i){return i>1;},z);
 auto c=a.invoke([](const bool&x){return x?1:0;},b); std::printf("%d%d%d\n",c.data[0],c.data[1],c.data[2]); }
