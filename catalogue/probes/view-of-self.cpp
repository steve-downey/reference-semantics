#include <beman/free_value_or/value_or.hpp>
#include <optional>
#include <expected>
#include <memory>
#include <string>
#include <string_view>
#include <cstdio>
namespace fvo=beman::free_value_or; using namespace std;
string L(){return string(64,(char)120);}
struct N{string s; explicit operator bool()const{return true;} string_view operator*()const{return s;}}; int main(){ auto v=fvo::value_or(N{L()},string_view("d")); putchar(v[0]); }
