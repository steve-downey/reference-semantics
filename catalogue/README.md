# The rule catalogue

One list of the rules a type with a lent alternative follows, drawn from the four documents that state them.
[rules.md](rules.md) is the list.
This file says how to read it.

**Status:** first draft, 7 December 2026.
Nothing here has been ruled on by the author as a catalogue.
Each entry reports what its sources say and where they differ, and marks as open what they leave open or disagree about.

## Sources

| Short name | Document | What it is |
|---|---|---|
| the model document | [`expected/docs/own-lend-give.md`](../expected/docs/own-lend-give.md) | Own, lend, give: the model, its warrant, its open points. |
| the rules document | [`expected/docs/reference-semantics.md`](../expected/docs/reference-semantics.md) | R1 to R10, the text `expected` is checked against, read off the model. |
| the pattern document | [`typeclass/docs/rebinding-reference-pattern.md`](../typeclass/docs/rebinding-reference-pattern.md) | The same rules as a pattern for a type's author, ten of them, written from the typeclass work. |
| the typeclass plan | [`typeclass/docs/coordination/reference-semantics-plan.md`](../typeclass/docs/coordination/reference-semantics-plan.md) | The model as the instances depend on it, and the audit of what they do with a reference. |
| the typeclass decisions | [`typeclass/docs/transpose/decisions.md`](../typeclass/docs/transpose/decisions.md) | Rulings on what an instance does with a reference operand and a reference result. |
| the Lean model | [`overload/docs/plan.md`](../overload/docs/plan.md), phases 17 and 18, and [`overload/Overload/Lending/`](../overload/Overload/Lending) | The check: definitions, theorems, and the one obligation. |

## Which source is trusted

The sources are not equals.
The order is the author's, given on 7 December 2026.

1. **The Lean model and its documents**, in `overload/`.
   Definitions, theorems and one obligation, kept honest by a proof checker.
2. **The model document.**
   Own, lend, give is the principled account, and the Lean model exists to keep it so.
3. **Decisions recorded in the library repositories**: the rules document, the pattern document, the typeclass plan and decisions, the plans under `expected/docs/plan/`, and what the code does.
   They were informed by the work that became the model, and most were made locally, to get something done, often beside the task at hand.
   Some may be wishful about what can work.
   Each is a record of what was decided and not evidence that it is right.

Where two sources disagree, the higher is taken as current, and the entry says what the lower says under **Sources differ**.
A rule that rests on the third tier alone has the status `RECORDED`: it stands as what the libraries do, and the audit tests it against the model before anything is built on it.

