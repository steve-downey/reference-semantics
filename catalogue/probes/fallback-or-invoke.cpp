#include <beman/free_value_or/value_or.hpp>
#include <optional>
#include <expected>
#include <memory>
#include <string>
#include <string_view>
#include <cstdio>
namespace fvo=beman::free_value_or; using namespace std;
string L(){return string(64,(char)120);}
int main(){ optional<string_view> o; auto v=fvo::or_invoke(o,[]{return L();}); static_assert(is_same_v<decltype(v),string_view>); putchar(v[0]); }
