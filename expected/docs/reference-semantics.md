# Reference semantics: the rules a rebindable reference wrapper follows

**Status:** first written 3 December 2026, as stage `rules` of [`docs/plan/reference-parity.md`](plan/reference-parity.md).
Revised the same day for stage `borrow`, once the plan's [borrow-error](plan/reference-parity.md#borrow-error), [injection-payload](plan/reference-parity.md#injection-payload) and [thrown-error](plan/reference-parity.md#thrown-error) were decided.
No rule waits on a decision now.
**What this is:** the text a type is checked against.
The reasons are in [`docs/own-lend-give.md`](own-lend-give.md), the model the rules are read off.
This document gives each rule's statement, its place in the model, where `optional<T&>` has it, where `expected` has it, whether it holds today, and the tests that pin it.
**Checked at:** the head of `reference-parity-borrow`, GCC 13.3 at C++23.
Each "holds" and "missing" below is a check in `tests/beman/expected/expected_reference_rules.test.cpp`, one test case per rule, with what is missing in the cases tagged `[pending]`.
R4 and the part of R10 that rests on it are checked at length in `tests/beman/expected/expected_borrow.test.cpp`.
**Not checked:** the `optional` section names are those of P2988's wording, `[optional.optional.ref]` and its subclauses.
They were not read against the working draft's source.

## Vocabulary

A wrapper is a sum of *alternatives*.
An alternative is *owned*, an object type `X` that the wrapper holds; or *lent*, a reference type `X&`, held as a pointer to an `X` that something else owns; or *unit*.
A wrapper is a *handle* on a side whose alternative is lent and an *owner* on a side whose alternative is owned.
`expected<T&, E>` is both.
Every rule is stated per alternative.

The alternatives of `expected<T, E&>` are `T` and `E&`.
`unexpected<G>` is not an alternative.
It is the argument of the injection on the error side (R10).
That reading is the plan's decision `alternatives`, proposed and not yet confirmed.

Between a source alternative and a target alternative there are three operations: *Own* copies, *Give* moves from an owner that is an rvalue, *Lend* binds.

## Summary

