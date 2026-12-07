# What was wrong, and what was checked

The first half is the agent's mistakes that got as far as a document or a branch, with how each was caught.
They are kept because each is a mistake that is easy to make again.
The second half is the standing of the claims the documents rest on: checked, and how, or not checked.

## Mistakes in the theory

### The refusal test was stated on the wrong type

The first draft of the model stated the refusal test on the type the accessor yields.
For an rvalue owner the accessor yields an xvalue, the trait is false for an xvalue, and so nothing is refused.
A reviewer caught it before this session.

The test is on the source alternative's template argument, qualified as the wrapper is, with an rvalue written as a prvalue: `U&`, `const U&`, `U`, `const U`.
That is how `optional<T&>` writes its four.

It was confirmed with a minimal owner and handle written both ways.
With the test on the template argument, `W<const int&>` is not constructible from `W<int>&&` or `const W<int>&&`.
With the first draft's test it is constructible from both, and every other cell is unchanged.

The Lean model later proved the same thing as `refusal_on_argument_not_on_accessor`.
Anyone restating the rule should restate it from the template argument.

### "Warrant" was glossed as "promise"

In the model document and in the Lean plan.
A warrant certifies a fact and allocates fault; it does not promise an outcome.
The author caught it.

### The precedents for a wrapper over `X&&` were wrong

The agent first gave a reference member against `get` as the two disagreeing precedents.
The pair in the typeclass decision text is `move_iterator` against `tuple<X&&>`.

### What `typeclass` accepts was misread from `main`

The agent said, from `typeclass`'s `main`, that no instance takes a reference argument.
The instances match `std::optional<V>` by pattern, so `optional<int&>` is already accepted where the library has it.
The `reference-semantics` branch showed it.

### The plan's premise about the equality docblocks

The plan said the docblocks already stated *Constraints*.
They stated *Mandates*.

### `#rests_on` does not name the special cases a run used

The phase 17 plan said it would.
Every run rests on all of `step`, so `#rests_on` lists every special case for every run.
The special cases a run uses are recorded in the state instead, as `State.specials`.
Logged under `reference-special-cases`.

### A proof found a defect in the machine

`false_warrant_is_the_fault` would not prove: the run ended `outsideLifetime` where `invalidPointer` was expected.
The bodies of calls, constructors and destructors were restoring the caller's pointers as they had been, including pointers into regions the body had released.
`Machine.afterBody` now invalidates them, and `Pointers.owner_deletes` was restated.
Logged under `object-fragment`.
This is the one place in the session where a theorem about lending corrected the object model beneath it.

### A guard expected the wrong behaviour for an overwritten pointer

A test expected `invalidRepresentation` after one byte of a held pointer was overwritten.
The model gives `indeterminateValue`, because the bytes under an opaque pointer are indeterminate.
The model was right by its own decision, `pointer-members`; the guard was split in two.

## Mistakes of fact about the world

### "Bug farm" is not P1683's phrase

A log attributed "bug farm" to P1683.
P1683R0 says "bug-prone", and "harmful to programmers due to its change-of-behavior depending purely on a runtime property (engaged vs. unengaged)".
The log now quotes the paper and attributes the phrase to the author's recollection.

### Structural types: personal assurances, not a promise

The agent recorded that EWG had promised a way for users to mark a type structural.
The author corrected it: implementers gave personal assurances, and the mechanism is at present a private attribute.

### The stolen referent: construction, and through Boost 1.90

Three separate errors, all in text about `boost::optional<T&>`:

- The review guides said assignment steals.
  In the program that was run, the converting construction from an rvalue `optional<T&>` moves from the referent.
  The one assignment in that program, `o = std::move(r)`, copied in every release run.
- A draft of the appendix said thirteen releases; the program was run against eleven.
- A draft said "the same in every library"; other libraries were not examined.

What the appendix now claims is what was run: construction moves from the referent in Boost 1.64 through 1.90 and copies from 1.91.
Other assignments, and other conversions that might reach the same defect by another route, were not tried, and the appendix says so.
The author thinks an early `beman.optional` may have had the defect in assignment too; that was not reproduced and is not claimed.

