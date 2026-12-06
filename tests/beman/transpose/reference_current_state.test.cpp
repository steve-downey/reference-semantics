// tests/beman/transpose/reference_current_state.test.cpp             -*-C++-*-
// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception

// CURRENT STATE, NOT GOLDEN
// (docs/transpose/decisions.md#golden-vs-scheduled-assertions).
//
// What the library does today with a context that holds a reference, at the
// points docs/coordination/reference-semantics-plan.md intends to move. Each
// block names the question whose answer will change it. Editing this file is
// ordinary work for the stage that answers the question: flip the block to
// its post-ruling form first, watch it fail, then make it pass. One block
// waits on a pull from upstream instead of a ruling, and says so. When every
// block has been answered the file is deleted, and whatever is then permanent
// moves to the tests of the instance it describes.
//
// None of this was designed. The instances were written for contexts that own
// their values, and a reference instantiates them by accident: `std::optional`
// matches `std::optional<T&>` wherever the standard library has it, which
// libstdc++ 16 and libc++ 23 do at C++26. So the first half of the file is
// compiled only there. The second half, on the vendored beman types, is
// compiled everywhere.
//
// Everything is in unevaluated context; if the file compiles, it holds.

#include <beman/transpose.hpp>

#include <beman/expected/expected.hpp>
#include <beman/optional/optional.hpp>

#include <catch2/catch_test_macros.hpp>

#include <expected>
#include <optional>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

namespace bt = beman::transpose;

