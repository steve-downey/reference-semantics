// tests/beman/expected/expected_rvalue_result.test.cpp               -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// Beman-only: what and_then, or_else, transform and transform_error do on an
// rvalue expected when the callable's result refers to something.
//
// The operations do not refuse such a result. A reference the callable
// returns need not be into its argument, and the result type does not say
// which it is. A result that does refer into the argument is the caller's to
// use before the expected is destroyed, and is not kept in a variable.
//
// The cases under "accepted" are only named in unevaluated operands: kept in
// a variable they would dangle. The test cases that run are uses that are
// well defined.

#include <beman/expected/expected.hpp>

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

using namespace beman::expected;

namespace rvalue_result_test {

struct named {
    std::string name;
};

inline constexpr auto name_of    = [](const named& n) -> const std::string& { return n.name; };
inline constexpr auto view_of    = [](const named& n) { return std::string_view(n.name); };
inline constexpr auto lend_value = [](const named& n) { return expected<const named&, int>(n); };
inline constexpr auto lend_error = [](const named& n) { return expected<int, const std::string&>(unexpect, n.name); };

// Accepted: each of these was refused while the operations tested the
// owner's value category against the callable's return type.
static_assert(std::is_same_v<decltype(std::declval<expected<named, int>>().transform(name_of)),
                             expected<const std::string&, int>>);
static_assert(std::is_same_v<decltype(std::declval<const expected<named, int>>().transform(name_of)),
                             expected<const std::string&, int>>);
static_assert(std::is_same_v<decltype(std::declval<expected<named, int>>().transform(view_of)),
                             expected<std::string_view, int>>);
static_assert(std::is_same_v<decltype(std::declval<expected<int, named>>().transform_error(name_of)),
                             expected<int, const std::string&>>);
static_assert(std::is_same_v<decltype(std::declval<expected<void, named>>().transform_error(name_of)),
                             expected<void, const std::string&>>);
static_assert(std::is_same_v<decltype(std::declval<expected<int&, named>>().transform_error(name_of)),
                             expected<int&, const std::string&>>);
static_assert(
    std::is_same_v<decltype(std::declval<expected<named, int>>().and_then(lend_value)), expected<const named&, int>>);
static_assert(std::is_same_v<decltype(std::declval<expected<int, named>>().or_else(lend_error)),
                             expected<int, const std::string&>>);

// optional<T&> declares that it lends, whether or not the standard library
// in use declares it a borrowed range.
static_assert(detail::lends<std::optional<int&>>);
static_assert(detail::lends<const std::optional<const int&>>);
static_assert(!detail::lends<std::optional<int>>);

} // namespace rvalue_result_test

using namespace rvalue_result_test;

TEST_CASE("rvalue result: a reference into the argument is good within the full-expression", "[rvalue-result]") {
    const std::size_t value_size = expected<named, int>(named{"abc"}).transform(name_of).value().size();
    CHECK(value_size == 3);

    const std::size_t error_size =
        expected<int, named>(unexpect, named{"abcd"}).transform_error(name_of).error().size();
    CHECK(error_size == 4);

    const std::size_t void_error_size =
        expected<void, named>(unexpect, named{"ab"}).transform_error(name_of).error().size();
    CHECK(void_error_size == 2);

    const std::string copy = expected<named, int>(named{"abc"}).and_then(lend_value).value().name;
    CHECK(copy == "abc");

    const std::string error_copy = expected<int, named>(unexpect, named{"abc"}).or_else(lend_error).error();
    CHECK(error_copy == "abc");
}

TEST_CASE("rvalue result: a reference to another object outlives the expected", "[rvalue-result]") {
    const std::map<int, std::string> names{{1, "one"}, {2, "two"}};

    auto found = expected<int, int>(2).transform([&](int key) -> const std::string& { return names.at(key); });
    static_assert(std::is_same_v<decltype(found), expected<const std::string&, int>>);
    REQUIRE(found.has_value());
    CHECK(&found.value() == &names.at(2));

    auto described =
        expected<int, int>(unexpect, 1).transform_error([&](int key) -> const std::string& { return names.at(key); });
    REQUIRE_FALSE(described.has_value());
    CHECK(&described.error() == &names.at(1));

    const named fallback{"fallback"};
    auto        chained = expected<int, int>(0).and_then([&](int) { return expected<const named&, int>(fallback); });
    REQUIRE(chained.has_value());
    CHECK(&chained.value() == &fallback);

    int  recovered = 7;
    auto retried   = expected<int&, named>(unexpect, named{"lost"}).or_else([&](named&&) {
        return expected<int&, int>(recovered);
    });
    REQUIRE(retried.has_value());
    CHECK(&retried.value() == &recovered);
}

TEST_CASE("rvalue result: a view of something with static storage outlives the expected", "[rvalue-result]") {
    auto label = expected<int, int>(1).transform([](int) { return std::string_view("one"); });
    REQUIRE(label.has_value());
    CHECK(label.value() == "one");
}

TEST_CASE("rvalue result: a value result keeps nothing", "[rvalue-result]") {
    auto owned = expected<named, int>(named{"abc"}).transform([](named&& n) { return std::move(n.name); });
    static_assert(std::is_same_v<decltype(owned), expected<std::string, int>>);
    REQUIRE(owned.has_value());
    CHECK(owned.value() == "abc");
}
