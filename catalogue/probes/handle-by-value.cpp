#include <beman/transpose/optional.hpp>
#include <cstdio>
#include <string>
#include <string_view>
namespace bt=beman::transpose;
struct emp{std::string name;};
std::optional<emp> find(int){return emp{std::string(64,'x')};}
std::optional<const std::string&> name(const emp&e){return e.name;}
int main(){
#if OP==1
 auto r=bt::bind(find(1),name); char c=(*r)[0];
#elif OP==2
 auto k=bt::kleisli<std::optional<int>>([](int i){return find(i);},name); auto r=k(1); char c=(*r)[0];
#elif OP==3
 auto r=bt::fmap([](const emp&e){return std::string_view(e.name);},find(1)); char c=(*r)[0];
#elif OP==4
 auto r=find(1).and_then(name); char c=(*r)[0]; // control: std member
#elif OP==5
 auto r=bt::fmap([](const emp&e)->const std::string&{return e.name;},find(1)); static_assert(std::is_same_v<decltype(r),std::optional<std::string>>);char c=(*r)[0];
#elif OP==6
 auto r=bt::fmap(name,find(1)); char c=(**r)[0]; // function returning a handle, fmap
#elif OP==7
 auto r=bt::invoke([](const emp&e,const emp&)->const std::string&{return e.name;},find(1),find(2)); char c=(*r)[0];
#endif
 std::printf("%c\n",c); }
