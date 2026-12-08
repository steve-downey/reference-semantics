#include <beman/tree_algorithms.hpp>
#include <string>
#include <cstdio>
using namespace beman::tree_algorithms;
int main(){ auto t=rose<std::string>(std::string(40,'b'),{rose<std::string>(std::string(40,'c'))});
 const std::string& r=fold_fix<const std::string&>([](const RoseF<std::string,std::string>& l)->const std::string&{return l.value;}, t);
 std::printf("%s\n",r.c_str()); }
