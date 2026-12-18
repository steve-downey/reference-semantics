// conformance/free_value_or/refusal.cpp -*-C++-*- Calls to the free_value_or
// functions that a rule says are ill-formed, one per compilation, selected by
// -DCASE_<name>.  With -DCONTROL the same call is made with the operand the
// rule allows, and must compile. catalogue/rules.md#value-result-lender,
// #temporary-refusal.

#include <beman/free_value_or/free_value_or.hpp>

#include <initializer_list>
#include <optional>
#include <ranges>
#include <string>
#include <string_view>
#include <utility>

namespace fvo = beman::free_value_or;

namespace {

struct S {
    std::string s;
};

std::string                long_string() { return std::string(64, 'x'); }
std::optional<std::string> owner() { return long_string(); }

// A view that declares that it lends, with a constructor from an initializer
// list. A view that declares nothing is not refused, as in Ranges.
struct V {
    const char* p = "";
    V(const std::string& s) : p(s.data()) {}
    V(std::initializer_list<char>) : p("i") {}
    const char* begin() const { return p; }
    const char* end() const { return p; }
};
} // namespace
template <>
inline constexpr bool std::ranges::enable_borrowed_range<V> = true;
namespace {

[[maybe_unused]] void run() {
#if defined(CASE_value_or_fallback)
    // value-result-lender: a string_view result made from a temporary
    // fallback.
    std::optional<std::string_view> o;
    std::string                     fallback = long_string();
#ifdef CONTROL
    (void)fvo::value_or(o, fallback);
#else
    (void)fvo::value_or(o, long_string());
#endif
#elif defined(CASE_or_invoke_fallback)
    // value-result-lender: a string_view result made from a temporary the
    // invocable returns.
    std::optional<std::string_view> o;
    static const std::string        kept = long_string();
#ifdef CONTROL
    (void)fvo::or_invoke(o, [] { return std::string_view(kept); });
#else
    (void)fvo::or_invoke(o, [] { return long_string(); });
#endif
#elif defined(CASE_or_construct_fallback)
    // value-result-lender: a string_view result constructed from a temporary
    // argument.
    std::optional<std::string_view> o;
    std::string                     fallback = long_string();
#ifdef CONTROL
    (void)fvo::or_construct(o, fallback);
#else
    (void)fvo::or_construct(o, long_string());
#endif
#elif defined(CASE_or_construct_rvalue_owner)
    // value-result-lender: a view into the payload of an rvalue owner.
    std::optional<std::string> o = owner();
#ifdef CONTROL
    (void)fvo::or_construct<std::string_view>(o, "d");
#else
    (void)fvo::or_construct<std::string_view>(std::move(o), "d");
#endif
#elif defined(CASE_or_construct_list_rvalue_owner)
    // value-result-lender: the initializer-list overload, a view into an
    // rvalue owner's payload. The initializer list is itself an rvalue that
    // does not lend, so the control names both the owner and the argument,
    // through the other overload.
    std::optional<std::string> o = owner();
#ifdef CONTROL
    std::string named = long_string();
    (void)fvo::or_construct<V>(o, named);
#else
    (void)fvo::or_construct<V>(std::move(o), {'a'});
#endif
#elif defined(CASE_reference_or_rvalue_owner)
    // temporary-refusal: a reference into an rvalue owner's payload.
    std::optional<S> o = S{"o"};
    S                fallback{"f"};
#ifdef CONTROL
    (void)fvo::reference_or(o, fallback);
#else
    (void)fvo::reference_or(std::move(o), fallback);
#endif
#elif defined(CASE_reference_or_temporary_fallback)
    // temporary-refusal: a reference to a temporary fallback.
    S                 a{"a"};
    std::optional<S&> h(a);
    S                 fallback{"f"};
#ifdef CONTROL
    (void)fvo::reference_or(h, fallback);
#else
    (void)fvo::reference_or(h, S{"f"});
#endif
#else
#error "no case selected"
#endif
}

} // namespace

int main() { run(); }
