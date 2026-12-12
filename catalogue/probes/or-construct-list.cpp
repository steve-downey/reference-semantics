#include <beman/free_value_or/value_or.hpp>
#include <optional>
#include <expected>
#include <memory>
#include <string>
#include <string_view>
#include <cstdio>
namespace fvo=beman::free_value_or; using namespace std;
string L(){return string(64,(char)120);}
struct V{const char*p; V(const string&s):p(s.data()){} V(initializer_list<char>){p="i";} }; optional<string> f(){return L();} int main(){ auto v=fvo::or_construct<V>(f(),{(char)97}); putchar(v.p[0]); }
