// user lender context whose instance supplies only pure + ap; invoke is derived
#include <beman/transpose/apply.hpp>
#include <cstdio>
#include <optional>
#include <mutex>
namespace bt=beman::transpose;
template<class T> struct ctx{ using value_type=std::remove_cvref_t<T>; std::optional<T> o; };
struct impl{ template<class V> constexpr auto pure(this auto&&,V&&v)->ctx<std::remove_cvref_t<V>>{return {std::forward<V>(v)};}
 template<class F,class A> requires requires(F&&f,A&&a){std::invoke(*std::forward<F>(f).o,*std::forward<A>(a).o);}
 constexpr auto ap(this auto&&,F&&f,A&&a){ using R=std::remove_cvref_t<decltype(std::invoke(*std::forward<F>(f).o,*std::forward<A>(a).o))>; return ctx<R>{std::invoke(*std::forward<F>(f).o,*std::forward<A>(a).o)};} };
struct map:bt::derive_applicative<impl>{}; template<class T> inline constexpr auto bt::applicative<ctx<T>> =map{};
int main(){ int x=1,y=2; ctx<int&> a{x},b{y}; 
#if OP==1
 int*p=nullptr,*q=nullptr; (void)bt::invoke([&](int&u,int&v){p=&u;q=&v;u+=10;v+=10;return 0;},a,b);
 std::printf("x=%d y=%d first-is-referent=%d second-is-referent=%d\n",x,y,p==&x,q==&y);
#else
 std::mutex m; ctx<std::mutex&> c{m}; (void)bt::invoke([](std::mutex&,int&){return 0;},c,b);
#endif
}
