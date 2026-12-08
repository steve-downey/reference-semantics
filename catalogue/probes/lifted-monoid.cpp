#include <beman/transpose.hpp>
#include <beman/transpose/induced_monoid.hpp>
#include <beman/transpose/sender.hpp>
#include <cstdio>
#include <vector>
namespace bt=beman::transpose;
struct mod_sum{int m=7; int identity()const{return 0;} int combine(int a,int b)const{return (a+b)%m;}};
using S=bt::sender<int>; using App=std::remove_cvref_t<decltype(bt::applicative<S>)>;
int main(){ std::vector<int> v{3,4,5};
 auto s=bt::fold_map([](const int&i){return S::ready(i);},v,bt::lifted_monoid<App,S,mod_sum>{mod_sum{7}});
 std::printf("%d (want 5)\n",s.get()); }
