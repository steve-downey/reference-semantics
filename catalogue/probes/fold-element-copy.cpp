#include <beman/transpose.hpp>
#include <algorithm>
#include <string>
#include <string_view>
#include <cstdio>
namespace bt=beman::transpose;
int main(){ std::vector<std::string> v{std::string(40,'a'),std::string(64,'x')};
 auto f=[](std::string_view b,const std::string&s){return s.size()>b.size()?std::string_view(s):b;};
 auto r0=std::ranges::fold_left(v,std::string_view{},f); std::printf("std %c\n",r0[0]);
#ifdef PTR
 auto p=bt::fold_left(v,(const std::string*)nullptr,[](const std::string*b,const std::string&s){return !b||s.size()>b->size()?&s:b;});
 std::printf("%c\n",(*p)[0]);
#elif defined(FRIGHT)
 auto r=bt::fold_right(v,std::string_view{},[&](const std::string&s,std::string_view b){return f(b,s);}); std::printf("%c\n",r[0]);
#else
 auto r=bt::fold_left(v,std::string_view{},f); std::printf("%c\n",r[0]);
#endif
}
