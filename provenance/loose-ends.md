# What was open on 5 December 2026

Each item was open when the session ended.
Later sessions have worked on `overload` and on the model document since, so check an item against the libraries' own documents before acting on it.
`overload/docs/handoff.md` is the current list for the Lean model and supersedes anything here about it.

## Waiting on the author

- **The email to Lisa Lippincott.** Drafted, not sent by the session.
  What it asks is in [history.md](history.md).
  An answer bears on the decision `loan-ledger` and on "The accounting" in the model document.
- **Stepanov's copy.** The Regular bullet in "Move, copy and regular types" was written from memory and flagged; see [corrections.md](corrections.md).
- **The stage `upstream` of `expected`'s plan.** It is outward-facing and needs a go-ahead: report to `bemanproject/optional` what the probe found against it, and close the upstream issue the reference-parity work answers with a summary.
  In this workspace `optional/` is the fixed point, so the findings belong in the review's own record first.
- **Whether a ruling is wanted on the leanings** listed at the end of [decisions-as-put.md](decisions-as-put.md).

## Designed and not done

- **`expected#23`, the MSVC defect.** The fix: define the conditionally explicit constructor templates in class, under an `_MSC_VER` guard that hides them from specgen, on `main` and on its own.
  Then remove the compiler guards around the explicit-ness checks in `expected_borrow.test.cpp`.
  It was postponed so as not to conflict with the borrowing work, which has since landed.
  About thirty constructors are affected, and the defect predates this work.
- **`expected#19`**, running `make wording-check` in CI.
- **The paper has not been built.** `papers/expected-new.tex` and `papers/D4280R0.tex` were edited without LaTeX to hand.
  The LWG citation keys need checking against the bibliography.
- **The second copy of the bibliography.** The entry for *Elements of Programming* went into `papers/mybiblio.bib`; the copy under `papers/wg21-latex/` was left alone.

## Pending in the probe

When the probe of the rules was written, two properties were recorded as pending, each as a test of the negation.
Check `expected_reference_rules.test.cpp` for whether they still are.

- A handle on a reference to const was not trivially assignable.
- The `(unexpect, lvalue)` constructor for a lent error was not `noexcept`.
  It was left alone on purpose: it is the working draft's own declaration, and the ruling `noexcept-scope` is new declarations only.

## Open in the theory

These were open points of the model document when the session ended.
They are listed here only so that the reasons they were left open are not lost.

- **A place reused.** The uninitialized object problem.
  The author's instruction is to remember it and not work on it yet.
- **A wrapper over `X&&`.** It gives; it does not lend.
  The Standard's own precedents disagree, `move_iterator` against `tuple<X&&>`.
- **A value result that is itself a lender.** `free_value_or#14` is the instance: `value_or` can return a view into an expiring nullable, and no type records it.
- **A reference result from `fmap` or `invoke`.**
- **Which equality the laws use.** Three lines of the session reach it: P3861R1's equivalence for `optional<T&>`, Stepanov's independence of copies, and observation in "State and time".
- **A loan to a parameter.** The author's `string_view` account, with the wish to formalize it once the concepts for `expected` were settled.
  They now are.
- **Overload-set selection for a lend**, `lend-selection` in `overload/docs/plan.md`.
  It needs ref-qualified members, constructor templates, conversion functions returning a reference, conditional `explicit`, partial specializations and deduction guides, none of which the Lean model had.
- **`variant`.** The author said at the start that refining the model would tee up `variant`.
  The model document has a section; nothing was built.
- **What the rules leave an author to decide.** Carried from the typeclass work, with its wish that the rules be extracted as a pattern.
  `typeclass/docs/rebinding-reference-pattern.md` in this workspace looks like that extraction, made after the session.

## Stale when last seen

- **`typeclass`'s `reference-semantics` branch**, at `9b27736` when read, vendored `expected` at `eb4a636` and listed three defects of the vendored copy: binding to an lvalue owner, `noexcept` on rebinding, and a constrained `operator==`.
  All three were fixed in `expected` during the session.
  The branch also said the statement of the model was not upstream yet; it now is.
  The workspace imports `typeclass` from a later branch, and its README already says a difference between a vendored copy and the top-level one is a finding.
- **`free_value_or#14` to `#16`** were open.

## Housekeeping

- The footers the GitHub access appended to pull request and issue bodies are still there, on every one in [history.md](history.md).
- The merged branches were not deleted; the session could not.
- The user-level instructions file in `dotfiles` is still column-wrapped apart from its newest section.
- `dotfiles#3` to `#7` are open.
