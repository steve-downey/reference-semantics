# Handoff

The state of the review at the end of the last session, for the next one to read after [README.md](README.md).
Rewritten when a stage closes; the dated line says which.

## Where things stand, 8 December 2026

The workspace exists, the rule catalogue is drafted, one of its two gating questions is ruled on, and the first hazard cases are compiled.
Nothing has been pushed back to any library.

`main` holds the six subtree imports and the README.
Two branches are stacked on it and not merged:

- `rule-catalogue`: [`catalogue/`](catalogue/README.md), 35 entries.
- `hazard-cases`, on top of it: [`conformance/hazards/`](conformance/hazards/README.md), and this file.

No pull request is open.
There is no CI here, on purpose.

The session that did this ran in a cloud container with GCC 13.3 and Clang 18.1 only, and no Lean toolchain.
Everything below that says "not run" or "not built" is for that reason.

## What was decided, and by whom

All by the author, in the session.

- **The workspace is a subtree collection, temporary, to be pushed back.**
  Not a history merge and not submodules.
- **The order of trust.**
  The Lean model and its documents, then the model document `expected/docs/own-lend-give.md`, then the decisions recorded in the library repositories, which are records of what was decided and not evidence that it is right.
  It is in [`catalogue/README.md`](catalogue/README.md#which-source-is-trusted), and a rule resting on the third tier alone has the status `RECORDED`.
- **`optional` has shipped and is not to change.**
  A finding against it is something not to repeat, or a library issue where the wording is at fault.
- **Upstream means the `steve-downey` repositories first**, the Beman ones second.
- **[lending-declaration](catalogue/rules.md#lending-declaration).**
  A type declares that it lends for its principal read, or not at all, and the declaration must be true in every state.
  The numbers are zero, one and all.
  A reference template argument is not a declaration.
  Another side is reached by an adapter.
- **The typeclass algorithms need one thing from the catalogue**: what the author of a function handed to them warrants about reference arguments and reference results.
  That is [callable-warrant](catalogue/rules.md#callable-warrant), raised and open.

## What was found

In [`conformance/hazards/README.md`](conformance/hazards/README.md), with the run.

- `or_construct` with an explicit result type lets a `string_view` out of an rvalue `optional<string>`.
  `value_or` and `or_invoke` refuse the same thing, so it is an omission.
- A member `transform` on an rvalue owner, with a callable that returns a reference, yields a handle into the temporary.
  It reproduces on `expected` and on beman.optional.
  The converting constructor from the same source is deleted, so one type gives two answers to one lend.
- `reference_or` is sound on the point the survey doubted.
  That candidate is withdrawn.

Three generations of `expected` are in the tree.
`expected/` is `steve-downey/expected`, 86 commits past `bemanproject/expected`.
`typeclass/vendor/expected` is `bemanproject/expected` of 1 December.
`free_value_or/include/beman/expected` is older still: its `expected<T&, E>::value_type` is `T&`, and it carries the P3413 members `value_or_construct` and `value_or_else`, which the top-level copy lacks.
`optional` has no such drift.

Stale statements in the sources are listed in the catalogue, each under **Sources differ**.

## What waits on the author

1. **Landing.**
   Whether `rule-catalogue` and `hazard-cases` merge to `main`, by merge commit, or go through pull requests first.
2. **[callable-warrant](catalogue/rules.md#callable-warrant).**
   Five questions are listed in the entry.
   It gates the typeclass rows of the audit and [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping), and nothing else.
3. **Where Lean work is done.**
   A session with `lake` is needed for anything under `overload/`.

## What comes next

In the order that needs the least from anyone.

1. **Rerun the hazard cases on current compilers.**
   `COMPILERS="g++-16 clang++-23" conformance/hazards/run.sh`, with whatever the machine has.
   Four cases were skipped on Clang 18 for want of the trait.
   Record the run in `conformance/hazards/README.md` as a second dated section.
2. **Reword two sentences of the model document**, as a commit to `expected/` alone.
   "The warrant is made per alternative" runs the facts and the declaration together, and the template argument is listed as a place the declaration is written.
   [lending-declaration](catalogue/rules.md#lending-declaration) has the wording to follow.
3. **The audit matrix**, type by rule, for `optional<T&>`, `expected<T&, E>`, `expected<T, E&>`, `unexpected<E&>`, the `free_value_or` functions, and the `transcode` views.
   Each catalogue entry has a **Check** line that says what to ask.
   A cell holds with a test, fails with a case under `conformance/hazards/`, or does not apply.
   The cases not yet written are listed at the end of the hazards README.
4. **A theorem in `overload/`**: a sum with one lent and one owned alternative fails the first fact of the warrant on some run.
   It puts `variant`'s case in the model.
5. **The typeclass rows**, after `callable-warrant`.
6. **Push back.**
   The fix to `or_construct` is small and could go first, as a branch split from `free_value_or/`.

## Unlanded work in the source repositories

The imports were taken from these, and none had landed when they were taken.

- `steve-downey/overload`: `term-of-a-loan`, phase 18, complete, to merge to `main`.
- `steve-downey/expected`: pull requests 36 and 37, which the import includes, and 31, which it does not.
  31 corrects the model document's `variant` section: a deleted twin in `FUN` makes the call ambiguous.
- `steve-downey/typeclass`: pull request 61, and two commits past it on `rebinding-reference-pattern`.

When they land by merge commit, `git subtree pull` of each `main` should bring no change to the tree, except 31.

## How the work runs

- One prefix per commit, or the top level, never both.
- Commits are authored as the repository's owner, with no attribution or session trailers.
- Markdown is one sentence per line.
- A catalogue entry keeps its slug when its answer changes, and every reference to one is a link.
- A claim about code is compiled before it is called a finding.
  The survey that seeded the catalogue read code and did not compile it, and one of its three leading candidates was wrong.
- A cited Lean theorem is checked to exist under that name.
  The Lean plan's target names are not always the names built: `loan_passes_on` and `not_lent_is_not_movable` are in the plan and not in the model.
