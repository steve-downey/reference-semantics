#include <beman/fingertree.hpp>
#include <beman/transpose.hpp>
#include <string_view>
#include <cstdio>
int main(){ std::string a(40,'a'),c(40,'c'); auto t=beman::fingertree::tree::FingerTreeRope<>::from_chunks(std::vector<std::string>{a,c});
 struct M{ using value_type=std::string_view; auto identity()const->std::string_view{return {};} auto combine(std::string_view a,std::string_view b)const->std::string_view{return a<b?b:a;} };
 auto r=beman::transpose::foldable<decltype(t)>.fold_map([](const std::string& x)->std::string_view{return x;}, t, M{});
 std::printf("%zu\n",r.size()); std::fflush(stdout); volatile char ch=r[0]; std::printf("%c\n",ch);}
