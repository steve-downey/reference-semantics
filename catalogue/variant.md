# `variant` over references

The questions a proposal to allow reference alternatives in `variant` has to answer, one section per question, with what the catalogue already settles and what it leaves to the author.
It expands [variant-lending](rules.md#variant-lending), which stays the catalogue's entry.

Most of it is settled already.
Every rule in the catalogue is stated per alternative, so a `variant` with *n* alternatives inherits it.
What is left is what `variant` has and `optional` and `expected` do not: injection by overload resolution, no conversion between `variant` types, and a valueless state.

The model document's [`variant`][md-variant] section is the starting point.
Where this file and that section differ, the difference is named in the question it concerns.

| Question | Status |
| --- | --- |
| [variant-declaration](#variant-declaration) | SETTLED, and proved for two alternatives |
| [variant-access](#variant-access) | SETTLED: nothing to specify |
| [same-alternative-assignment](#same-alternative-assignment) | SETTLED by a rule; the wording is not drafted |
| [injection-refusal](#injection-refusal) | OPEN in part |
| [lvalue-injection](#lvalue-injection) | OPEN |
| [variant-conversion](#variant-conversion) | SETTLED: by position |
| [valueless-state](#valueless-state) | follows from a RECORDED rule |
| [alternative-change-under-loan](#alternative-change-under-loan) | OPEN; no rule on types can settle it |
| [visit-result](#visit-result) | OPEN |
| [unit-alternative](#unit-alternative) | SETTLED by [lent-unit](rules.md#lent-unit) |
| [product-alternative](#product-alternative) | SETTLED: nothing to specify |

## variant-declaration

**Question.** When does a `variant` declare that it lends?

**Status.** SETTLED by [lending-declaration](rules.md#lending-declaration).

**Answer.** When every alternative is lent, and never otherwise.
`variant<A&, B&>` declares; `variant<A&, B>` cannot, because what its principal read yields outlives it in one state and not in the other.
Which alternative is lent in a given state is known to `visit`'s callable and to no type.

**Evidence.** `mixed_sum_cannot_declare` in [`Sum.lean`][lean-sum] proves it for two alternatives: on the same steps, apart from the tag, the read outlives the sum when it holds the lent alternative and is undefined when it holds the owned one.
The proof is for two alternatives; *n* is the same argument once per pair, and is not written.

## variant-access

**Question.** What do `get`, `get_if` and `visit` yield for a lent alternative?

**Status.** SETTLED: reference collapsing gives the answer, and no wording changes.

**Answer.** `get<I>(variant&&)` returns `variant_alternative_t<I, variant>&&`, which is `X&` when the alternative is `X&`.
An rvalue handle does not give, as [read-category](rules.md#read-category) asks.
The `const` overloads collapse the same way.
`get_if` returns `add_pointer_t<X&>`, which is `X*`, a pointer to the referent.
`visit` hands the visitor what `get` yields, so it is "ask the accessor" for a sum.
Equality and ordering compare the index and then the held values, which for a lent alternative are the referents, as [comparison-meaning](rules.md#comparison-meaning) asks.

**Sources.** The model document, [`variant`][md-variant], "What comes out by reference collapsing".

## same-alternative-assignment

**Question.** When both sides hold the same lent alternative, what does assignment do?

**Status.** SETTLED by [assignment-meaning](rules.md#assignment-meaning): it rebinds.
The wording is not drafted.

**The case.** `[variant.assign]` assigns the contained value when both sides hold the same alternative.
For a lent alternative that writes through the handle.
The same sentence governs `operator=(T&&)`, and `swap` swaps the contained values.
Each has to say that for a lent alternative the handle is replaced: assignment rebinds, and `swap` exchanges the pointers.
`emplace` destroys and constructs, so it rebinds already.

**Evidence.** The probe `variant-same-alternative` shows today's behaviour for owned alternatives: after `a = b` on two `variant<int, long>` holding `int`, `a`'s `int` is the same object with `b`'s value.
GCC 16.2.1 and Clang 23.1.7, 11 December 2026.

## injection-refusal

**Question.** How does the converting constructor refuse an argument that would bind a reference alternative to a temporary?

**Status.** OPEN in part.
The mechanism is known; the policy is not.

**What is known.** The converting constructor picks an alternative by overload resolution over the imaginary set `FUN`, one function per alternative.
[refusal-form](rules.md#refusal-form)'s deleted twin does not carry over.
A deleted candidate stays in the set: beside an owned alternative that is also viable, the call is ambiguous and the owned alternative is never chosen.
The candidate has to leave `FUN` instead.

**Evidence.** `steve-downey/expected` pull request 31, `docs/probes/variant-fun.cpp`, builds `FUN` with the reference candidate bound, deleted and absent.
Its assertions hold on GCC 16.2.1, GCC 17 trunk, Clang 23.1.7 and Clang 24 trunk, run 11 December 2026.
Where an owned alternative is also viable, bound and deleted are ambiguous, and absent selects the owned one.
Where none is, bound dangles, deleted refuses with its message, and absent refuses with no matching function.

**Sources differ.** The model document's [`variant`][md-variant] section still says the deleted twin goes in `FUN`.
Pull request 31 corrects it and is not merged.

**What is open.**

1. Whether an owned alternative should take what cannot be lent.
   With the candidate absent, `variant<const long&, long>` from an `int` holds a `long`.
   That is the "worse candidate wins" that [refusal-form](rules.md#refusal-form) refuses for `optional` and `expected`.
   For `variant` it may be what the user meant, since the owned alternative is there to take values.
2. How the diagnostic is given when no alternative is left.
   A separate deleted constructor, constrained on "no alternative is viable, and a reference alternative failed only because it would bind a temporary", gives a message; without one the error is "no matching constructor".
3. Whether D4280 should say that its deleted-twin mechanism is for types with a fixed position per alternative.

## lvalue-injection

**Question.** What does `variant<T&, T>` do with an lvalue `T`?

**Status.** OPEN.

**The case.** `FUN` has `F(T&)` and `F(T)`, and an lvalue `T` is ambiguous between them.
An rvalue selects the owned alternative.
So `variant<T&, T>` cannot be built implicitly from an lvalue, and needs `in_place_type` or `in_place_index`.
`expected<T&, E>` beside an `E` constructible from `T` does not have the problem, because its bias decides which side a bare argument goes to and `unexpected` marks the other.

**What would settle it.** Either the ambiguity stands, and a proposal says that `in_place_index` is how to say which, or a rule prefers one side.
Preferring the lent alternative for an lvalue is the reading the table gives, since an lvalue owner lends.
It is also a rule `FUN` does not have for any other pair of alternatives, and a silent change of which alternative is held when a type gains an alternative.
The catalogue recommends that the ambiguity stand.

## variant-conversion

**Question.** Is the lend from an lvalue `variant<A, B>` to `variant<A&, B&>` by position or by type?

**Status.** SETTLED, 12 December 2026: by position.
The ruling is in [variant-lending](rules.md#variant-lending), under "Matching alternatives".
Injection by type, into a reordered or wider `variant`, is not a lend.

**Decided by.** Steve Downey, 12 December 2026.

**The case.** `variant` has no constructor from another `variant` today.
The lend would be its first.
By position, it is [operation-table](rules.md#operation-table) applied once per alternative: alternative *i* of the source is lent to alternative *i* of the result, and the index is kept.
By type, each held value is injected again through `FUN`, with the ambiguity of [lvalue-injection](#lvalue-injection) and no meaning for duplicate alternatives.

**Why position.** It is total: it is defined for every source state, duplicates included.
It keeps the index, so `visit` on the result calls the same branch the source would have.
It is how `optional` and `expected` already lend: `expected<T, E>&` to `expected<T&, E&>` takes value to value and error to error.
A conversion by type is a separate feature, which a `variant` of owned alternatives would want as much as one of references.

**Check, when built.** The by-position constructor exists for each category of the source, with the refusal of [refusal-form](rules.md#refusal-form) for the rvalue categories: here the position is fixed, so the deleted twin does carry over.

## valueless-state

**Question.** Can a `variant` with lent alternatives be valueless, and what is the lend of a valueless `variant`?

**Status.** Follows from [nothrow-pointer-operations](rules.md#nothrow-pointer-operations), which is RECORDED: it rests on the rules document alone.

**Answer.** A `variant` becomes valueless when constructing the new alternative throws during a change of alternative.
Storing a lent alternative is storing a pointer, which does not throw.
So a `variant` whose alternatives are all lent is never valueless, and a `variant` that is valueless got there through an owned alternative.
The lend of a valueless `variant` by [variant-conversion](#variant-conversion) is valueless: no alternative is held, so none is lent.

**Open beside it.** Whether `valueless_by_exception` should then be `false` by construction for an all-lent `variant`, so that `visit` need not check, is a quality-of-implementation question.

## alternative-change-under-loan

**Question.** What happens to a loan from a `variant`'s owned alternative when the alternative changes?

**Status.** OPEN.
No rule on types can settle it.

**The case.** `auto& r = get<1>(v); v = x;` destroys alternative 1 when `x` selects alternative 0, and `r` dangles.
That is a lend [temporary-refusal](rules.md#temporary-refusal) accepts, since `v` is an lvalue.
`optional` and `expected` have the same hazard in `reset`, `emplace` and assignment.
`variant` has more ways to reach it: any assignment that selects another alternative.
It is the subject of [loan-term](rules.md#loan-term), and of the Lean model's ledger, which can state it and does not yet model `variant`.

## visit-result

**Question.** May `visit` return a reference that the visitor took from the `variant`?

**Status.** OPEN.

**The case.** `visit` returns what the visitor returns.
A visitor that returns a reference into an rvalue `variant`'s owned alternative dangles today, with owned alternatives only.
That is the hazard [reference-result-wrapping](rules.md#reference-result-wrapping) refuses for member `transform` on an rvalue owner that does not lend.
`visit` is not a member and wraps nothing, so the ruling does not reach it as written.
By [callable-warrant](rules.md#callable-warrant), the reference lasts as long as the shortest-lived argument, which is the expiring `variant`.

**Evidence.** The probe `visit-reference`: a visitor returning `const std::string&` from a prvalue `variant<std::string>`.
Both compilers report stack-use-after-scope under AddressSanitizer, 11 December 2026.

**What would settle it.** Whether a `variant<T&>` proposal changes `visit`, which would change it for owned alternatives too, or records the hazard as existing and not made worse.
Reference alternatives do not make it worse: on a lent alternative the visitor's reference is to the referent, which outlives the `variant`.

## unit-alternative

**Question.** What is the lent form of `monostate`?

**Status.** SETTLED, 12 December 2026, by [lent-unit](rules.md#lent-unit): the lent form of `monostate` is `monostate`, and a unit alternative counts as lent.
So `variant<monostate, A&>` declares that it lends, as [variant-lending](rules.md#variant-lending) records.

**Decided by.** Steve Downey, 12 December 2026.

**The case.** By [variant-conversion](#variant-conversion), `variant<monostate, A>` lends as `variant<?, A&>`.
The model says the lent form of unit is unit, so `?` is `monostate`, held by value.
That makes `variant<monostate, A&>` all-lent in every sense but the declaration's: its `monostate` alternative is owned, and owns nothing.
Whether [lending-declaration](rules.md#lending-declaration) counts an owned unit as lent is the same question as [lent-unit](rules.md#lent-unit).

## product-alternative

**Question.** What is `variant<tuple<int&, long&>>`?

**Status.** SETTLED: nothing to specify.

**Answer.** Its alternative is an owned `tuple`, as far as the `variant` knows.
Assignment assigns the `tuple`, and the `tuple` writes through.
The `variant` is not a handle on that alternative; the `tuple` is.
`std::execution`'s completion signatures build this type, and `into_variant` and `sync_wait` decay every element, which owns everything.

**Sources.** The model document, [`variant`][md-variant] and [Sums and products][md-sums].

## Log

- 2026-12-11. Written from [variant-lending](rules.md#variant-lending), the model document's [`variant`][md-variant] section and `steve-downey/expected` pull request 31.
  Probes `variant-same-alternative` and `visit-reference` added; pull request 31's probe run on four compilers.
- 2026-12-21. Landed on `main`.
  [variant-conversion](#variant-conversion) and [unit-alternative](#unit-alternative) graduated to the rulings of 12 December, which were made after this file was written and recorded in [`rules.md`](rules.md).

[md-variant]: ../expected/docs/own-lend-give.md#variant
[md-sums]: ../expected/docs/own-lend-give.md#sums-and-products
[lean-sum]: ../overload/Overload/Lending/Sum.lean