### Small ones, corrected in the document

- The pointer-equality rule is `[expr.eq]/4`, not `/3`.
- The Lean model does know `std::byte`; the agent had said in chat that it did not.
- The storage rule names only `unsigned char` and `std::byte`.

## Mistakes in handling

- A check that ended in a failing lint, chained with `&&`, silently skipped a commit while a later line still pushed.
  Do not chain a commit behind a lint known to fail for old reasons.
- Updating the draft email through the mail connector replaced the rich-text version with plain text, and a link the mail service had rewritten as a redirect had to be repaired.
- An edit to the model document ran although the author had interrupted it, and had to be rewritten in a second commit.
- The author was called "he" in the agent's prose.
  The documents now say "Steve" or "the author".

## Checked, and how

| Claim | How it was checked |
|---|---|
| The refusal test on the template argument refuses exactly the rvalue-owner cells | A minimal owner and handle, compiled both ways; then the conversion matrix in `expected_borrow.test.cpp`; then `refusal_on_argument_not_on_accessor` in Lean |
| The observations the model's Evidence section cites | Compiled or run against `expected` at `860e981` and `bemanproject/optional` at `a3cfc75`, GCC 13.3, before the session |
| `optional<T&>`'s converting constructors and `emplace` are `noexcept(see below)`; copy, assignment and `swap` are `noexcept` | Read from the draft |
| LWG 3843 added copy-constructible *Mandates* to `value()` in C++23; LWG 3688 was open, priority 2 | Read from the LWG issues pages on 3 December 2026 |
| The MSVC defect: an out-of-class constructor template with a value-dependent `explicit(cond)` is implicit | Compiler Explorer, MSVC 19.22 through latest with `/permissive-`; in-class definition, non-template constructor and `explicit(true)` are all fine |
| Boost moves from the referent on converting construction, 1.64 to 1.90, and copies from 1.91 | The Compiler Explorer program, run per release |
| Every cited section and paragraph of the Standard exists at the pinned draft | `make drift-check` in `overload`, after each stage |
| Clang 21 accepts two object-model cases the model calls ill-formed | CI's `make differential`; recorded as a finding, not settled by majority |
| The reflow of Markdown changed no rendering | Each file rendered before and after with markdown-it-py and compared |

## Not checked

- **The reading of *Balancing the Books*.**
  It is from the slides.
  The author was at the talk and trusts the slides over memory.
  Whether a copied immunity is one fact with many names, and whether shared mutable access has an entry, are the two questions put to Lippincott and not yet answered when the session ended.
- **Stepanov's copy.** The bullet on Regular in "Move, copy and regular types" states what *Elements of Programming* requires of a copy from the agent's memory of the book.
  It was flagged for the author to check and was not checked.
- **Boost's source.** The mechanism in the appendix, `std::move(*rhs)` where `*std::move(rhs)` was wanted, is how the defect is written in general and how `bemanproject/optional#92` describes it.
  Boost's own source was not read, and the commit that fixed it in 1.91 was not looked up.
- **The paper has never been built.** There was no LaTeX in the container.
  The citation keys `LWG3843` and `LWG3688` were not checked against the bibliography.
- **Member destruction order** is not provable in the fragment the Lean model had in phase 17.
- **"Always destroys"** is a statement over every run, and in phase 17 `reach` was computed in one state.
  The handoff listed it as owed; later work in this workspace may have discharged it.
- **A prior Microsoft report** of the MSVC defect.
  One earlier sighting was found in another project's pull request; no Developer Community ticket was found, which is not the same as there being none.
- **`free_value_or` under Clang 18 with libstdc++ 13** would not compile at `-std=c++23`, because its polyfill names `std::reference_constructs_from_temporary_v`.
  Not chased.
- **`typeclass` was never built** in the session; the container had GCC 13 and the library needs GCC 14.
  Everything said about it came from reading.