The typeclass algorithms have the weakest connection to the model.
Like Ranges they come from a value-semantic account, with expectations of the types they operate on, and the functions they are handed are ordinary C++.
What they need from this catalogue is one thing, [callable-warrant](rules.md#callable-warrant): what the author of such a function warrants about the reference arguments it is given and the references it returns.

`optional<T&>` has shipped, so an entry never asks it to change.
What an entry finds against it goes under **Not to repeat**.

What the libraries do against these rules is in [audit.md](audit.md).

## Shape of an entry

Each entry is headed by a slug named for its question, so the slug survives the answer changing.

- **Question.** What is being asked.
- **Status.** `SETTLED`, `DECIDED`, `RECORDED`, `OPEN`, `CLOSED` or `DEFERRED`.
  `SETTLED` means the model or the model document states it, or the author ruled on it there.
  `RECORDED` means a decision made in a library's repository that the model neither states nor checks.
  `OPEN` covers both a question nobody has answered and one the sources answer differently.
  `DECIDED` marks a case the author ruled on by a ruling made in another entry, which it names.
  `CLOSED` marks a question the author ruled outside the catalogue.
- **Rule.** The answer, where there is one.
- **Standing.** What kind of thing the rule is, from the list below.
- **Sources.** Where each document states it.
- **Sources differ.** Only where they do.
- **Check.** What an audit of a type asks under this entry.
- **Log.** Dated entries, as the question moves.

## Standings

- **proved**: a theorem of the Lean model, named, about the model's own handle or about particular runs.
  A proof about the model's handle says nothing of `optional<T&>` until the audit shows the type has the handle's shape.
- **warranted**: a fact nothing can observe, which the type's author certifies.
  If it is false, what breaks is the author's fault.
- **chosen**: a design choice, with who made it where that is recorded.
  Another choice would have been coherent.
- **derived**: follows from other entries, and is listed because a type can still get it wrong.
- **unstated**: the libraries do something here and no source says what the rule is.

## Index

| Slug | Status | Standing |
|---|---|---|
| [alternative-kinds](rules.md#alternative-kinds) | SETTLED | chosen |
| [owning-definition](rules.md#owning-definition) | SETTLED | proved |
| [handle-storage](rules.md#handle-storage) | SETTLED | chosen |
| [assignment-meaning](rules.md#assignment-meaning) | SETTLED | chosen; derived part unchecked |
| [read-category](rules.md#read-category) | SETTLED | proved for the model's handle |
| [operation-table](rules.md#operation-table) | SETTLED | chosen |
| [owner-conversion](rules.md#owner-conversion) | SETTLED | derived |
| [temporary-refusal](rules.md#temporary-refusal) | SETTLED | chosen, with proved limits |
| [refusal-form](rules.md#refusal-form) | SETTLED | chosen; for `variant`, Steve Downey, 12 December 2026 |
| [loan-passes-on](rules.md#loan-passes-on) | SETTLED | chosen |
| [lender-warrant](rules.md#lender-warrant) | SETTLED | warranted |
| [lending-declaration](rules.md#lending-declaration) | SETTLED | chosen |
| [lending-default](rules.md#lending-default) | SETTLED | chosen |
| [mutable-loan-sharing](rules.md#mutable-loan-sharing) | SETTLED | proved |
| [shared-owner-lending](rules.md#shared-owner-lending) | SETTLED | proved |
| [loan-term](rules.md#loan-term) | SETTLED | proved |
| [consumer-conduct](rules.md#consumer-conduct) | SETTLED | derived |
| [callable-warrant](rules.md#callable-warrant) | SETTLED | warranted |
| [composition-operand-loan](rules.md#composition-operand-loan) | SETTLED | Steve Downey, 25 December 2026 |
| [nothrow-pointer-operations](rules.md#nothrow-pointer-operations) | RECORDED | chosen |
| [owning-template-remainder](rules.md#owning-template-remainder) | RECORDED | chosen |
| [comparison-meaning](rules.md#comparison-meaning) | RECORDED; OPEN for the laws | chosen |
| [member-type-names](rules.md#member-type-names) | RECORDED | chosen |
| [referent-types](rules.md#referent-types) | RECORDED | chosen; the records disagree |
| [exception-exit](rules.md#exception-exit) | SETTLED | chosen |
| [injection-payload](rules.md#injection-payload) | SETTLED | chosen |
| [deferred-continuation](rules.md#deferred-continuation) | SETTLED | chosen |
| [element-handover](rules.md#element-handover) | SETTLED | chosen |
| [value-result-lender](rules.md#value-result-lender) | SETTLED | chosen |
| [reference-result-wrapping](rules.md#reference-result-wrapping) | SETTLED | Steve Downey, 10 December 2026; ruled again 23 December 2026 |
| [parameter-loan](rules.md#parameter-loan) | SETTLED as a choice | Steve Downey, 12 December 2026 |
| [giving-wrapper](rules.md#giving-wrapper) | OPEN | — |
| [lent-unit](rules.md#lent-unit) | SETTLED | Steve Downey, 12 December 2026 |
| [variant-lending](rules.md#variant-lending) | OPEN; settled for matching alternatives; worked through in [`variant.md`](variant.md) | Steve Downey, 12 December 2026, in part |
| [reference-read-accounting](rules.md#reference-read-accounting) | OPEN | — |
| [literal-reference-cases](rules.md#literal-reference-cases) | OPEN | proved, list not known complete |
| [place-reuse](rules.md#place-reuse) | DEFERRED | — |
| [borrowed-iteration](rules.md#borrowed-iteration) | OPEN | unstated |
| [resource-holding](rules.md#resource-holding) | OPEN | proposed; proved on hand-written books |
| [fixed-result-side](rules.md#fixed-result-side) | DECIDED | Steve Downey, 23 December 2026 |
| [wrapped-lender-result](rules.md#wrapped-lender-result) | DECIDED | Steve Downey, 23 December 2026 |
| [owned-lender-reference](rules.md#owned-lender-reference) | DECIDED | Steve Downey, 23 December 2026 |
| [reference-product-element](rules.md#reference-product-element) | CLOSED, outside the catalogue | Steve Downey, 25 December 2026 |