namespace {

namespace bo = beman::optional;
namespace be = beman::expected;

// Availability is a named concept, as in baseline_deduction.test.cpp: a bare
// requires-expression at block scope hard-errors where a concept yields false.

template <class T>
concept applicative_registered =
    !std::is_same_v<std::remove_const_t<decltype(bt::applicative<T>)>,
                    std::false_type>;

template <class T>
concept functor_registered =
    !std::is_same_v<std::remove_const_t<decltype(bt::functor<T>)>,
                    std::false_type>;

template <class T>
concept monad_registered =
    !std::is_same_v<std::remove_const_t<decltype(bt::monad<T>)>,
                    std::false_type>;

template <class T>
concept alternative_registered =
    !std::is_same_v<std::remove_const_t<decltype(bt::alternative<T>)>,
                    std::false_type>;

template <class CONTEXT, class FUNCTION, class... OPERANDS>
concept invokes = requires(FUNCTION function, OPERANDS &&...operands) {
    bt::applicative<CONTEXT>.invoke(function,
                                    std::forward<OPERANDS>(operands)...);
};

template <class CONTEXT, class FUNCTION, class OPERAND>
concept fmaps = requires(FUNCTION function, OPERAND &&operand) {
    bt::functor<CONTEXT>.fmap(function, std::forward<OPERAND>(operand));
};

template <class CONTEXT, class OPERAND, class FUNCTION>
concept binds = requires(OPERAND &&operand, FUNCTION function) {
    bt::monad<CONTEXT>.bind(std::forward<OPERAND>(operand), function);
};

template <class CONTEXT, class... OPERANDS>
concept alts = requires(OPERANDS &&...operands) {
    bt::alternative<CONTEXT>.alt(std::forward<OPERANDS>(operands)...);
};

template <class STRUCTURE>
concept transposes =
    requires(STRUCTURE &structure) { bt::transpose(structure); };

template <class FUNCTION, class STRUCTURE>
concept traverses = requires(FUNCTION function, STRUCTURE &structure) {
    bt::traverse(function, structure);
};

// Probe callables. Defined, and [[maybe_unused]], for the reasons
// baseline_deduction.test.cpp gives.

[[maybe_unused]] int target = 0;

[[maybe_unused]] auto by_value(const int &value) -> int { return value; }
[[maybe_unused]] auto needs_mutable(int &value) -> int { return value; }
[[maybe_unused]] auto returns_reference(const int &) -> int & { return target; }

using mutable_function = int (*)(int &);
using reference_function = int &(*)(const int &);

#if defined(__cpp_lib_optional) && __cpp_lib_optional >= 202506L

using optional_reference = std::optional<int &>;

// The owning instances are found for a reference, unconstrained.
static_assert(applicative_registered<optional_reference>);
static_assert(functor_registered<optional_reference>);
static_assert(monad_registered<optional_reference>);
static_assert(alternative_registered<optional_reference>);

// -- docs/transpose/decisions.md#reference-operand-constness ----------------
//
// One referent, three answers. `invoke` hands a callable a `const` lvalue
// for an lvalue operand and a mutable one for an rvalue operand. `fmap` and
// `bind` take the context by `const&` and spell the element `const T&`,
// which for `T = int&` collapses to `int&`: mutable for both.

static_assert(
    !invokes<optional_reference, mutable_function, optional_reference &>);
static_assert(
    invokes<optional_reference, mutable_function, optional_reference>);

static_assert(
    fmaps<optional_reference, mutable_function, optional_reference &>);
static_assert(
    fmaps<optional_reference, mutable_function, const optional_reference &>);
static_assert(binds<optional_reference, const optional_reference &,
                    std::optional<int> (*)(int &)>);

// -- docs/transpose/decisions.md#reference-result-wrapping ------------------
//
// A reference a callable returns is copied into an owning context. The member
// `transform` of the model keeps it.

static_assert(std::is_same_v<
              decltype(bt::applicative<optional_reference>.invoke(
                  returns_reference, std::declval<optional_reference &>())),
              std::optional<int>>);
static_assert(std::is_same_v<
              decltype(bt::applicative<std::optional<int>>.invoke(
                  returns_reference, std::declval<std::optional<int> &>())),
              std::optional<int>>);
static_assert(std::is_same_v<decltype(std::declval<std::optional<int> &>()
                                          .transform(returns_reference)),
                             std::optional<int &>>);

// -- docs/transpose/decisions.md#reference-context-pure ---------------------
//
// `pure` on the object over `optional<int&>` does not yield that context.
// `zero` on the same object does.

static_assert(std::is_same_v<decltype(bt::applicative<optional_reference>.pure(
                                 std::declval<int &>())),
                             std::optional<int>>);
static_assert(
    std::is_same_v<decltype(bt::applicative<optional_reference>.zero()),
                   std::optional<int &>>);

// -- docs/transpose/decisions.md#reference-element-reading ------------------
//
// The element is read from `value_type`, which for `optional<T&>` is `T`.

static_assert(std::is_same_v<bt::applicative_value_t<optional_reference>, int>);

// -- docs/transpose/decisions.md#reference-disjunction-join -----------------
//
// No disjunction of two reference contexts, nor of a reference context with
// a bare value last. The second was a hard error from inside `std::variant`
// until stage soft-failure of the plan made it a call that does not match;
// that it can be asked here at all is that stage's test.

static_assert(
    !alts<optional_reference, optional_reference &, optional_reference &>);
static_assert(!alts<optional_reference, optional_reference &, int &>);
static_assert(!alts<optional_reference, optional_reference &, int>);
static_assert(
    alts<std::optional<int>, std::optional<int> &, std::optional<int> &>);
static_assert(alts<std::optional<int>, std::optional<int> &, int &>);

// -- docs/transpose/decisions.md#reference-traversal-result -----------------
//
// A structure of reference contexts does not transpose, and a function into
// a reference context does not traverse.

static_assert(!transposes<std::vector<optional_reference>>);
static_assert(transposes<std::vector<std::optional<int>>>);
static_assert(
    !traverses<optional_reference (*)(const int &), std::vector<int>>);
static_assert(traverses<std::optional<int> (*)(const int &), std::vector<int>>);

#endif // optional<T&> in the standard library

// -- docs/transpose/decisions.md#reference-result-wrapping, continued --------
//
// Not a matter of which context: `eliminate` decays the join of its arms as
// well, where `std::visit` over the same arms returns the reference.

struct reference_arms {
    auto operator()(const int &) const -> int & { return target; }
    auto operator()(const double &) const -> int & { return target; }
};

static_assert(std::is_same_v<decltype(bt::eliminate(
                                 std::declval<std::variant<int, double> &>(),
                                 reference_arms{})),
                             int>);
static_assert(std::is_same_v<
              decltype(std::visit(reference_arms{},
                                  std::declval<std::variant<int, double> &>())),
              int &>);

// -- vendored difference: binding to what an owning wrapper holds -----------
//
// Not a question. `optional<T&>` binds to the value an lvalue `optional<T>`
// holds, by construction and by assignment, and refuses an rvalue one.
// `expected<T&, E>` refuses both. A difference between the two models is
// taken to be an accident until shown deliberate
// (docs/coordination/reference-semantics-plan.md#model-disagreement), so this
// waits on a pull, not a ruling. The pull that makes `expected` follow fails
// the block; it is then deleted, and the `expected` lines, turned round, join
// reference_model.test.cpp.

static_assert(
    std::is_constructible_v<bo::optional<int &>, bo::optional<int> &>);
static_assert(std::is_assignable_v<bo::optional<int &> &, bo::optional<int> &>);
static_assert(!std::is_constructible_v<bo::optional<int &>, bo::optional<int>>);

static_assert(!std::is_constructible_v<be::expected<int &, int>,
                                       be::expected<int, int> &>);
static_assert(!std::is_assignable_v<be::expected<int &, int> &,
                                    be::expected<int, int> &>);
static_assert(
    !std::is_constructible_v<be::expected<int &, int>, be::expected<int, int>>);

// -- docs/transpose/decisions.md#context-family-keying ----------------------
//
// The beman types have no instance of anything, owning or not, and
// `beman::expected::expected` is not a graded context.

static_assert(!applicative_registered<bo::optional<int>>);
static_assert(!functor_registered<bo::optional<int>>);
static_assert(!monad_registered<bo::optional<int>>);
static_assert(!alternative_registered<bo::optional<int>>);
static_assert(!applicative_registered<bo::optional<int &>>);

static_assert(!applicative_registered<be::expected<int, int>>);
static_assert(!monad_registered<be::expected<int, int>>);
static_assert(!applicative_registered<be::expected<int &, int>>);

static_assert(!bt::graded_context<be::expected<int, int>>);
static_assert(!transposes<std::vector<bo::optional<int>>>);

// Controls: the same shapes over the std types are registered, so the
// negatives above cannot pass vacuously.
static_assert(applicative_registered<std::optional<int>>);
static_assert(applicative_registered<std::expected<int, int>>);
static_assert(bt::graded_context<std::expected<int, int>>);
static_assert(
    invokes<std::optional<int>, int (*)(const int &), std::optional<int> &>);

} // namespace

TEST_CASE("the reference current-state assertions compile",
          "[reference_current_state]") {
    // The assertions above are the test; this gives the binary a case to
    // discover.
    SUCCEED();
}
