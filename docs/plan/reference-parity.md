# Plan: reference-parity

**Branch:** `reference-parity`, from `specgen-0.58` at `0711692` ([#126](https://github.com/bemanproject/expected/pull/126)); rebase onto `main` once #126 merges.
The rvalue-access work in #126 (`std::move(unex).error()`, the "must not let its referent be stolen" section) is half of what this plan writes down, so this plan builds on it rather than racing it.
**Now:** a stack of pull requests on [steve-downey/expected#14](https://github.com/steve-downey/expected/pull/14), one per stage.
See [Order and pull requests](#order-and-pull-requests).
**Addresses:** [#128](https://github.com/bemanproject/expected/issues/128).
**Compared against:** beman.optional `a3cfc75`, the `optional<T&>` in `include/beman/optional/optional.hpp`.
**Read first:** [`docs/own-lend-give.md`](../own-lend-give.md), the model the rules here are read off; D4280 sections "Rebind on assignment", "Dangling constructors are deleted", "An rvalue `expected` must not let its referent be stolen"; `docs/human-design-review-guide.md` Decisions 2–5; `~/src/steve-downey/proposals/main/optional_ref_retro.org`, "Reification Principles".

---

## Goal

Three things, each the reason for the one before.

1. Close the nine differences #128 found between `expected<T&, E>` and `optional<T&>`, and the conformance gap in `operator==` it turned up.
2. Write down the rules a rebindable reference wrapper follows, so that the next type (`variant<T&>`, `views::single`) is checked against a text, not against whichever of `optional` and `expected` was finished last.
3. Say what the rules are rules of.
   [`docs/own-lend-give.md`](../own-lend-give.md) reads a wrapper as a sum of alternatives, each owned or lent, with three operations between them: own, lend, give.
   The rules follow from that, and so does the error side, which no comparison with `optional` reaches.

`optional<T&>` is the first type in the standard with rebindable reference value semantics and `expected<T&, E>` is the second.
Two instances are enough to see which properties are the pattern and which are accidents of one type.
Every difference #128 found is a place where one of the two followed a rule the other did not know it had.
Today those rules live in the P2988 wording, in D4280's decision sections, in the review guide, and in the retro talk outline.
None of them says *why the overload set is the shape it is*, so a missing overload set (group 1) or a missing `noexcept` (group 2) is not visibly a violation of anything.

`expected` is also not `optional` with an error attached.
It is biased toward its value, its error enters through an injection type, and its error can leave by exception.
Each of those is a place where a rule taken from `optional<T&>` has no precedent to rest on.
The model is there to cover them.

## Where things stand

The issue's repro, compiled with GCC 16 at C++26 against `0711692`: all seven `expected` assertions marked `// fails` still fail.
Every `optional` assertion holds.

| Group | What | Kind |
| --- | --- | --- |
| 1 | `expected<T&, E>` does not borrow from an lvalue `expected<U, G>` | missing overload set |
| 2 | Rebinding assignment and converting construction are not `noexcept` | missing specification |
| 3 | `operator==` is unconstrained | conformance: the working draft already constrains it |

What the code has, relevant to each:

- **Group 1.** `expected<T&, E>` converts only from `expected<U&, G>` (`expected.hpp`, `[expected.ref.cons]`, four overloads: value-`E` and reference-`E`, copy and move).
  `optional<T&>` has eight converting constructors from `optional<U>`: one per value category of the source (`&`, `const&`, `&&`, `const&&`), each propagating that category to the contained `U` when it binds `T&`, each paired with a deleted twin when `reference_constructs_from_temporary_v` holds.
  `U` may itself be a reference, so the same eight serve an owning source and a reference one.
  It has **no** converting assignment.
  `o = src` converts and then copy-assigns, which is why its assignments come out `noexcept` for free.
- **Group 2.** `expected<T&, E>::operator=(U&&)` has no exception specification.
  The converting constructors from `expected<U&, G>` have none either, so assigning from a different reference `expected` (convert, then move-assign) is potentially-throwing.
  The reference-`E` `operator=(const unexpected<G>&)` / `(unexpected<G>&&)` in all three specializations that admit a reference `E` have none.
  Construction from a `U` and `emplace` already have the right `noexcept`.
- **Group 3.** The four specializations' `operator==` overloads carry only the `requires` clause on the declaration.
  The working draft (`papers/expected-base.tex`, `[expected.object.eq]`, `[expected.void.eq]`) makes "`*x == *y` / `*x == v` / `x.error() == e.error()` is well-formed and convertible to `bool`" a *Constraints* element.
  The docblocks already say so.
  `[expected.un.eq]` is *Mandates* and is right as it is.

Found when the plan was reviewed against the model, 2 December 2026.
Each is observed at `860e981`; the observations are in the model document's [Evidence](../own-lend-give.md#evidence).

- **Group 1 is wider than #128 measured.** The lend is missing on the error side too, and for a source that is a handle on one side and an owner on the other.
  `expected<const int&, const int&>` is not constructible from an lvalue `expected<int&, int>`.
  `expected<void, int&>` is not constructible from an lvalue `expected<void, int>`, where `optional<int&>` is from an lvalue `optional<int>`.
- **The exit by exception is unwritten.** `value()` on a reference error throws `bad_expected_access<remove_cvref_t<E>>` holding a copy of the referent.
  The code is right and no rule says so.
  A polymorphic referent is sliced.
  An abstract or move-only referent makes `value()` ill-formed.
  `bad_expected_access<E&>` instantiates and cannot be constructed.
- **The injection is held to a stricter rule than everything else.** Construction from `unexpected<G>` requires `G` to be a reference.
  The value side, and the `unexpect` constructor on the error side, use `reference_constructs_from_temporary_v`.
- **D4280's own example does not compile.** "An error you do not own" returns `std::unexpected(d.report(s))` into an `expected<Node&, Diagnostic&>`.
  The deduction guide decays, so that is an rvalue `unexpected<Diagnostic>`, and the constructor it selects is deleted.
- **The two sides are stored differently.** The value side is `T* val`.
  The error side is `unexpected<E> unex`, where the working draft has `E unex`.

Two things found on the way that this plan does not fix in place:

- beman.optional: `optional<T&>(optional<U>&&)` and `(const optional<U>&&)` are declared `noexcept(noexcept(std::is_nothrow_constructible_v<...>))`, which is always `noexcept(true)`.
  Harmless for a reference bind, but wrong as written.
  File upstream ([upstream](#upstream)).
- `unexpected<E&>` has no conversion from `unexpected<G&>` (`unexpected<const int&>` from `unexpected<int&>` hits the "no viable conversion" catch-all).
  The primary `unexpected<E>` has no converting constructor either, so this matches the draft's shape.
  Recorded, not changed.

---

## The rules

This is the draft of the written basis: stage [rules](#rules) turns it into `docs/reference-semantics.md`, and D4280 cites it.
The vocabulary is the model's.
A wrapper is a sum of *alternatives*.
An alternative is *owned* (an object type `X`, held by the wrapper) or *lent* (a reference type `X&`, held as a pointer to an `X` something else owns).
A wrapper is a *handle* on a side whose alternative is lent, and an *owner* on a side whose alternative is owned.
`expected<T&, E>` is both.
Every rule is per alternative.
Each says what it is, where `optional<T&>` has it (the precedent), and where `expected` has it.

**R1.
It is a handle.**
The state of a lent alternative is a (possibly absent) pointer.
Copy, move, assignment and `swap` act on the pointer.
Assignment rebinds and never assigns through.
*optional:* P2988.
*expected:* D4280 "Rebind on assignment".
Holds.

**R2.
Access is shallow in `const` and in value category.**
What a handle yields is `X&` whatever the cv-qualification and value category of the handle: `const` on the handle is `X* const`, and an rvalue handle does not make the referent an rvalue.
*optional:* `operator*() const -> T&`, one overload.
*expected:* D4280 "Shallow `const`", "Monadic operations are uniform".
Holds.

**R3.
No referent is a temporary.**
An owner that is an rvalue can give and cannot lend.
Any binding whose source would be a temporary is refused, decided on types with `reference_constructs_from_temporary_v`.
A prvalue and an xvalue source deduce the same type, so both are refused.
For a source wrapper the type tested is the source alternative's template argument, qualified as the wrapper is and with an rvalue written as a prvalue: `U&`, `const U&`, `U`, `const U`.
It is not the type the accessor yields, which for an owner that is an rvalue is `U&&`, an xvalue the trait does not count as a temporary.
The refusal is a deleted overload, not a missing one, so a worse candidate cannot win.
*optional:* every binding constructor has a deleted twin.
*expected:* D4280 "Dangling constructors are deleted".
Holds for the overloads that exist.
The injection is refused on a stricter test than this one ([injection-payload](#injection-payload)).

**R4.
A lent alternative may borrow.**
It binds to the matching alternative of a source wrapper when that alternative is owned and the wrapper is an lvalue, and when that alternative is itself lent, in any category.
The right to lend passes on, because what is lent on is the owner's object.
One rule states both: bind to what the ref-qualified accessor yields from `std::forward<Src>(rhs)`, unless R3 refuses it.
One overload per value category of the source, each with a deleted twin.
*optional:* the eight `optional(optional<U>...)` constructors, for any `U`.
*expected:* **missing**: group 1, on the value side, on the error side, and for mixed sources.
The error side is where `expected` has to decide something `optional` never did ([borrow-error](#borrow-error)).

**R5.
Only an owner gives.**
Converting a handle to an owner copies the referent, even from an rvalue handle.
The rule that guarantees it is move-the-wrapper-then-access, `*std::move(r)` / `std::move(unex).error()`, and never access-then-move.
*optional:* P2988 and the follow-up issues.
*expected:* D4280 "An rvalue `expected` must not let its referent be stolen", #126.
Holds after #126.

**R6.
What only stores a pointer cannot throw.**
Every operation whose effect on a lent alternative is storing or copying a pointer is `noexcept`, conditioned only on the bind (`is_nothrow_constructible_v<T&, U>`).
Where the same operation also constructs or assigns an owned alternative it is conditionally `noexcept` on exactly those operations.
*optional:* `noexcept` on construction, copy assignment, `emplace`, `swap`; assignment from `U` is noexcept because it is conversion plus copy assignment.
*expected:* holds for construction and `emplace`.
**Missing** for the assignments and converting constructors: group 2.

**R7.
Everything not about reference-ness is the owning template's.**
Equality, the monadic signatures, `swap`'s constraints and the observers' *Mandates* are the primary template's, with the reference rules applied, and nothing added or dropped.
The one observer this does not cover is `value()`, whose *Mandates* fall on the referent type (R9).
*expected:* group 3 is a violation that is in the primary template too.
That is why it went unnoticed.

**R8.
The referent is a non-array object type** (`expected` only).
This is a deliberate departure from `optional<T&>`, which admits arrays and functions (LWG4304).
D4280 "A referent is a non-array object type".
This is one of the places the two are meant to differ, and the rules document has to say so, or the next comparison will report it again.

**R9.
What leaves by exception is owned** (`expected` only).
`value()` on a lent error throws a copy of the referent, in a `bad_expected_access<remove_cvref_t<E>>`, never a handle.
An exception's handler can run after the lender is gone.
*optional:* no precedent; `bad_optional_access` carries nothing.
*expected:* the code does this.
The rule, and what it costs, are unwritten ([thrown-error](#thrown-error)).

**R10.
An injection forwards its payload** (`expected` only).
`unexpected<G>` is not an alternative and not a wrapper.
It is the argument of the right injection, and the alternatives of `expected<T, E&>` are `T` and `E&`.
A lent error binds to what `std::forward<Src>(u).error()` yields, by R3 and R4 as for any other source.
*optional:* no precedent; its only injection is implicit.
*expected:* holds for a reference `G`.
Stricter than R3 for an owned `G` ([injection-payload](#injection-payload)).

Two more come out of the rules and are worth stating, because a reader will ask:

- *The error side has a precedent.*
  `expected<void, E&>` is `1 + E&`, which is `optional<E&>` with the bias the other way round.
  The comparison #128 made on the value side can be run there on the error side.
- *Assignment is derived, not declared.*
  Where conversion plus copy/move assignment gives the right result (`optional`'s choice), a separate converting assignment is a second place to get R3 and R6 wrong.
  `expected` keeps `operator=(U&&)` and the `unexpected` assignments because the draft has them.
  It adds no assignment for R4 ([stage borrow](#borrow)).

---

## Decisions

### alternatives

**Question.** What are the alternatives of an `expected` with a reference error: `E&`, or `unexpected<E&>`?
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** `E&`.
On the outside `expected<T&, E&>` is `T& + E&`.
`unexpected` exists to distinguish construction.
It is an injection, and R10 says how it behaves.
`unexpected<E&>` came into D4280 to simplify the template expansion, which is a fact about [error-storage](#error-storage) and not a reason for the public type.
Its public reason is that it is the only way to inject a lent error in a return statement without naming the `expected` type.

**Log.**

- 2026-12-02. Steve's reading, recorded as PROPOSED.
- 2026-12-03. Confirmed.

### borrow-error

**Question.** When an `expected` with a reference error is constructed from an lvalue `expected<U, G>` whose `G` is an object type, does `E&` bind to the source's error?
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** (a).
The error side borrows from an lvalue owner, as the value side does, and an rvalue owner is refused.
Chosen with [injection-payload](#injection-payload) (b) and [thrown-error](#thrown-error) (a) as the coherent set.
**Options.**

- *(a) Borrow (R4 on both sides).*
  `E&` binds to `rhs.error()` when the source is an lvalue.
  It is refused (deleted) when the source is an rvalue.
- *(b) Value side only.*
  R4 for `T&`.
  A reference `E` still requires a reference `G`, as today.
  `expected<int&, int&>` then borrows from an lvalue `expected<int, int&>` but not from an lvalue `expected<int, int>`, and the rules document has to say why the error side is stricter.

**Why.** The recommendation was (a), on three grounds the first draft of this plan did not have.

- It is the canonical map.
  A reference to a sum gives a sum of references, `(T + E)& -> T& + E&`.
  Stopping at the value side is that map followed by a copy.
- It is the only full lend.
  Without it, borrowing from an owning `expected` copies the error whenever there is one, and does not exist for a move-only `E` ([error-on-borrow](#error-on-borrow)).
- It has the `optional` precedent the first draft thought was missing: `expected<void, E&>` against `optional<E&>`.

A fourth, from outside: Rust's `Result::as_ref` is `&Result<T, E> -> Result<&T, &E>`.
Where the lend is a library function it lends both sides.

The cost is a larger overload set in every template that admits a reference `E`, and a review-guide edit.
This question was first asked together with the one about `unexpected<G>` sources.
That part is now [injection-payload](#injection-payload).

**Log.**

- 2026-12-03. Decided (a).
  Built in stage [borrow](#borrow).

### sub-lend

**Question.** Does a handle lend?
May a lent alternative bind to the referent of another handle, and does the handle's value category matter?
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** Yes, in any category, and no.
The loan is the owner's, so a handle passes it on and an rvalue handle is as good a source as an lvalue one.
`optional<T&>` does this with one overload set over `optional<U>` for any `U`.
`expected` specifies R4 the same way: one set over `expected<U, G>` for any `U` and `G`, with the existing conversions from `expected<U&, G>` as its lent-source cases.
A source that is a handle on one side and an owner on the other needs nothing more.

**Log.**

- 2026-12-03. Confirmed: a handle lends in any value category.

### error-on-borrow

**Question.** When `expected<T&, E>` (object `E`) borrows from an lvalue `expected<U, G>` that holds an error, what happens to the error?
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** `E` is direct-non-list-initialized from `std::forward<Src>(rhs).error()`: a copy from an lvalue source.
This is what #128 calls the obvious reading, and it is what the existing `expected<U&, G>` conversion does.
In the model it is not a separate choice: it is the lend followed by an Own on the error side.
Two costs go with it and D4280 should state both.
The conversion copies an `E` when the source holds one, so it is not the pointer copy the `optional<T&>` conversion always is.
And it is not viable from an lvalue for a move-only `E`.

**Log.**

- 2026-12-03. Confirmed: the error is copied.

### rvalue-owning-source

**Question.** `expected<const int&, E>` from `expected<int, G>&&` that holds an *error*: the value side would dangle, but there is no value.
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** Deleted, decided on types (R3).
The state is a run-time property and the overload set is not.
This is the same as `optional<const int&>` from `optional<int>&&`, which is deleted whether or not it is engaged.

**Log.**

- 2026-12-03. Confirmed.
  Steve: a difference in behaviour that depends on the run-time state is what decided rebind for `optional<T&>`, with JeanHeyd Meneide's survey calling it a bug farm.
  Checked against P1683R0 the same day: it calls assign-through "harmful to programmers due to its change-of-behavior depending purely on a runtime property (engaged vs. unengaged)" and "bug-prone".
  "Bug farm" is not its wording.
  The same reason rules out a source that is accepted or refused by what it holds.

### injection-payload

**Question.** When may `E&` bind to the payload of an `unexpected<G>`?
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** (b).
R3's test, as everywhere else.
Review-guide Decision 4 is rewritten to say so.
**Options.**

- *(a) Only when `G` is a reference.*
  Today's rule, review-guide Decision 4.
- *(b) R3, as everywhere else.*
  Bind to what `std::forward<Src>(u).error()` yields, refused by R3's test on `G` qualified as the `unexpected` is.
  An lvalue `unexpected<G>` with an owned `G` lends.
  An rvalue one is refused, unless `G` is itself handle-like, as `reference_wrapper<E>` is.

**Why.** The recommendation was (b) if [borrow-error](#borrow-error) is (a).
R10 is then R3 and R4 with nothing added, and the error side's two constructors agree: before this, `(unexpect, std::ref(i))` was accepted and `unexpected(std::ref(i))` was deleted.
Had (a) been kept, it would have been a stated departure, as R8 is, with its reason: an `unexpected` is nearly always a temporary, and the trait cannot see a `G` whose conversion returns a reference into itself.
Either way the lvalue case has little use, since nobody keeps an `unexpected`.

**Log.**

- 2026-12-03. Decided (b).
  Built in stage [borrow](#borrow), for the constructors and for the assignments.

### thrown-error

**Question.** What does `value()` throw when the error is lent?
**Status.** DECIDED, 3 December 2026.
The slicing part is (a).
**Decided by.** Steve.
**Decision.** What the code does: a `bad_expected_access<remove_cvref_t<E>>` holding a copy of the referent (R9).
`value()`'s *Mandates* are on the referent type.
`bad_expected_access<E&>` is not a valid specialization; `[expected.bad]` says so and the class asserts it.
**The slicing part.** A referent that is a polymorphic base is sliced.

- *(a) Accept and document.*
  The exit is an Own, and an Own of a base is a slice everywhere else in the language.
- *(b) A lent error is not carried.*
  `value()` throws an exception with no error in it, as `bad_optional_access` carries nothing.
  No copy, no *Mandates* on the referent, no slice.
  The handler loses the error, and the catch clause differs between an owned and a lent `E`.
- *(c) Mandate a non-polymorphic referent.*
  Refuses `value()` for an error hierarchy held by reference to its base, which is a natural use of a reference `E`.

**Why.** (a) keeps one catch clause for an owned and a lent `E`.
D4280 has to be plain about the cost: its motivating case is an error too large to copy, and `value()` copies it.

**Log.**

- 2026-12-03. The slicing part decided: (a).
  Nothing in the code changes.
  The rules document says so under R9, and D4280 gets its section in stage [wording](#wording).
- 2026-12-03. The rest confirmed: the thrown type, the *Mandates* on the referent, and `bad_expected_access<E&>` ill-formed.
  D4280 is to note that what `bad_expected_access<E>` asks of an object `E` is the working draft's question (LWG 3688 and the rest), and that for a reference error it falls on the referent unchanged.

### error-storage

**Question.** Is the stored error an `unexpected<E>`, or something private?
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** A private, exposition-only holder: an `E` for an object type, a pointer for a reference, with one ref-qualified accessor that is deep for the first and shallow for the second.
`unexpected<E&>` stays public as the injection.
The wording then reads as a sum of `T&` and `E&`, the value side and the error side are stored the same way, and the diff against the working draft's `E unex` gets smaller.
Nothing observable changes, so this is a refactor ([holder](#holder)) and not part of any behaviour change.
The holder has to keep the accessor contract R5 rests on.

**Log.**

- 2026-12-03. Confirmed.
  Built in stage [holder](#holder).

### noexcept-scope

**Question.** Which declarations get the `noexcept` R6 asks for?
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** In the code: every reference-binding operation in the reference specializations and the reference-`E` paths of the primary and void templates.
In the paper's wording: the same declarations, all of which D4280 introduces.
The value-`E` overloads that are the working draft's own (`operator=(const unexpected<G>&)` with an object `E`, and so on) keep the draft's declaration.
Strengthening those is a separate question about `std::expected`, not about references.

**Log.**

- 2026-12-03. Confirmed, with a condition: D4280 says outright that the exception specifications of the working draft's existing declarations are not changed, because strengthening them needs its own analysis and motivation.
  Added to the paper as "No change to existing exception specifications".

### eq-constraints

**Question.** Group 3: wording or code?
**Status.** DECIDED, 3 December 2026.
**Decided by.** Steve.
**Decision.** Code only for the primary and void templates.
The draft already says it.
`[expected.ref.eq]` has to say it too, since D4280 writes that section.
Copy the primary template's *Constraints* elements there.
Separate pull request, ahead of the rest: it is conformance, it does not depend on any decision above, and it should not wait on one.

**Log.**

- 2026-12-03. Confirmed as built.

---

## Stages

Each stage is one commit or a short series, and leaves the tests passing.

### Stage 1: <a id="eq"></a>eq

Constrain every `operator==` in `expected<T, E>`, `expected<void, E>` and `expected<T&, E>` as the draft does.
Spell the constraint as a `requires`-expression on the declaration.
The docblocks keep their *Constraints* text, which specgen already renders.

- Watch for recursive constraint satisfaction.
  `expected<expected<int,int>, int> == expected<expected<int,int>, int>`, and comparison with a type convertible to `expected`, both have to stay well-formed. libstdc++ 16's `<expected>` is the comparison point.
  Add those as tests before constraining.
- Tests: the #128 group 3 assertions, each specialization, both directions (`x == v` and `v == x`, the rewritten candidate), `!=`.
- Own pull request.

Done, 3 December 2026, as `2d06117` on the branch `ccr-2a666569-5tbcud`, from `main` at `f1905e2`.
Not yet a pull request.
Three things it found.

- The docblocks did not say *Constraints*.
  They said *Mandates*, so this stage changes them, and the generated wording under `papers/wording` changes with them.
  It was not regenerated: specgen was not on the machine.
- The recursion is real, and in the comparison with a value.
  With `const expected&` as the first parameter, checking `*x == val` for a `T2` that has `expected` as an associated class finds the same operator again through the conversion from `T`, and the satisfaction depends on itself.
  Catch2's expression wrapper is such a `T2`, so every `CHECK(e == v)` stopped compiling.
  The first parameter is now deduced and constrained to be the class.
  The item declaration then differs from the draft's, which [wording](#wording) has to deal with.
- A type that converts to `expected` now compares with one, through the reversed `expected`-with-`expected` candidate.
  Before, the unconstrained value comparison was the better match and failed in its body.

Built and run with GCC 13.3 at C++23, 1259 tests.
Clang 18 does not compile the header at `f1905e2`, before this change, so it was not run there. libstdc++ 16 was not at hand for the comparison.

### Stage 2: <a id="rules"></a>rules

Settle [alternatives](#alternatives), then write `docs/reference-semantics.md` from [The rules](#the-rules) and [`docs/own-lend-give.md`](../own-lend-give.md): each rule with its statement, its place in the model, the `optional<T&>` precedent (by draft section), the `expected` realization (by section and overload), and the tests that pin it.
The model document says why; the rules document is what a type is checked against.
Update review-guide Decision 4 to whatever [borrow-error](#borrow-error) and [injection-payload](#injection-payload) decide.
The rules document is what the rest of the stages are checked against, and it is where the [probe](#probe) results are recorded.

### Stage 3: <a id="probe"></a>probe

Check in the property comparison #128 was produced with, as a compile-only test (`expected_optional_parity.test.cpp`, static assertions, linked to beman.optional only if it is already a test dependency; otherwise as a standalone check under `tests/`).
It grows with each stage: a property goes in when the stage that makes it hold lands.
Extend it to what #128 did not compare:

- `and_then`, `or_else`, `transform_error` on `expected<T&, E>` against `optional<T&>::and_then` / `or_else` where there is a counterpart;
- `swap`: constraints and effects, not only `noexcept`;
- `expected<void, E&>` against `optional<E&>`, the error side's own precedent;
- the error side of `expected<T, E&>` against the value side of `expected<T&, E>`, cell by cell of the model's table;
- sources that are a handle on one side and an owner on the other;
- a handle as a source in every value category;
- an owner that is an rvalue as a source, `&&` and `const&&`, on both sides: refused, and for a `const` target refused by a deleted overload, since the `const&` constructor would otherwise take it;
- the type `value()` throws for a reference `E`, and its *Mandates*;
- the spellings that inject a lent error in a return statement;
- what the monadic operations do with the alternative they do not touch.

Start from the model document's [Evidence](../own-lend-give.md#evidence), which was compiled by hand.
Each difference the probe finds either becomes a rule violation fixed here, or an R8-style stated departure, or a new issue.
The probe is also the oracle for the [holder](#holder) refactor.

Done, 3 December 2026, as `tests/beman/expected/expected_reference_rules.test.cpp`: one test case per rule, and a case tagged `[pending]` for each rule `expected` does not yet meet, holding the rule's properties negated.
A stage that makes a property hold moves its check to the rule's own case.
Three things differ from what this stage planned.

- It is not named `expected_optional_parity`, and it does not compile the `optional<T&>` column. beman.optional is not a test dependency.
  That column stays in the model document's evidence.
- It follows the suite's convention of run-time `CHECK`s on type properties, not static assertions.
- It does not cover `and_then`, `or_else` and `swap`'s constraints against `optional`, for the same reason.

### Stage 4: <a id="noexcept"></a>noexcept

R6.
`expected<T&, E>::operator=(U&&)`: `noexcept(is_nothrow_constructible_v<T&, U>)`.
Destroying a held `E` is `noexcept` already.
The converting constructors from `expected<U&, G>`: the bind, conjoined with `is_nothrow_constructible_v<E, const G&>` (copy) or `<E, G>` (move) on the object-`E` path, and the bind alone on the reference-`E` path.
Reference-`E` `operator=(unexpected<G>...)`: `noexcept` in all three specializations.
Tests: the #128 group 2 assertions, plus the `unexpected<int&>` assignment it mentions, plus `false` where `E`'s copy can throw.

Done on `reference-parity-noexcept`.
Copy and move assignment were not in the list above and are done too: the specification asked whether `E` is assignable, which a reference to const is not, and now reads `is_reference_v<E> || (...)`.
The review of 2026-09-02 had kept the old specification; that is reversed, and its test with it.
One thing R6 covers is left alone: construction of a lent error from `unexpect` is the working draft's own declaration.
It is `[R6][pending]` in the probe.

### Stage 5: <a id="holder"></a>holder

[error-storage](#error-storage).
Replace `unexpected<E> unex_` in the three templates with the private holder, and the exposition-only member in the wording with it.
No behaviour changes: every test, positive and negative, and the probe pass unchanged, and the public surface of `unexpected` is untouched.
Own pull request, after #126 merges, since #126 is what establishes `std::move(unex).error()` across the wording.

This stage is not required for #128.
It is placed before [borrow](#borrow) so that the new *Effects* paragraphs are written once.
If time presses it moves after [wording](#wording), at the cost of rewriting those paragraphs.

Done on `reference-parity-holder`.
`detail::error_holder<E>` is an `E` for an object type and a pointer for a reference, with the accessor `unexpected` had.
The three templates store it where they stored `unexpected<E>`; nothing else in them changed, and every test and the probe pass as they were.
The holder carries the two *Mandates* that came with instantiating `unexpected<E>`: no cv-qualified `E`, no specialization of `unexpected`.

In the generated wording the holder is an exposition-only class template with a subclause of its own, `[expected.holder]`, placed before `[expected.expected]`; specgen wants an exposition-only class specified like any other.
The draft would more likely state it in prose inside `[expected.object.general]`.
That is a choice for [wording](#wording).
The hand-marked wording, `papers/expected-new.tex`, and D4280's prose still say `unexpected<E>`; they change in [wording](#wording) too.

Two *Effects* said `unex = unexpected<E>(e.error())` where the code assigns the error.
They now say `unex.error() = e.error()`, which is what the working draft's `unex = e.error()` becomes with a holder.

### Stage 6: <a id="borrow"></a>borrow

R4, per alternative.
Each `expected` template gets converting constructors from `expected<U, G>&`, `const&`, `&&` and `const&&`, for `U` and `G` each an object type or a reference.
On each side, a lent target binds to what the accessor yields from the forwarded source, `*std::forward<Src>(rhs)` or `std::forward<Src>(rhs).error()`, and an owned target is direct-non-list-initialized from it ([error-on-borrow](#error-on-borrow)).
Each constructor has a deleted twin when R3's test holds on either side ([rvalue-owning-source](#rvalue-owning-source)).
For the four source categories that is `reference_constructs_from_temporary_v<T&, U&>`, `<T&, const U&>`, `<T&, U>` and `<T&, const U>`, and the same with `E&` and `G`.
The rvalue forms name `U`, not `U&&`, as `optional<T&>` does.
Each constructor is `explicit` exactly when either side's conversion is not implicit.
Constrain them away from the type itself, and from the cases the working draft's own converting constructors already cover, which keep the draft's declarations.

The four existing constructors from `expected<U&, G>` are the lent-source cases of this set ([sub-lend](#sub-lend)).
Whether the code keeps them as separate overloads is an implementation choice.
The wording is one set, written as `optional` writes its four.

No converting assignment.
`W<int&> = W<int>&` then works by conversion and move assignment, and is `noexcept` by stage 4.

How much of the set is built depends on [borrow-error](#borrow-error).
With (b), only the value side lends, and a reference `E` still requires a reference `G`.
With (a), the error side lends as well: the primary template's `expected<T, E&>` and `expected<void, E&>` get the constructors from an `expected` with an object `G`.
Then, by [injection-payload](#injection-payload), `const unexpected<G>&` and `unexpected<G>&` may become borrowing constructors for a reference `E`, with the rvalue forms staying deleted.
That last one changes two deleted-function tests per specialization from "always rejected" to "rejected when an rvalue".
Rename them so the name says which.

Tests, each for every specialization that admits the case: address identity (the handle refers to the source's contents); the error copied or bound per the decision; the source unchanged; a later assignment rebinds and does not write through to the source; a handle source in every value category; a source that is a handle on one side and an owner on the other; `expected<void, E&>` from `expected<void, G>&` beside `optional<E&>` from `optional<G>&`; a move-only `E`, where the half lend is not viable and the full lend is; the rvalue-source deletions, for `&&` and `const&&` and on both sides, as xfail-compile tests with the MSVC alternative in their `EXPECT` (#126's lesson); the two static assertions that tell R3's test from the wrong one, `reference_constructs_from_temporary_v<const int&, int>` `true` and `<const int&, int&&>` `false`; the 400-case conversion matrix #126 ran, rerun with the new sources.

**As built, 3 December 2026.** [borrow-error](#borrow-error) is (a) and [injection-payload](#injection-payload) is (b), so the whole set is built.

- Four converting constructors and four deleted twins in each of `expected<T&, E>`, `expected<T, E&>` and `expected<void, E&>`.
  In `expected<T&, E>` they replace the four from `expected<U&, G>`; in the other two they replace the two that asked for a reference `G`.
  The working draft's two, for an owned `T` and an owned `E`, are untouched.
- Each is constrained away from the type itself.
  `expected<T&, E>` is also constrained away from a `T` that is the source type, as `optional<T&>` is: that target binds to the source and does not look inside it.
  `expected<T, E&>` takes the draft's `converts-from-any-cvref` exclusion for its owned `T`, which the two it replaces did not have.
- Four constructors and four assignments from `unexpected<G>` for a reference `E` in all three, each with a deleted twin.
  The twin is deleted whenever `E` cannot bind, not only when it would dangle, which keeps the diagnostic the old catch-all gave.
- The six deleted-function tests for `unexpected` are renamed `..._rvalue_unexpected_fail`.
- The matrix is `expected_borrow.test.cpp`, "the conversion matrix agrees with the rule": 25 targets, 9 sources, 4 categories, and `expected<void, E>` beside it.
  It compares the library with the rule asked of each side on its own, so it is checked by every build.
- One test the list above did not have: `expected_ref_return_local_owner_fail.test.cpp`.
  `return local;` for a local owner and a handle return type selects the deleted `&&` constructor.
  Without the twin it would bind and return a dangling reference.
- The docblocks are written here, not left to [wording](#wording), because specgen refuses an undocumented declaration.
  `make wording-check` passes.
- Found by the test for `explicit`, and not caused by this stage: MSVC loses the `explicit` specifier of a constructor template defined outside its class, so every conditionally explicit constructor of `expected` is implicit there, the working draft's own included.
  It is [#23](https://github.com/steve-downey/expected/issues/23).
  The checks MSVC fails are guarded for it in `expected_borrow.test.cpp`, beside a miniature that shows the cause without `expected`.
  The fix goes to `main` on its own, after the two feature branches have landed, because it touches the constructors these stages touch.
  It is an in-class definition guarded for MSVC: the preprocessor hides it from specgen, which goes on reading the out-of-class definition and its docblock.
  Steve, 3 December 2026.

### Stage 7: <a id="wording"></a>wording

Docblocks for the new and changed declarations, then `make wording`, `make wording-check`.
Mark the same in `papers/expected-new.tex`.
`[expected.ref.cons]` gains the borrowing constructors, written as `optional` writes its four.
`[expected.ref.eq]` gains the *Constraints*.
`[expected.bad]` says a reference is not a valid argument.

D4280:

- A section, "A reference `expected` may borrow from an lvalue owning one", that states R4 and cites the rules document.
  It says what the half lend costs.
- "Dangling constructors are deleted" gets one sentence on why an rvalue owning source is refused whatever its state.
- A section on the exit by exception: what `value()` throws for a reference error, that it copies, and what that asks of the referent (R9, [thrown-error](#thrown-error)).
- "`unexpected<E&>`, and the reference-only rule" is rewritten around [alternatives](#alternatives): `unexpected<E&>` is the injection for a lent error.
  The sentence that `unexpected` "has to be able to hold one" to construct such an `expected` goes; `(unexpect, lvalue)` already does that.
- The example in "An error you do not own" is corrected to `std::unexpected<Diagnostic&>(d.report(s))`, with a sentence on why `std::unexpected(x)` copies.

Log the decisions above in `docs/plan/specgen-catchup.md` only where they touch generation.
Otherwise they live here.

**As built, 3 December 2026.**

- The docblocks were written in [borrow](#borrow).
  What this stage adds to the headers is `[expected.bad]`: `bad_expected_access` asserts that `E` is not a reference, with `bad_expected_access_ref_fail.test.cpp`, and a note says what `value()` throws for a reference error.
- `papers/expected-new.tex` now stores the error in the exposition-only `error-holder<E>`, in a subclause of its own, `[expected.holder]`, as the generated wording has it.
  The paper states the holder in prose.
  The generated wording gives its synopsis.
- In the primary template and in `expected<void, E>` the draft's converting constructors, its `unexpected` constructors and its `unexpected` assignments gain "`E` is not an lvalue reference type".
  The overloads for a reference `E` are added beside them, four to a set.
- `[expected.ref.cons]` has the four converting constructors from `expected<U, G>`.
  `[expected.ref.eq]` has the three operators with their *Constraints*.
- D4280 has the sections listed above.
  "The held `unexpected<E>` is exposition-only" is rewritten for the holder, and says why the holder is not `unexpected<E>`.
- The paper's examples were compiled against the library.
  The paper itself was not built here: this environment has no LaTeX.

### Stage 8: <a id="upstream"></a>upstream

- File the beman.optional `noexcept(noexcept(...))` bug.
- If the probe found `optional` on the wrong side of a rule, file that too.
  The rules bind both types.
- Close #128 with a summary that points to the rules document.

## Order and pull requests

| PR | Stages | Waits on |
| --- | --- | --- |
| A | [eq](#eq) | nothing; can go now, on `main` |
| B | [rules](#rules), [probe](#probe), [noexcept](#noexcept) | #126 merged; [alternatives](#alternatives) confirmed |
| H | [holder](#holder) | B |
| C | [borrow](#borrow), [wording](#wording) | H; the two OPEN decisions |

As built, 3 December 2026, there is one pull request per stage, and the stages land in two feature branches, by merge commit, as the author's landing rules have it.
A feature branch closes with a merge commit into `main`.

| Pull request branch | Holds | Lands in |
| --- | --- | --- |
| `ccr-2a666569-5tbcud` | [eq](#eq), and the specgen pin | `main` |
| `reference-parity-rules` | this plan, the model, and [rules](#rules) | `reference-rules` |
| `reference-parity-probe` | [probe](#probe) | `reference-rules` |
| `reference-parity-noexcept` | [noexcept](#noexcept) | `reference-rules` |
| `reference-parity-holder` | [holder](#holder) | `reference-borrow` |
| `reference-parity-borrow` | [borrow](#borrow) | `reference-borrow` |
| `reference-parity-wording` | [wording](#wording) | `reference-borrow` |

`reference-rules` starts from `main` with [eq](#eq) and #126 merged beneath it, on the branch `reference-parity-base`, so that the stages do not wait on either.
It can close once both are on `main`.
Its three pull requests are stacked, each on the one before, and retarget to the feature branch as the one below lands.

`reference-borrow` starts where `reference-rules` will end.
It holds [holder](#holder), then [borrow](#borrow) and [wording](#wording), and does not close before [wording](#wording): until then the generated wording and the paper disagree about how the error is stored.

As of 4 December 2026 every stage but [upstream](#upstream) has landed in its feature branch, [eq](#eq) and the specgen pin are on `main`, and `main` is merged into both feature branches.
What remains is the two closing merges, `reference-rules` first.

[borrow-error](#borrow-error) and [injection-payload](#injection-payload) were the two OPEN decisions.
Both are decided.
[upstream](#upstream) runs whenever the finding is in hand.
H and C swap if the paper is needed before the refactor.
The [Lean check](#lean-check) is outside this table and blocks nothing in it.

Three constraints give that order.
The model decision comes before the rules document and before [borrow-error](#borrow-error), because both are stated in its terms.
The probe comes before the holder refactor, because it is what shows the refactor changed nothing.
The refactor comes before the borrow wording only to avoid writing that wording twice.

## Lean check

Separate work, in [steve-downey/overload](https://github.com/steve-downey/overload).
It does not block any stage here.
The C++ probe is this plan's oracle.
The Lean model is a second opinion on the operations: whether the overload sets the rules call for select what the model's table says, by the Standard's rules and not by two compilers' agreement.

Looked at on 2 December 2026: `main` at `0ab9bef`, phases 0 to 15 closed, and the object model of phase 16 on the branch `claude/cpp-object-model-lean-gec6xk`.

What it can already say.

- Own and Give for an owner of class type: which special member an lvalue, an rvalue and a `const` rvalue of the class select (`Overload/Special.lean`, the `resolveCtor_` and `resolveAssign_` lemmas under `decisions.md#value-nature`).
- R1 as a theorem.
  A class holding a pointer keeps value nature (`pointer_member_keeps_value_nature`), and one holding a reference does not (`value_nature_iff`).
  That is rebind against assign-through.
- Implicit conversion sequences with user-defined conversions and their ranking, `explicit`, and `is_constructible` and `is_convertible` as judgements of a program (`Overload/Ranking.lean`, `Overload/Traits.lean`).

What it lacks for this, by its own decision log and open areas.
This is the work on conversions.

- Constructor templates.
  Every lend constructor is one.
  They are out of the fragment by `decisions.md#user-defined-conversions`.
- Conversion functions that return a reference, out by the same decision.
  They are what makes `reference_wrapper` a handle.
- `reference_constructs_from_temporary`, and the binding of a reference to a temporary that it tests.
  Deleted twins rest on it.
- Conditional `explicit`.
  A search of the model finds none.
- Partial specializations of class templates (`template-definitions`).
  `optional<T&>` and `expected<T&, E>` are partial specializations.
  A reference wrapper can be modelled as a template of its own until then.
- The type and value category of `*std::forward<Src>(rhs)` (`expression-fragment`).
  Declared return types of ref-qualified members may be enough for the accessor table.
- Deduction guides (`deduction-guides`), recorded there as needed by nothing.
  The decay of `unexpected(x)` is the first thing that needs them.

What to ask it, once it can be asked.

1. For each cell of the model's table and each value category of the source, the overload set selects the one intended constructor, and no call is ambiguous.
2. A deleted twin is selected, making the program ill-formed, and never loses to a worse viable candidate.
   That is R3's reason for a deleted overload over a missing one.
3. Adding the lend set does not change what the existing sets select: copy and move of the same type, construction from `U`, construction from `unexpected<G>`.
4. `const` on a handle drops out by reference collapsing, as in `optional<T&>`.
5. The model's `is_constructible` answers agree with the probe's, through the differential run that repository already has.
6. The condition on each deleted twin is true for every cell the table refuses.
   The first statement of that condition in this plan was false for an owner that is an rvalue (see [Review findings](#review-findings)), and two compilers agreeing on the trait did not show it.

The term of a loan is not a question about selection.
It is about lifetime, and the object model on the phase 16 branch is where it could be stated.

The deliverable is a plan in that repository, with results cited from the model document here.
Nothing has been written there yet.

## Out of scope

- Admitting array and function referents (R8, D4280).
- A converting constructor for `unexpected<E&>` from `unexpected<G&>`.
- `noexcept` strengthening of the working draft's own value-`E` overloads.
- Removing or replacing `unexpected` as the injection.
  The bias that makes it necessary is `std::expected`'s.
- What `bad_expected_access<E>` asks of an object `E` (LWG 3688 and the rest).
  R9 records that it falls on the referent; it does not try to fix it.
- A standalone paper on the rules.
  The rules document is written so it can become one (with the retro talk's "Reification Principles" as the seed) when `variant<T&>` or `views::single` is next.
  The model document now reads `variant`, the products, `views::all` and the other handles against the model, which is the third instance on paper.
  Nothing of it is built, and the paper is still not this plan's work.

## Review findings

Found reading this plan and the model document at `59c6675`, 2 December
2026. The first is acted on.
      The second is not.

### The deletion test does not see an xvalue

The model's "One mechanism" section, and [borrow](#borrow) here, refuse a lent target when `reference_constructs_from_temporary_v` holds for the type the accessor yields.
For an owner that is an rvalue, `*std::move(rhs)` yields `U&&`, an xvalue.
Binding `const U&` to an xvalue does not materialize a temporary, so the trait is `false` and nothing is refused:

```cpp
static_assert(!std::reference_constructs_from_temporary_v<const int&, int&&>);
static_assert( std::reference_constructs_from_temporary_v<const int&, int>);
```

Both hold with GCC 13.3 at C++23.
Built as written, [rvalue-owning-source](#rvalue-owning-source) and the "refused" cell of the model's table would compile and dangle.
The `const X&&` case the model says "still cannot give" has the same problem.

`optional<T&>` does not have this problem.
Its `&&` and `const&&` overloads test `<T&, U>` and `<T&, const U>`, with the source's template argument used as a prvalue, not `U&&` (`optional.hpp`, lines 1642, 1659, 1708 and 1724 at `a3cfc75`).
With `U = V&`, collapsing still makes a lent source an lvalue, so the one test is right for owners and handles.

Acted on, 3 December 2026.
R3, [borrow](#borrow), [injection-payload](#injection-payload) and the model document's "One mechanism" section now state the test that way: on the source's template argument, qualified as the wrapper is, with an rvalue tested as a prvalue.
[probe](#probe) and [borrow](#borrow) each gain a test for it.

### Attribution trailers in `59c6675`

`59c6675` was committed by a Claude Code web session.
Its author is `Claude <noreply@anthropic.com>`, and its message ends with `Co-Authored-By: Claude Fable 5.2 <noreply@anthropic.com>` and a `Claude-Session:` URL.
The standing rule for this repository's history is no attribution trailers of any kind.
The web session did not have that instruction.
The commit is on `origin/reference-parity`, so removing the trailers means rewriting it and force-pushing the branch.
Do that before anything is merged from this branch, and give future web sessions the instruction.

`CLAUDE.md` (`0c427df`) now gives every session the instruction.
The rewrite is still to do.

## Revisions

- 2026-12-02. First draft, `860e981`.
- 2026-12-02. Reviewed against the working draft's `[expected]`, the design history of `std::expected` (N4015 to P0323R12, Boost.Outcome, P1028), and beman.optional `a3cfc75`.
  - Added the model, `docs/own-lend-give.md`, and restated the rules per alternative in its terms.
  - R4 now covers a handle as a source and mixed sources.
    R5 is renamed.
    R7 excepts `value()`.
    R9 and R10 are new.
    The "mirror symmetry" remark is replaced by the `expected<void, E&>` precedent.
  - New decisions: [alternatives](#alternatives), [sub-lend](#sub-lend), [injection-payload](#injection-payload), [thrown-error](#thrown-error), [error-storage](#error-storage).
    [borrow-error](#borrow-error) is narrowed to `expected` sources and its recommendation given grounds.
  - New stage [holder](#holder), new PR H, and the stages after it renumbered.
    [borrow](#borrow) is restated as one overload set.
    [wording](#wording) gains the paper corrections.
  - New track, [Lean check](#lean-check), which blocks nothing.
- 2026-12-02. Added [Review findings](#review-findings): the deletion test does not see an xvalue, and `59c6675` carries attribution trailers.
- 2026-12-03. Acted on the first finding.
  R3 states the type the trait is applied to.
  [borrow](#borrow) and [injection-payload](#injection-payload) use it, [probe](#probe) and [borrow](#borrow) test it, and the [Lean check](#lean-check) asks it as question 6.
  The model document is corrected to match.
- 2026-12-03. Stage [eq](#eq) done on its own branch, with what it found.
  The model document is carried past `expected`: unit and a regular `void`, sums against products, `variant`, the instances already in the library, and what a typeclass needs.
  [borrow-error](#borrow-error) gains the Rust precedent.
- 2026-12-03. The stages are a stack of pull requests on the one for [eq](#eq), with a merge of `specgen-0.58` under them.
  Stage [rules](#rules) is written: `docs/reference-semantics.md`.
  It records one R6 gap this plan did not list, `expected<T, E&>(unexpect, lvalue)`.
- 2026-12-03. Stage [probe](#probe) checked in, as `expected_reference_rules.test.cpp`.
- 2026-12-03. [borrow-error](#borrow-error), [injection-payload](#injection-payload) and the slicing part of [thrown-error](#thrown-error) decided.
  Stage [borrow](#borrow) built on `reference-parity-borrow`.
- 2026-12-03. Stage [wording](#wording) built on `reference-parity-wording`.
  The fix for #23 is put after the feature branches.
- 2026-12-03. The decisions still marked PROPOSED were put to Steve one at a time and confirmed: [alternatives](#alternatives), [sub-lend](#sub-lend), [error-on-borrow](#error-on-borrow), [rvalue-owning-source](#rvalue-owning-source), [error-storage](#error-storage), [noexcept-scope](#noexcept-scope), [eq-constraints](#eq-constraints) and the rest of [thrown-error](#thrown-error).
  Two came with additions to D4280, logged on the entries.
- 2026-12-04. The stage pull requests are merged.
  `main` merged into both feature branches ahead of the closing merges.
  The review guide's table no longer names the rule before [injection-payload](#injection-payload).
