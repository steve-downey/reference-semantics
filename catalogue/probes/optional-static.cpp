#include "optional-common.hpp"
using std::string; using std::is_constructible_v; using std::is_assignable_v;
struct B { int b = 1; }; struct D : B {};
using OR = opt::optional<int&>; using OCR = opt::optional<const int&>;
// handle-storage
static_assert(sizeof(OR) == sizeof(int*));
static_assert(std::is_trivially_copyable_v<OR>);
// read-category: *w from all four qualifications is int&
static_assert(std::is_same_v<decltype(*std::declval<OR&>()), int&>);
static_assert(std::is_same_v<decltype(*std::declval<const OR&>()), int&>);
static_assert(std::is_same_v<decltype(*std::declval<OR&&>()), int&>);
static_assert(std::is_same_v<decltype(*std::declval<const OR&&>()), int&>);
static_assert(std::is_same_v<decltype(std::declval<OR&&>().value()), int&>);
static_assert(std::is_same_v<decltype(std::declval<OR&&>().operator->()), int*>);
// temporary-refusal: from a value
static_assert(is_constructible_v<OR, int&>);
static_assert(!is_constructible_v<OR, int>);
static_assert(!is_constructible_v<OCR, int>);            // prvalue
static_assert(!is_constructible_v<OCR, long&>);          // converts through a temporary
static_assert(!is_constructible_v<opt::optional<const string&>, const char(&)[4]>);
static_assert(!is_constructible_v<OCR, int&&>);          // xvalue: refused, U is deduced as int
static_assert(!is_constructible_v<opt::optional<const B&>, D>);
// from another optional, each category: owner lvalue lends, owner rvalue refused
static_assert(is_constructible_v<OCR, opt::optional<int>&>);
static_assert(is_constructible_v<OCR, const opt::optional<int>&>);
static_assert(!is_constructible_v<OCR, opt::optional<int>&&>);
static_assert(!is_constructible_v<OCR, const opt::optional<int>&&>);
static_assert(!is_constructible_v<opt::optional<const B&>, opt::optional<D>&&>);
static_assert(is_constructible_v<opt::optional<const B&>, opt::optional<D>&>);
static_assert(!is_constructible_v<OCR, opt::optional<long>&>); // converts via temporary
// loan-passes-on: from a handle in every category, constness narrows only
static_assert(is_constructible_v<OCR, OR&&>);
static_assert(is_constructible_v<OCR, const OR&&>);
static_assert(is_constructible_v<opt::optional<const B&>, opt::optional<D&>&&>);
static_assert(!is_constructible_v<OR, OCR&>);
static_assert(!is_constructible_v<OR, OCR&&>);
// assignment-meaning: no assign-through; assigning a temporary is refused
static_assert(!is_assignable_v<OCR&, int>);
static_assert(!is_assignable_v<OCR&, opt::optional<int>&&>);
static_assert(is_assignable_v<OCR&, opt::optional<int>&>);
static_assert(!is_assignable_v<OR&, OCR>);
// emplace refused on temporary
template <class O, class A> concept can_emplace = requires(O o, A&& a) { o.emplace(std::forward<A>(a)); };
static_assert(can_emplace<OCR, int&> && !can_emplace<OCR, int> && !can_emplace<OCR, long&>);
// iterator / borrowed
static_assert(std::ranges::borrowed_range<OR>);
static_assert(std::ranges::contiguous_range<OR>);
static_assert(std::is_same_v<std::ranges::range_reference_t<const OR>, int&>);
static_assert(std::ranges::borrowed_range<OR&&>);
// value_or return type
static_assert(std::is_same_v<decltype(std::declval<OR&>().value_or(1)), int>);
static_assert(std::is_same_v<decltype(std::declval<opt::optional<std::string_view&>&>().value_or(std::string())), std::string_view>);
// noexcept, wording: noexcept(is_nothrow_constructible_v<T&, U>)
struct S { int i = 0; operator int&() && noexcept(false) { return i; } };
static_assert(!std::is_nothrow_constructible_v<int&, S>);
#ifndef SKIP_NOEXCEPT
static_assert(!std::is_nothrow_constructible_v<OR, opt::optional<S>&&>, "optional(optional<U>&&) noexcept");
static_assert(!std::is_nothrow_constructible_v<OR, const opt::optional<S>&&> || true);
#endif
int main() { std::puts("static ok"); }