| Rule | Holds in `expected` today |
| --- | --- |
| [R1](#r1-it-is-a-handle) It is a handle | yes |
| [R2](#r2-access-is-shallow-in-const-and-in-value-category) Access is shallow | yes |
| [R3](#r3-no-referent-is-a-temporary) No referent is a temporary | yes |
| [R4](#r4-a-lent-alternative-may-borrow) A lent alternative may borrow | yes |
| [R5](#r5-only-an-owner-gives) Only an owner gives | yes |
| [R6](#r6-what-only-stores-a-pointer-cannot-throw) What only stores a pointer cannot throw | yes, but for construction from `unexpect` |
| [R7](#r7-everything-not-about-reference-ness-is-the-owning-templates) The rest is the owning template's | yes |
| [R8](#r8-the-referent-is-a-non-array-object-type) The referent is a non-array object type | yes, a stated departure |
| [R9](#r9-what-leaves-by-exception-is-owned) What leaves by exception is owned | yes, at the cost of a slice |
| [R10](#r10-an-injection-forwards-its-payload) An injection forwards its payload | yes |

## R1. It is a handle

**Statement.** The state of a lent alternative is a pointer, possibly absent.
Copy, move, assignment and `swap` act on the pointer.
Assignment rebinds and never assigns through.

**In the model.** A lent alternative is a pointer.
This is a rule of sums.
A product of references, `tuple<T&...>`, assigns through, and is right to: see the model's "Sums and products".

**`optional<T&>`.** `[optional.ref.assign]`, `[optional.ref.swap]`.
P2988.

**`expected`.** `[expected.ref.assign]`, `[expected.ref.swap]`, and the reference-`E` paths of `[expected.object.assign]` and `[expected.void.assign]`.
D4280 "Rebind on assignment".

**Today.** Holds on both sides and in all four specializations.
`expected<int&, int>` is trivially copyable.

**Tests.** `expected_ref.test.cpp`: "rebind does NOT assign through reference", "copy assignment value-value rebinds", "swap value-value rebinds pointers".
`expected_ref_e.test.cpp`: "rebind does NOT assign through error reference", "swap error-error rebinds pointers".
`expected_void_ref_e.test.cpp`: "rebind does NOT assign through error reference".

## R2. Access is shallow in `const` and in value category

**Statement.** What a handle yields is `X&`, whatever the cv-qualification and value category of the handle.
`const` on the handle is `X* const`.
An rvalue handle does not make the referent an rvalue.

**In the model.** The accessor of a lent alternative yields `X&` in every column of the accessor table.

**`optional<T&>`.** `[optional.ref.observe]`: `operator*() const` returns `T&`, one overload.

**`expected`.** `[expected.ref.obs]` for `operator*`, `operator->` and `value()`.
The `error()` overloads of every specialization with a reference `E`.
D4280 "Shallow `const`".

**Today.** Holds.
`*e` on a `const expected<int&, int>&` and on an rvalue is `int&`.
`error()` on a `const expected<int, int&>&` and on an rvalue, and on an rvalue `expected<void, int&>`, is `int&`.

**Tests.** `expected_ref.test.cpp`: "const expected<T&, E> still returns T* / T& (shallow const)", "rvalue value() returns T&".
`expected_ref_e.test.cpp`: "shallow const allows mutation of error referent".

## R3. No referent is a temporary

**Statement.** An owner that is an rvalue can give and cannot lend.
A binding whose source would be a temporary is refused, decided on types with `reference_constructs_from_temporary_v`.
For a source wrapper the type tested is the source alternative's template argument, qualified as the wrapper is, with an rvalue written as a prvalue: `U&`, `const U&`, `U`, `const U`.
It is not the type the accessor yields, which for an owner that is an rvalue is `U&&`, an xvalue the trait does not count as a temporary.
The refusal is a deleted overload, not a missing one, so that a worse candidate cannot win.

**In the model.** The "refused" cell: source owned, wrapper an rvalue, target lent.

**`optional<T&>`.** `[optional.ref.ctor]`: every binding constructor has a deleted twin, and the `&&` and `const&&` forms test `<T&, U>` and `<T&, const U>`.

**`expected`.** `[expected.ref.cons]`, and in the reference-`E` specializations the `unexpect` constructors, the converting constructors and the constructors and assignments from `unexpected<G>`.
D4280 "Dangling constructors are deleted".

**Today.** Holds.
`expected<const int&, int>` is not constructible from an `int` rvalue and is from an lvalue.
`expected<int, const int&>` is not constructible from `(unexpect, int)`.
The test is on types, so a handle-like owned type passes: `expected<int&, int>` from `reference_wrapper<int>`.

**Monadic operations.** The refusal does not reach what a monadic operation returns.
On an rvalue, `and_then`, `or_else`, `transform` and `transform_error` hand the callable an element that expires with the `expected`.
The callable may return a reference, a view such as `string_view`, or an `expected<U&, G>`, and the operation accepts it, as `std::expected` does.
Value category is not lifetime.
A reference the callable returns need not be into its argument, and the result type does not say which it is: `transform([&](const Key& k) -> auto& { return table.at(k); })` on an rvalue is sound, and a test on types would refuse it with the call that dangles.
So the obligation is stated and not enforced, and it is the caller's.
A result that refers into the callable's argument is used before the `expected` is destroyed: within the full-expression, or for the whole loop when the call is the initializer of a range-based `for`.
It is not kept in a variable.
To keep it, name the `expected` and call the operation on the lvalue, or have the callable return by value.

**Fallbacks.** `value_or` and `error_or` convert their fallback to the result type, and a conversion is a place where the source of a binding is known.
They refuse a result that lends made from a temporary of class type that does not, as a `string_view` made from a `std::string`.
A type declares that it lends by `ranges::enable_borrowed_range`, or by being `optional<U&>`, `expected<U&, G>` or `unexpected<G&>`.
`optional<U&>` is named because not every standard library declares it a borrowed range.
A pointer lends too, but a pointer result is not refused: it is left to convention.
These are *Mandates*, not deleted overloads, since the result type is known only from the fallback.
They hold in every specialization, the primary template included, so they reach calls that `std::expected` accepts: `value_or` on an `expected<string_view, E>` with a `std::string` temporary is ill-formed here, and compiles and dangles there.

**It is a choice.** `string_view` and `function_ref` lend from a temporary on purpose, because as a parameter type that loan is sound.
R3 protects the variable and the return value at the parameter's expense.
See the model's "Instances already in the library" and its open point "A loan to a parameter".

**Tests.** `expected_ref_temporary_fail.test.cpp`, `expected_ref_e_temporary_error_fail.test.cpp`, `expected_ref_both_temporary_val_fail.test.cpp`, `expected_ref_both_temporary_err_fail.test.cpp`, `expected_void_ref_e_temporary_fail.test.cpp`.
`expected_review_corrections.test.cpp`: "dangling detection is type-based: prvalue and xvalue are both rejected".
For a source wrapper, the six `..._rvalue_owner_fail.test.cpp`, two of them for a `const` rvalue, and `expected_ref_return_local_owner_fail.test.cpp`: returning a local owner as a handle selects the deleted constructor.
For the fallbacks, `expected_value_or_fallback_temporary_fail.test.cpp` and `expected_error_or_fallback_temporary_fail.test.cpp` in the primary template, and `expected_ref_value_or_temporary_alternative_fail.test.cpp` and `expected_ref_error_or_temporary_alternative_fail.test.cpp` in `expected<T&, E>`.
`expected_rvalue_result.test.cpp` holds what the monadic operations accept on an rvalue, and the uses of it that are well defined.
`expected_reference_rules.test.cpp` holds the same calls on an lvalue and on a lent side.

## R4. A lent alternative may borrow

**Statement.** A lent alternative binds to the matching alternative of a source wrapper when that alternative is owned and the wrapper is an lvalue, and when that alternative is itself lent, in any category.
One rule states both: bind to what the ref-qualified accessor yields from `std::forward<Src>(rhs)`, unless R3 refuses it.
One overload per value category of the source, each with a deleted twin.

**In the model.** The Lend column.
As a law, a reference to a sum gives a sum of references: `(A + B)& -> A& + B&`.

**`optional<T&>`.** `[optional.ref.ctor]`: the constructors from `optional<U>&`, `const optional<U>&`, `optional<U>&&` and `const optional<U>&&`, for any `U`, a reference included.

**`expected`.** The four converting constructors from `expected<U, G>` in `[expected.ref.cons]`, for any `U` and `G`, and the same four in `expected<T, E&>` and `expected<void, E&>`.
Each has a deleted twin.
A side of the target that is owned is initialized from what the accessor yields, so beside a lent value an owned error is copied from an lvalue source.
There is no converting assignment: `h = owner` converts and then move-assigns, and rebinds.

**Today.** Holds, on both sides, for a source that is an owner, a handle, or one of each.

| Target | Source | Today |
| --- | --- | --- |
| `expected<const int&, int>` | `expected<int&, int>`, all four categories | binds |
| `expected<int, const int&>` | `expected<int, int&>&` and `&&` | binds |
| `expected<void, const int&>` | `expected<void, int&>&&` | binds |
| `expected<int&, int>` | `expected<int, int>&` | binds |
| `expected<const int&, int>` | `const expected<int, int>&` | binds |
| `expected<int, int&>` | `expected<int, int>&` | binds |
| `expected<void, int&>` | `expected<void, int>&` | binds, as `optional<int&>` does |
| `expected<int&, int&>` | `expected<int, int>&` | binds, whichever it holds |
| `expected<const int&, const int&>` | `expected<int&, int>&` | binds: a handle and an owner |
| `expected<int&, std::string>` | `expected<int, std::string>&` | binds the value, or copies the error |
| any of the above with an owned side | the same source as an rvalue | deleted (R3) |

**What it costs.** Where one side of the target is owned, the conversion copies that side when the source holds it.
It is then not the pointer copy the `optional<T&>` conversion always is, and it is not viable for a move-only type on that side.
With both sides lent nothing is copied.

**Decided.** The plan's [borrow-error](plan/reference-parity.md#borrow-error): the error side lends from an owner, as the value side does.

**Tests.** `expected_borrow.test.cpp`, which also holds the conversion matrix: every target against every source in each value category, compared with the rule asked of each side on its own.
`expected_ref.test.cpp`: "construct from derived expected<U&, G>", "move-construct from expected<U&, G>&&".
`expected_review_corrections.test.cpp`: "copying a reference expected from a const rvalue of its own type rebinds".

## R5. Only an owner gives

**Statement.** Converting a handle to an owner copies the referent, even from an rvalue handle.
The idiom that guarantees it is move the wrapper, then access: `*std::move(r)`, `std::move(r).error()`.
Never access, then move.

**In the model.** The row "lent, wrapper in any category": Own, never Give.

**`optional<T&>`.** P2988 and its follow-up issues.

**`expected`.** Every conversion from a reference specialization to an owning one, the rvalue observers, and the monadic operations.
D4280 "An rvalue `expected` must not let its referent be stolen".
Review guide, Decision 11.

**Today.** Holds.

**Tests.** `expected_review_corrections.test.cpp`: "converting from an rvalue reference expected does not steal the referent", "rvalue error_or does not steal a referenced error", "rvalue value() does not steal a referenced error into the exception", "rvalue or_else and transform_error pass a referenced error as an lvalue", and, for the other direction, "converting from an rvalue value expected still moves".

## R6. What only stores a pointer cannot throw

**Statement.** Every operation whose effect on a lent alternative is storing or copying a pointer is `noexcept`, conditioned only on the bind, `is_nothrow_constructible_v<T&, U>`.
Where the same operation also constructs or assigns an owned alternative it is conditionally `noexcept` on exactly those operations.

**In the model.** Lend stores a pointer.
Own and Give cost what `X` costs.

**`optional<T&>`.** `noexcept` on construction, copy assignment, `emplace` and `swap`.
Assignment from a `U` is non-throwing because it is conversion followed by copy assignment.

**`expected`.** `[expected.ref.cons]`, `[expected.ref.assign]`, and the reference-`E` paths of the other three.

**Today.**

| Operation | Today |
| --- | --- |
| `expected<int&, int>` from `int&` | `noexcept` |
| `emplace` on `expected<int&, int>` | `noexcept` |
| copy assignment of `expected<int&, int>` | `noexcept` |
| `expected<int&, int> = int&` | `noexcept` |
| `expected<const int&, int>` from `expected<int&, int>`, copy and move | `noexcept` when the error's copy or move is |
| the same conversions on the error side, and in `expected<void, E&>` | `noexcept` when the owned side is |
| `expected<T, E&> = unexpected<E&>`, all three specializations | `noexcept` |
| copy and move assignment of `expected<T, const E&>` | `noexcept` when the owned side is |
| `expected<const int&, const int&> = expected<int&, int&>&` | `noexcept` |
| `expected<int, int&>(unexpect, int&)` | **not** `noexcept` |

One row is left, and it is not in the plan's list.
The constructor from `unexpect` is the error side's counterpart of construction from a value, which is `noexcept`.
Its declaration is the one the working draft has for an owned error, so the specification would show in `[expected.object.cons]`.

Copy and move assignment used to ask whether `E` is nothrow assignable.
A reference to const is not assignable at all, so `expected<T, const E&>` was not `noexcept` where `expected<T, E&>` was.
The review of 2026-09-02 kept that.
It is reversed: the specification is `is_reference_v<E> || (...)`, as the constraint beside it already was.

**Tests.** `expected_reference_rules.test.cpp`, tags `[R6]` for what holds and `[R6][pending]` for the row that does not.
`expected_review_corrections.test.cpp` holds the reversal.

## R7. Everything not about reference-ness is the owning template's

**Statement.** Equality, the monadic signatures, `swap`'s constraints and the observers' *Mandates* are the primary template's, with the reference rules applied and nothing added or dropped.
The one observer this does not cover is `value()`, whose *Mandates* fall on the referent type (R9).

**In the model.** Whatever is not in the table of operations is the sum's.

**`expected`.** `[expected.ref.eq]`, `[expected.ref.monadic]`, `[expected.ref.swap]`.

**Today.** Holds.
The equality operators are constrained as `[expected.object.eq]` and `[expected.void.eq]` constrain them.

**Tests.** `expected_eq_constraints.test.cpp`.
`expected_ref_constraints.test.cpp`.

## R8. The referent is a non-array object type

**Statement.** `T` in `expected<T&, E>` and `E` in `expected<T, E&>` are non-array object types.
`expected` only.

**A stated departure.** `optional<T&>` admits arrays and functions (LWG4304).
`expected` does not.
A comparison of the two types will find this difference, and it is meant.
D4280 "A referent is a non-array object type".

**Today.** Holds.

**Tests.** `expected_ref_both_t_array_fail.test.cpp`, `expected_ref_both_e_array_fail.test.cpp`, `expected_ref_e_array_fail.test.cpp`, `expected_ref_e_e_array_fail.test.cpp`, `expected_ref_e_t_array_fail.test.cpp`.

## R9. What leaves by exception is owned

**Statement.** `value()` on a lent error throws a copy of the referent, in a `bad_expected_access<remove_cvref_t<E>>`, never a handle.
`expected` only.

**In the model.** The exit by exception is an Own.
An exception's handler can run after the lender is gone.

**`optional<T&>`.** No precedent.
`bad_optional_access` carries nothing.

**`expected`.** `value()` in every specialization with a reference `E`.
`[expected.bad]`.

**Today.** The code does this.
What it costs:

- the referent has to be copy constructible for `value()` to be used;
- a referent that is a polymorphic base is sliced;
- `bad_expected_access<E&>` is never thrown, and is ill-formed.

**Decided.** The plan's [thrown-error](plan/reference-parity.md#thrown-error): the slice is accepted.
The exit is an Own, and an Own of a base is a slice everywhere else in the language.
It keeps one catch clause for an owned and a lent `E`.

**Tests.** `expected_ref_e.test.cpp`: "value() throws on error".
`expected_review_corrections.test.cpp`: "rvalue value() does not steal a referenced error into the exception".
The slice and the *Mandates* have none.

## R10. An injection forwards its payload

**Statement.** `unexpected<G>` is the argument of the error side's injection.
A lent error binds to what `std::forward<Src>(u).error()` yields, by R3 and R4 as for any other source.
`expected` only.

**In the model.** "The bias and the injection".

**`optional<T&>`.** No precedent.
Its only injection is implicit.

**`expected`.** The constructors and assignments from `unexpected<G>` in the three specializations with a reference `E`.

**Today.** Holds.
Each of the four value categories of the `unexpected` has a constructor and an assignment, and each is deleted when `E` cannot bind to what that category yields.

| Source, for `expected<int, int&>` | Today |
| --- | --- |
| `unexpected<int&>`, any category | binds |
| `unexpected<int>&` | binds to the error inside the `unexpected` |
| `const unexpected<int>&` | deleted; binds for `expected<int, const int&>` |
| `unexpected<int>&&` | deleted |
| `unexpected<reference_wrapper<int>>&&` | binds, as `(unexpect, std::ref(i))` does |

The lvalue case has little use, since nobody keeps an `unexpected`.
It is there so that the injection follows the rule every other source follows.

**Decided.** The plan's [injection-payload](plan/reference-parity.md#injection-payload): R3's test, with no stricter rule for the injection.

**Tests.** `expected_borrow.test.cpp`: "an lvalue unexpected that owns its error lends it", "assignment from an lvalue unexpected rebinds to its error".
The refusals: `expected_ref_e_construct_from_rvalue_unexpected_fail.test.cpp`, `expected_ref_both_construct_from_rvalue_unexpected_fail.test.cpp`, `expected_void_ref_e_construct_from_rvalue_unexpected_fail.test.cpp`, and the three `..._assign_rvalue_unexpected_fail.test.cpp`.

## What is derived, and not a rule

- **Assignment from another wrapper is conversion, then copy or move assignment.** `optional<T&>` declares no converting assignment, and `expected` adds none for R4.
  A separate converting assignment is a second place to get R3 and R6 wrong.
- **The error side has a precedent.** `expected<void, E&>` is `1 + E&`, which is `optional<E&>` with the bias the other way round.
- **A handle's `==` compares referents and its assignment rebinds.** Two handles that compare equal need not refer to the same object.

## Checking another type against this

For a type with a lent alternative, in order:

1. Which alternatives are owned, lent and unit.
   Write the sum.
2. R1: does assignment rebind.
   If the type is a product, it should not, and this document does not apply to its assignment.
3. R2: what the accessor yields from each of the four categories.
4. R3 and R4 together: the table of source kind and category against target kind, one cell at a time, with the deleted twins.
5. R5: every conversion from a handle to an owner, from an rvalue.
6. R6: `noexcept` on every operation that only stores a pointer.
7. Whatever the type has that a sum does not: for `expected`, the bias, the injection and the exit by exception (R9, R10).
   For `variant`, injection by overload resolution and the valueless state.
8. Each difference from `optional<T&>` is a violation to fix, or a departure to state as R8 is stated.
