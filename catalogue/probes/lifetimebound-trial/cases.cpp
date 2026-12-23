#include <beman/expected/expected.hpp>
#include <cstddef>
#include <map>
#include <string>
#include <string_view>
namespace bx = beman::expected;
bx::expected<std::string, int> f();
bx::expected<int, int> g();
bx::expected<int, std::string> h();
extern std::map<int, std::string> names;
inline constexpr auto name = [](const std::string& s) -> const std::string& { return s; };
inline constexpr auto view = [](const std::string& s) { return std::string_view(s); };
std::size_t use(const bx::expected<const std::string&, int>&);
#if CASE == 1
void t() { auto r = f().transform(name); use(r); }                       // dangles
#elif CASE == 2
std::size_t t() { return f().transform(name).value().size(); }           // safe: full-expression
#elif CASE == 3
void t() { auto m = g().transform([&](int k) -> const std::string& { return names.at(k); }); use(m); } // safe: other object
#elif CASE == 4
std::size_t t() { auto v = f().transform([](std::string&& s) { return s; }); return v.value().size(); } // safe: value
#elif CASE == 5
std::size_t t() { auto sv = f().transform(view); return sv.value().size(); }  // dangles: view kept
#elif CASE == 6
void t() { const auto& cr = f().transform(name); use(cr); }              // dangles
#elif CASE == 7
std::size_t t() { std::size_t n = 0; for (char c : f().transform(name).value()) n += c; return n; } // safe: range-for
#elif CASE == 8
auto t() { return f().transform(name); }                                 // dangles: returned
#elif CASE == 9
void t() { auto r = f().and_then([](const std::string& s) { return bx::expected<const std::string&, int>(s); }); use(r); } // dangles
#elif CASE == 10
std::size_t t() { auto r = h().or_else([](const std::string& s) { return bx::expected<int, const std::string&>(bx::unexpect, s); }); return r.error().size(); } // dangles
#elif CASE == 11
std::size_t t() { auto r = h().transform_error(name); return r.error().size(); } // dangles
#elif CASE == 12
std::size_t t() { auto r = h().transform_error([&](const std::string&) -> const std::string& { return names.at(1); }); return r.error().size(); } // safe: other object
#elif CASE == 13
void t() { use(f().transform(name)); }                                   // safe: argument
#endif
