# Handoff

The state of the review at the end of the last session, for the next one to read after [README.md](README.md).
Rewritten when a stage closes; the dated line says which.

## Where things stand, 10 December 2026

The catalogue is settled for everything the libraries do today, the libraries have been audited against it, and the model document agrees with it.
Nothing has been pushed back to any library.

`main` holds the six subtree imports, the README, and [`provenance/`](provenance/README.md), the record of an earlier long session on the same problem.
It is background and holds no rulings; read its `author-statements.md` first.

Three branches are not merged to `main`, each containing the one before:

- `rule-catalogue`: [`catalogue/`](catalogue/README.md), with the [audit](catalogue/audit.md) and its probes.
  Other sessions work on this branch.
- `hazard-cases`: [`conformance/hazards/`](conformance/hazards/README.md) and this file.
  The audit's probes under `catalogue/probes/` cover the same cases and more; the hazard cases are the earlier, smaller set, kept because they run in a constant expression and need no sanitizer.
- `lending-declaration-wording`: the model document, `expected/docs/own-lend-give.md`, reworded to follow the rulings, and `overload/Overload/Lending/Sum.lean`, which proves point 2 of [lending-declaration](catalogue/rules.md#lending-declaration) for a two-alternative sum.
  `overload/` builds here with `lake`: copy `.lake` from a checkout of the same tree to skip the first build.

No pull request is open.
There is no CI here, on purpose.
The branches are mirrored on GitHub (`origin`), `ceridwen` and `mimir`; a push goes to all three.

The work is on the author's workstation, which has the release and trunk compilers of GCC and Clang, and Lean.
`/usr/bin/g++-16` there is a pre-release snapshot; the release is `~/.local/bin/g++-16`.

## What was decided, and by whom

All by the author.
Each ruling is in its catalogue entry with `Decided by`; this is the list.

- **The workspace is a subtree collection, temporary, to be pushed back.**
- **The order of trust**: the Lean model, then the model document, then the library records ([`catalogue/README.md`](catalogue/README.md#which-source-is-trusted)).
- **`optional` has shipped and is not to change.**
  A finding against it is something not to repeat, or a library issue.
- **Upstream means the `steve-downey` repositories first**, the Beman ones second.
- [lending-declaration](catalogue/rules.md#lending-declaration): a type declares for its principal read or not at all, true in every state; zero, one or all.
- [callable-warrant](catalogue/rules.md#callable-warrant): a returned reference lasts as long as the shortest-lived argument's referent; an argument is good for the call; the plain verbs decay and a named form keeps a reference; the warrant is assumed.
- [value-result-lender](catalogue/rules.md#value-result-lender): a value result whose type declares that it lends is refused, ill-formed, from an rvalue that does not.
- [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping): member `transform` and `transform_error` refuse a reference result on an rvalue owner that does not lend; `optional`'s difference is marked for closer examination.
- [element-handover](catalogue/rules.md#element-handover): for an lvalue operand the function is handed the element itself.
- [deferred-continuation](catalogue/rules.md#deferred-continuation): derived monad operations keep operands as `views::all` does.

## What was found

The [audit](catalogue/audit.md#result) has the table.
In short: no operation moves from the referent of a wrapper that truly lends.
What fails is defects that need only fixing, in `free_value_or`, `typeclass`, `expected` and `transcode`, and three candidate library issues against the working draft's `optional`.
Each finding has a probe, and [`catalogue/probes/run.sh`](catalogue/probes/run.sh) runs them.

Three generations of `expected` are in the tree: `expected/`, the vendored copy in `typeclass/`, and an older one in `free_value_or/`.
A difference between them is a finding.

## What waits on the author

1. **Landing**, open as a pull request on 11 December 2026.
   One merge commit of `lending-declaration-wording` to `main` lands all three branches.
2. **Pushing back.**
   Which fixes go to which repository, in what order, and as pull requests or straight to a branch.
   [What comes next](#what-comes-next) has a proposed order.
3. **Whether the `optional` issues go upstream.**
   The three implementation defects and the three candidate library issues in the [audit](catalogue/audit.md#optional-not-to-repeat) are filed in the author's fork, `steve-downey/optional`, issues 123 to 128.
   Still open: the closer look at `optional`'s `transform` that [reference-result-wrapping](catalogue/rules.md#reference-result-wrapping) asks for.

## What comes next

In the order that needs the least from anyone.

1. **Push back**, once the author says how.
   The proposed order, smallest first:
   `free_value_or`'s missing guard in `or_construct`, then [value-result-lender](catalogue/rules.md#value-result-lender) across its three functions;
   `expected`'s five operations under the same rule, its member `transform` refusal, and its own declaration that `expected<T&, E>` lends;
   the `typeclass` defects, then [element-handover](catalogue/rules.md#element-handover) and [deferred-continuation](catalogue/rules.md#deferred-continuation), whose entry lists what to do before it lands;
   `transcode`'s iconv adaptor.
   Each is a branch split from its prefix, so that the library's history gets ordinary commits.
2. **The open entries**: [parameter-loan](catalogue/rules.md#parameter-loan), [giving-wrapper](catalogue/rules.md#giving-wrapper), [lent-unit](catalogue/rules.md#lent-unit), [variant-lending](catalogue/rules.md#variant-lending), [reference-read-accounting](catalogue/rules.md#reference-read-accounting), [borrowed-iteration](catalogue/rules.md#borrowed-iteration), [resource-holding](catalogue/rules.md#resource-holding), and [refusal-form](catalogue/rules.md#refusal-form) for `variant`.
   None blocks a fix; they are the theory `variant` needs.
   [`catalogue/variant.md`](catalogue/variant.md) works through variant-lending one question at a time, on the branch `variant-theory`; its open questions are the author's.

## Unlanded work in the source repositories

Checked against GitHub on 8 December 2026.

- `steve-downey/overload`: `term-of-a-loan`, phase 18, complete; `main` lacks 14 commits of the import.
- `steve-downey/expected`: the import has landed, by pull requests 36 and 37, and `main` has the same tree.
  Pull request 31 is open and not in the import; it corrects the model document's `variant` section: a deleted twin in `FUN` makes the call ambiguous.
- `steve-downey/typeclass`: pull request 61 is open, with two commits past it on `rebinding-reference-pattern`; `main` has two commits the import lacks.

When `overload` lands by merge commit, `git subtree pull` of its `main` should bring no change to the tree.
`expected`'s will bring 31 once it lands, and `typeclass`'s will bring what its `main` has gained.

## How the work runs

- One prefix per commit, or the top level, never both.
- Commits are authored as the repository's owner, with no attribution or session trailers.
- Markdown is one sentence per line.
- A catalogue entry keeps its slug when its answer changes, and every reference to one is a link.
- A claim about code is compiled before it is called a finding.
  The survey that seeded the catalogue read code and did not compile it, and one of its three leading candidates was wrong.
- A cited Lean theorem is checked to exist under that name.
  The Lean plan's target names are not always the names built: `loan_passes_on` and `not_lent_is_not_movable` are in the plan and not in the model.
