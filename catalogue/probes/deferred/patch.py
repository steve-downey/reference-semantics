# Patch typeclass's monad.hpp: python3 patch.py monad.hpp ranges|owned
import sys
p,variant=sys.argv[1],sys.argv[2]; s=open(p).read()
def rep(o,n):
    global s
    assert s.count(o)==1,(s.count(o),o[:80]); s=s.replace(o,n)
own = variant=='owned'
# helper
rep("template <class Impl>\nstruct derive_monad : protected Impl {", """namespace detail {
// What a derived operation keeps of an operand: an rvalue is moved in and an
// lvalue is referred to, as views::all does.
template <class T>
using kept_t = std::conditional_t<std::is_lvalue_reference_v<T>,
    std::reference_wrapper<std::remove_reference_t<T>>, std::remove_cvref_t<T>>;
template <class T>
constexpr auto keep(T &&t) -> kept_t<T> { return kept_t<T>(std::forward<T>(t)); }
template <class T> struct is_kept_ref : std::false_type {};
template <class T> struct is_kept_ref<std::reference_wrapper<T>> : std::true_type {};
template <class T>
constexpr auto &unkeep(T &t) noexcept { if constexpr (is_kept_ref<std::remove_cv_t<T>>::value) return t.get(); else return t; }
} // namespace detail

template <class Impl>
struct derive_monad : protected Impl {""")
# fmap
rep("""            return impl_of(self).bind(std::forward<MA>(ma), [&](auto &&a) {
                return impl_of(self).pure(
                    std::invoke(function, std::forward<decltype(a)>(a)));
            });""","""            return impl_of(self).bind(std::forward<MA>(ma),
                [s = self, fn = detail::keep(std::forward<FUNCTION>(function))](auto &&a) mutable {
                return impl_of(s).pure(
                    std::invoke(detail::unkeep(fn), std::forward<decltype(a)>(a)));
            });""")
# invoke
head_cap = "h = std::remove_cvref_t<decltype(head)>(std::forward<decltype(head)>(head))" if own else "&head"
head_use = "h" if own else "head"
fn_inner = "fn2 = std::remove_cvref_t<decltype(detail::unkeep(fn))>(detail::unkeep(fn))" if own else "&fn"
fn_inner_use = "fn2" if own else "detail::unkeep(fn)"
rep("""            return self.bind(std::forward<FIRST>(first), [&](auto &&head) {
                if constexpr (sizeof...(REST) == 0) {
                    return self.pure(std::invoke(
                        function, std::forward<decltype(head)>(head)));
                } else {
                    return self.invoke(
                        [&function, &head](auto &&...tail) {
                            return std::invoke(
                                function, head,
                                std::forward<decltype(tail)>(tail)...);
                        },
                        std::forward<REST>(rest)...);
                }
            });""",f"""            return self.bind(std::forward<FIRST>(first),
                [s = self, fn = detail::keep(std::forward<FUNCTION>(function)),
                 rs = std::tuple<detail::kept_t<REST>...>(detail::keep(std::forward<REST>(rest))...)](auto &&head) mutable {{
                if constexpr (sizeof...(REST) == 0) {{
                    return s.pure(std::invoke(
                        detail::unkeep(fn), std::forward<decltype(head)>(head)));
                }} else {{
                    return std::apply([&](auto &...r) {{
                        return s.invoke(
                            [{fn_inner}, {head_cap}](auto &&...tail) mutable {{
                                return std::invoke(
                                    {fn_inner_use}, {head_use},
                                    std::forward<decltype(tail)>(tail)...);
                            }},
                            detail::unkeep(r)...);
                    }}, rs);
                }}
            }});""")
# ap
f_cap = "f = std::remove_cvref_t<decltype(function)>(std::forward<decltype(function)>(function))" if own else "&function"
f_use = "f" if own else "function"
rep("""            return self.bind(std::forward<MF>(mf), [&self,
                                                    &ma](auto &&function) {
                return self.bind(ma, [&self, &function](auto &&argument) {
                    return self.pure(std::invoke(
                        function, std::forward<decltype(argument)>(argument)));
                });
            });""",f"""            return self.bind(std::forward<MF>(mf), [s = self,
                                                    a = detail::keep(std::forward<MA>(ma))](auto &&function) mutable {{
                return s.bind(detail::unkeep(a), [s, {f_cap}](auto &&argument) mutable {{
                    return s.pure(std::invoke(
                        {f_use}, std::forward<decltype(argument)>(argument)));
                }});
            }});""")
open(p,'w').write(s)
