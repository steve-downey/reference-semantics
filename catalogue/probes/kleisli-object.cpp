// kleisli holds SELF&: a stateful monad object that is a temporary
#include <beman/transpose/monad.hpp>
#include <optional>
#include <cstdio>
#include <string>
namespace bt=beman::transpose;
struct impl{ std::string tag;
 template<class V> auto pure(this auto&&,V&&v)->std::optional<std::remove_cvref_t<V>>{return v;}
 template<class S,class A,class F> auto bind(this S&&self,const std::optional<A>&m,F&&f)->std::remove_cvref_t<std::invoke_result_t<F,const A&>>{ std::printf("%c\n",self.tag[0]); if(!m) return {}; return f(*m);} };
struct map:bt::derive_monad<impl>{using impl::bind;using impl::pure;using impl::tag;};
map mk(){map m;m.tag=std::string(64,'t');return m;}
int main(){ auto f=[](int i){return std::optional<int>(i);}; auto k=mk().kleisli(f,f); return *k(0); }
