// conformance/typeclass/runtime.cpp                                   -*-C++-*-
// The typeclass verbs and instances against the catalogue's rules.
// catalogue/rules.md#element-handover, #callable-warrant, #deferred-continuation.

#include <conformance/check.hpp>

#include <beman/fingertree.hpp>
#include <beman/transpose.hpp>
#include <beman/transpose/monad.hpp>
#include <beman/transpose/optional.hpp>
#include <beman/tree_algorithms.hpp>

#include <algorithm>
#include <cstdio>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace bt = beman::transpose;
namespace ta = beman::tree_algorithms;
namespace ft = beman::fingertree::tree;

namespace {

std::string s(char c) { return std::string(40, c); }

// Reading every byte of the result makes AddressSanitizer report a view into
// storage that is gone; the comparison makes a wrong view fail without it.
bool read_is(std::string_view r, char c) {
    return r.size() == 40 && std::all_of(r.begin(), r.end(), [c](char x) { return x == c; });
}

// element-handover: for an lvalue operand the function is handed the element itself.
// The state is a view of the longest element seen; a copy handed in would leave it dangling.
constexpr auto longer = [](std::string_view b, const std::string& x) {
    return x.size() > b.size() || (x.size() == b.size() && std::string_view(x) > b) ? std::string_view(x) : b;
};
CONFORMANCE_CASE("element-handover", "fold-left-vector") {
    std::vector<std::string> v{s('a'), s('c'), s('b')};
    return read_is(bt::fold_left(v, std::string_view{}, longer), 'c');
}
CONFORMANCE_CASE("element-handover", "fold-right-vector") {
    std::vector<std::string> v{s('a'), s('c'), s('b')};
    return read_is(
        bt::fold_right(v, std::string_view{}, [](const std::string& x, std::string_view b) { return longer(b, x); }),
        'c');
}

// fold_map with a monoid whose value is a view: each container must hand over its elements.
struct max_view {
    using value_type = std::string_view;
    auto identity() const -> std::string_view { return {}; }
    auto combine(std::string_view a, std::string_view b) const -> std::string_view { return a < b ? b : a; }
};
constexpr auto as_view = [](const std::string& x) -> std::string_view { return x; };
template <class C> bool fold_map_hands_over(const C& t) {
    return read_is(bt::foldable<C>.fold_map(as_view, t, max_view{}), 'c');
}
CONFORMANCE_CASE("element-handover", "fold-map-vector") {
    return fold_map_hands_over(std::vector<std::string>{s('a'), s('c')});
}
CONFORMANCE_CASE("element-handover", "fold-map-finger-tree") {
    return fold_map_hands_over(ft::FingerTree<std::string>::from_sequence({s('a'), s('c')}));
}
CONFORMANCE_CASE("element-handover", "fold-map-rope") {
    return fold_map_hands_over(ft::FingerTreeRope<>::from_chunks(std::vector<std::string>{s('a'), s('c')}));
}
CONFORMANCE_CASE("element-handover", "fold-map-binary-tree") {
    using B = ta::BinaryTree<std::string>;
    return fold_map_hands_over(B::node(s('b'), B::leaf(s('a')), B::leaf(s('c'))));
}
CONFORMANCE_CASE("element-handover", "fold-map-fringe-tree") {
    using B = ta::FringeTree<std::string>;
    return fold_map_hands_over(B::branch(B::leaf(s('a')), B::leaf(s('c'))));
}
CONFORMANCE_CASE("element-handover", "fold-map-rose") {
    return fold_map_hands_over(ta::rose<std::string>(s('b'), {ta::rose<std::string>(s('c'))}));
}

// callable-warrant: the plain verbs decay a returned reference.
struct emp {
    std::string name;
};
constexpr auto name_of = [](const emp& e) -> const std::string& { return e.name; };
CONFORMANCE_STATIC("callable-warrant", "fmap-decays-optional",
                   std::is_same_v<decltype(bt::fmap(name_of, std::declval<std::optional<emp>&>())),
                                  std::optional<std::string>>)
CONFORMANCE_STATIC("callable-warrant", "fmap-decays-vector",
                   std::is_same_v<decltype(bt::fmap(name_of, std::declval<std::vector<emp>&>())),
                                  std::vector<std::string>>)
CONFORMANCE_STATIC("callable-warrant", "invoke-decays-optional",
                   std::is_same_v<decltype(bt::invoke([](const emp& e, const emp&) -> const std::string& {
                                      return e.name;
                                  }, std::declval<std::optional<emp>&>(), std::declval<std::optional<emp>&>())),
                                  std::optional<std::string>>)
CONFORMANCE_CASE("callable-warrant", "fmap-decayed-result-outlives-owner") {
    auto r = bt::fmap(name_of, std::optional<emp>(emp{s('x')}));
    return r && read_is(*r, 'x');
}

// deferred-continuation: the derived operations are safe over a bind that runs later.
template <class T> struct later {
    using value_type = T;
    std::function<T()> run;
};
struct later_impl {
    template <class V> auto pure(this auto&&, V&& v) -> later<std::remove_cvref_t<V>> {
        return {[v = std::remove_cvref_t<V>(std::forward<V>(v))] { return v; }};
    }
    template <class A, class F>
    auto bind(this auto&&, const later<A>& m, F f) -> std::remove_cvref_t<std::invoke_result_t<F&, const A&>> {
        using R = std::remove_cvref_t<std::invoke_result_t<F&, const A&>>;
        return R{[m, f]() mutable { return f(m.run()).run(); }};
    }
};
struct later_monad : bt::derive_monad<later_impl> {
    using later_impl::bind;
    using later_impl::pure;
};
} // namespace
template <class T> inline constexpr auto beman::transpose::monad<later<T>> = later_monad{};
namespace {

later<std::string> later_string(char c) {
    return {[c] { return s(c); }};
}
CONFORMANCE_CASE("deferred-continuation", "fmap") {
    const auto& m   = bt::monad<later<std::string>>;
    std::string big = s('y');
    auto        r   = m.fmap([big](const std::string& x) { return x + big; }, later_string('x'));
    return r.run() == s('x') + s('y');
}
CONFORMANCE_CASE("deferred-continuation", "invoke") {
    const auto& m   = bt::monad<later<std::string>>;
    std::string big = s('y');
    auto        a   = later_string('x');
    auto        r   = m.invoke([big](const std::string& x, const std::string& y) { return x + y + big; }, a, a);
    return r.run() == s('x') + s('x') + s('y');
}
CONFORMANCE_CASE("deferred-continuation", "ap") {
    const auto& m   = bt::monad<later<std::string>>;
    std::string big = s('y');
    auto        g   = m.pure(std::function<std::string(const std::string&)>(
        [big](const std::string& x) { return x + big; }));
    auto        r   = m.ap(g, m.pure(s('z')));
    return r.run() == s('z') + s('y');
}

} // namespace

int main(int argc, char** argv) { return conformance::main(argc, argv, "typeclass", ""); }
