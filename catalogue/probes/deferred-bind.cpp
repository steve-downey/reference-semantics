// user monad with deferred bind, only pure+bind; OP selects
#include <beman/transpose/monad.hpp>
#include <cstdio>
#include <functional>
#include <string>
namespace bt=beman::transpose;
template<class T> struct later{ using value_type=T; std::function<T()> run; };
struct later_impl{
 template<class V> auto pure(this auto&&,V&&v)->later<std::remove_cvref_t<V>>{return {[v=std::remove_cvref_t<V>(std::forward<V>(v))]{return v;}};}
 template<class A,class F> auto bind(this auto&&,const later<A>&m,F f)->std::remove_cvref_t<std::invoke_result_t<F&,const A&>>{
  using R=std::remove_cvref_t<std::invoke_result_t<F&,const A&>>; return R{[m,f]()mutable{return f(m.run()).run();}};}
};
struct later_map:bt::derive_monad<later_impl>{using later_impl::bind;using later_impl::pure;};
template<class T> inline constexpr auto bt::monad<later<T>> =later_map{};
int main(){ const auto&m=bt::monad<later<std::string>>; later<std::string> a{[]{return std::string(64,'x');}};
 std::string big(64,'y');
#if OP==1
 auto r=m.fmap([big](const std::string&s){return s+big;},a);
#elif OP==2
 auto r=m.invoke([big](const std::string&s,const std::string&t){return s+t+big;},a,a);
#elif OP==3
 auto g=m.pure([big](const std::string&s){return s+big;}); auto r=m.ap(g,m.pure(std::string(64,'z')));
#elif OP==4
 auto k=m.kleisli([m](const std::string&s){return m.pure(s);},[m](const std::string&s){return m.pure(s);}); auto r=k(std::string(64,'q'));
#endif
 std::printf("%zu\n",r.run().size()); }
