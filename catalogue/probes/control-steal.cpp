#include <beman/free_value_or/value_or.hpp>
#include <optional>
#include <expected>
#include <memory>
#include <string>
#include <string_view>
#include <cstdio>
namespace fvo=beman::free_value_or; using namespace std;
string L(){return string(64,(char)120);}
int main(){ string s=L(); auto v=fvo::value_or(optional<string&>(s),string("d")); auto w=fvo::or_invoke(optional<string&>(s),[]{return string();}); auto x=fvo::or_construct(optional<string&>(s)); printf("referent %zu",s.size()); }
