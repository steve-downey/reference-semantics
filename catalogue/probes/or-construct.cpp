#include <beman/free_value_or/value_or.hpp>
#include <optional>
#include <string>
#include <string_view>
#include <cstdio>
namespace fvo=beman::free_value_or;
std::optional<std::string> mk(){return std::string(64,'x');}
int main(){
  auto v=fvo::or_construct<std::string_view>(mk(),"d");
  std::printf("%c\n",v[0]);
}
