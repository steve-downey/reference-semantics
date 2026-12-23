// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// The reference rules the derived operations and the verbs keep:
// - a derived monad operation keeps its operands as views::all keeps a range,
//   so a bind that runs its continuation later is safe;
// - a fold hands the function the element itself;
// - a result that lends is made only from an operand that lends.

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <beman/transpose.hpp>
#include <beman/transpose/monad.hpp>
#include <beman/transpose/optional.hpp>

namespace bt = beman::transpose;

namespace {

std::string s(char c) { return std::string(40, c); }

// A monad whose bind runs its continuation only when the result is run.
template <class T>
struct later {
    using value_type = T;
    std::function<T()> run;
};
struct later_impl {
    template <class V>
    auto pure(this auto &&, V &&v) -> later<std::remove_cvref_t<V>> {
        return {[v = std::remove_cvref_t<V>(std::forward<V>(v))] { return v; }};
    }
    template <class A, class F>
    auto bind(this auto &&, const later<A> &m, F f)
        -> std::remove_cvref_t<std::invoke_result_t<F &, const A &>> {
        using R = std::remove_cvref_t<std::invoke_result_t<F &, const A &>>;
        return R{[m, f]() mutable { return f(m.run()).run(); }};
    }
};
struct later_monad : bt::derive_monad<later_impl> {
    using later_impl::bind;
    using later_impl::pure;
};

} // namespace

template <class T>
inline constexpr auto beman::transpose::monad<later<T>> = later_monad{};

namespace {

later<std::string> later_string(char c) {
    return {[c] { return s(c); }};
}

struct emp {
    std::string name;
};
std::optional<emp> find_emp() { return emp{s('x')}; }
#if defined(__cpp_lib_optional) && __cpp_lib_optional >= 202506L
// A handle: a context of a reference, where the library has one.
std::optional<const std::string &> name(const emp &e) { return e.name; }
#endif

} // namespace

TEST_CASE("derived monad operations over a bind that runs later",
          "[reference][monad]") {
    const auto &m = bt::monad<later<std::string>>;
    SECTION("fmap") {
        auto r = [&] {
            std::string big = s('y');
            return m.fmap([big](const std::string &x) { return x + big; },
                          later_string('x'));
        }();
        CHECK(r.run() == s('x') + s('y'));
    }
    SECTION("invoke") {
        auto r = [&] {
            std::string big = s('y');
            return m.invoke([big](const std::string &x,
                                  const std::string &y) { return x + y + big; },
                            later_string('x'), later_string('z'));
        }();
        CHECK(r.run() == s('x') + s('z') + s('y'));
    }
    SECTION("ap") {
        auto r = [&] {
            std::string big = s('y');
            auto g = m.pure(std::function<std::string(const std::string &)>(
                [big](const std::string &x) { return x + big; }));
            return m.ap(std::move(g), m.pure(s('z')));
        }();
        CHECK(r.run() == s('z') + s('y'));
    }
    SECTION("kleisli on a temporary monad object") {
        auto k = later_monad{}.kleisli(
            [](const std::string &x) { return later_monad{}.pure(x + "1"); },
            [](const std::string &x) { return later_monad{}.pure(x + "2"); });
        CHECK(k(std::string("0")).run() == "012");
    }
    SECTION("a function whose call operator is not const") {
        int calls = 0;
        auto r = m.fmap(
            [&calls](const std::string &x) mutable {
                ++calls;
                return x;
            },
            later_string('x'));
        CHECK(r.run() == s('x'));
        CHECK(calls == 1);
    }
}

TEST_CASE("a fold hands the function the element itself", "[reference][fold]") {
    const std::vector<std::string> v{s('a'), s('c'), s('b')};
    std::vector<const std::string *> left;
    std::vector<const std::string *> right;
    static_cast<void>(bt::fold_left(v, 0, [&](int n, const std::string &x) {
        left.push_back(&x);
        return n + 1;
    }));
    static_cast<void>(bt::fold_right(v, 0, [&](const std::string &x, int n) {
        right.push_back(&x);
        return n + 1;
    }));
    CHECK(left == std::vector{&v[0], &v[1], &v[2]});
    CHECK(right == std::vector{&v[2], &v[1], &v[0]});
}

TEST_CASE("a result that lends from an operand that lends",
          "[reference][lends]") {
    auto o = find_emp();
    SECTION("an lvalue owner") {
#if defined(__cpp_lib_optional) && __cpp_lib_optional >= 202506L
        auto r = bt::bind(o, name);
        CHECK(&*r == &o->name);
#endif
        auto v =
            bt::fmap([](const emp &e) { return std::string_view(e.name); }, o);
        CHECK(v->data() == o->name.data());
    }
    SECTION("an rvalue whose element lends") {
        const std::string text = s('t');
        std::optional<std::string_view> view(text);
        auto r = bt::fmap([](std::string_view x) { return x.substr(1); },
                          std::move(view));
        CHECK(r->data() == text.data() + 1);
    }
    SECTION("a pointer result is left to convention") {
        static const char *const names[] = {"zero", "one"};
        auto r =
            bt::fmap([](int i) { return names[i]; }, std::optional<int>(1));
        CHECK(std::string_view(*r) == "one");
    }
    SECTION("a result that does not lend, from an rvalue owner") {
        auto r =
            bt::fmap([](const emp &e) -> const std::string & { return e.name; },
                     find_emp());
        static_assert(std::is_same_v<decltype(r), std::optional<std::string>>);
        CHECK(*r == s('x'));
    }
}

TEST_CASE("a result that lends from an rvalue owner is the caller's to keep",
          "[reference][lends]") {
    // fmap and bind do not refuse these. A result that refers into the
    // function's argument is good until the operand is destroyed, at the end
    // of the full-expression; one that refers elsewhere outlives it.
    const auto view_of = [](const emp &e) { return std::string_view(e.name); };
    static_assert(std::is_same_v<decltype(bt::fmap(view_of, find_emp())),
                                 std::optional<std::string_view>>);

    SECTION("a view into the argument, used within the full-expression") {
        const std::size_t size = bt::fmap(view_of, find_emp())->size();
        CHECK(size == s('x').size());
        const std::string copy(*bt::fmap(view_of, find_emp()));
        CHECK(copy == s('x'));
    }
    SECTION("a view of something that outlives the operand") {
        const std::string table = s('t');
        auto r = bt::fmap([&](const emp &) { return std::string_view(table); },
                          find_emp());
        CHECK(r->data() == table.data());
    }
#if defined(__cpp_lib_optional) && __cpp_lib_optional >= 202506L
    SECTION("a handle into the argument, used within the full-expression") {
        static_assert(std::is_same_v<decltype(bt::bind(find_emp(), name)),
                                     std::optional<const std::string &>>);
        const std::size_t size = bt::bind(find_emp(), name)->size();
        CHECK(size == s('x').size());
    }
    SECTION("a handle to something that outlives the operand") {
        const std::string table = s('t');
        auto r = bt::bind(find_emp(), [&](const emp &) {
            return std::optional<const std::string &>(table);
        });
        CHECK(&*r == &table);
    }
#endif
}
