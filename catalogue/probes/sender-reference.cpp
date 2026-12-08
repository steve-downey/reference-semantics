#include <beman/transpose.hpp>
#include <beman/transpose/sender.hpp>
#include <string>
#include <cstdio>
namespace bt=beman::transpose;
int main(){ std::string s(64,'x');
 const std::string& r=bt::sender<const std::string&>::ready(s).get();
 std::printf("same=%d\n",&r==&s); std::printf("%c\n",r[0]); }
