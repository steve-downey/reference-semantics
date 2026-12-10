#include <beman/transpose.hpp>
#include <string>
#include <cstdio>
namespace bt=beman::transpose;
struct parse_error{std::string msg; bool operator==(const parse_error&)const=default;};
struct io_error{std::string msg; bool operator==(const io_error&)const=default;};
int main(){ bt::error_set<parse_error,io_error> e{parse_error{std::string(64,'x')}};
 const std::string& m=e.visit([](const auto& x)->const std::string&{return x.msg;});
 std::printf("%c\n",m[0]); }
