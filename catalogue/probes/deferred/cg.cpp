#include <beman/transpose/optional.hpp>
#include <beman/transpose/expected.hpp>
#include <string>
namespace bt = beman::transpose;
struct F { std::string s; int operator()(int a, int b, int c) const { return a + b + c + (int)s.size(); } int operator()(int a) const { return a + (int)s.size(); } };
std::optional<int> f_fmap(const F& f, const std::optional<int>& a) { return bt::monad<std::optional<int>>.fmap(f, a); }
std::optional<int> f_fmap_rv(std::optional<int> a) { return bt::monad<std::optional<int>>.fmap(F{"abc"}, std::move(a)); }
std::optional<int> f_inv(const F& f, const std::optional<int>& a, const std::optional<int>& b, const std::optional<int>& c) { return bt::monad<std::optional<int>>.invoke(f, a, b, c); }
std::optional<int> f_inv_rv(std::optional<int> a, std::optional<int> b, std::optional<int> c) { return bt::monad<std::optional<int>>.invoke(F{"abc"}, std::move(a), std::move(b), std::move(c)); }
std::expected<std::string,int> f_ap(const std::expected<F,int>& f, const std::expected<std::string,int>& a) { return bt::monad<std::expected<std::string,int>>.fmap([](const std::string& s){ return s + "x"; }, a); }
