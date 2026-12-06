# STATUS — cross-repo work board

Updated: 2026-11-20. The per-repository entries below retain their historical
status; the current coherence work is tracked separately here.

## Current coherence work

The [coherence plan](coherence-plan.md) follows the
[2026-11-08 review](review/2026-11-08-coherence/README.md). Stage 1 correctness
repairs are complete on `tree-coherence-correctness` (PR #44, stacked on the
review in #43). Stage 0 implementation contracts are recorded in
[coherence-contracts.md](coherence-contracts.md), including the supported-interface
matrix and Rope migration. Stage 2 [primitive constraints and object conformance](coherence-conformance.md)
is complete on `tree-coherence-conformance`, including Rope's explicit chunk
route. Stage 3 [configured reconstruction](coherence-reconstruction.md) is complete
on `tree-coherence-reconstruction`, including payload Functors and concatenation
monoids. Stage 4 [payload tree adapters](coherence-payload-adapters.md) is complete
on `tree-coherence-payload-adapters`, including the structural-fold bridge and
Expr's constant Foldable. Stage 5 [optional structural fingertree integration](coherence-structural-adapter.md)
is complete on `tree-coherence-structural-adapter`: the access hook in
fingertree and the opt-in `beman::typeclass_tree_adapters` target. Stage 6
[closes the plan](coherence-maintained.md) on `tree-coherence-maintained`
with a cross-component matrix test, the public support matrix, and the
correction to Paper D's traversal claim.

The [2026-11-16 layer coherence review](review/2026-11-16-layer-coherence/README.md)
re-read the three layers after stage 4. Stage 5 closes its
[fingertree-structural-adapter](review/2026-11-16-layer-coherence/README.md#fingertree-structural-adapter)
finding. Its other findings are open and belong to no plan yet. Four of
them need a ruling from Steve before any code; see its
[decisions needed](review/2026-11-16-layer-coherence/README.md#decisions-needed).

1. Record the element, reconstruction, Rope, and integration contracts.
2. Repair monoid-state propagation, duplicate tree effects, and native collection.
3. Align constraints, callable categories, metadata, and deep concepts.
4. Preserve reconstruction state and move fresh result values.
5. Complete the applicable payload typeclass adapters for library trees.
6. Add optional structural fingertree integration.
7. Close the cross-component validation, packaging, and documentation gates.

Implementation stages and their dependencies are specified in the plan.

## Reference semantics

The [reference semantics plan](reference-semantics-plan.md), on branch
`reference-semantics`, makes the three libraries correct for `optional<T&>`
and `expected<T&, E>`. beman.optional and beman.expected are vendored as the
models ([vendoring](../vendoring.md)). Stages
[vendoring](reference-semantics-plan.md#vendoring),
[model-pin](reference-semantics-plan.md#model-pin),
[current-state](reference-semantics-plan.md#current-state),
[soft-failure](reference-semantics-plan.md#soft-failure) and
[shallow-move](reference-semantics-plan.md#shallow-move) are done. Everything
after them waits on the open questions the plan links:
nine in [`docs/transpose/decisions.md`](../transpose/decisions.md), starting
at [context-family-keying](../transpose/decisions.md#context-family-keying),
and five in the plan's own [questions](reference-semantics-plan.md#questions).

The rules for rebinding reference types themselves, apart from these
libraries, are to be pulled out for wider discussion (Steve, 2026-12-01):
[rebinding-reference-rules](../transpose/decisions.md#rebinding-reference-rules)
indexes what has been worked out so far and what has not.

## Decisions needed from Steve (unblock markers: [S-n])

- P3200 text and wording for `overloaded`, now proposed there
  ([overloaded-home](../transpose/decisions.md#overloaded-home)); then a
  line in Paper D saying its examples use it. The non-exhaustive overload
  set stays deferred, proposed only if required; candidate names are in
  [fallback-overload-set](machinery-deduplication.md#fallback-overload-set).

- [S-5] Existing punch-list items (repo owner swap, clang-18 floor,
  modules ship/waive) — `tree_algorithms/docs/notes/punch-list.md`.
  Partially resolved 2026-07-17 (Steve): the paper number is **D4322** —
  draft lives at `papers/algorithms-for-trees.md`, title
  "Algorithms for Trees"; the DnnnnR0 placeholder file is removed and
  cross-references updated. The other three punch-list decisions remain
  open.
- [S-6] Sequence-quotient surface: status of fringe `view_l`/`view_r` +
  the five-operation quotient interface (D evidence vs D proposed vs
  Paper C's generic face), "quotient" as paper/essay vocabulary,
  FringeTree `operator==`, and the remaining placeholder names — all
  detailed in
  `tree_algorithms/docs/notes/representations-and-sequence-interfaces.md` §4.
  Partially resolved 2026-07-17 (Steve): `fold_left` is Foldable's
  derived operation, one definition from `fold_map`; trees reach it by
  being Foldable, never via a parallel view-based definition.

Resolved 2026-07-13 (see SYNC.md entry 2):

- [S-1] **`fold_with` / `unfold_with`** — fold/unfold with an explicitly
  supplied project/embed. Note: coheres with transpose's `*_with`
  convention read as "the ingredient you'd otherwise look up is passed
  inline" (there: a typeclass instance; here: the projection).
- [S-2] **combine + identity** as plain parameters; no Monoid trait in
  the primary API.
- [S-3] **`include/`** for the fringe tree.
- [S-4] **sdowney.org** is where everything publishes; the repo blog
  dirs are where code and text come together, so draft wherever
  convenient and export as usual.

## tree_algorithms (Paper D) — plan: `docs/tree_algorithms/notes/extraction-plan.md`

1. ~~Direct verbs~~ **DONE 2026-07-14** (commit 6cba179, merged to main):
   `fold_with`/`unfold_with`, equivalence-law static_asserts, nonce-tree
   tests + example, adapter-vs-direct agreement law. 61/61 tests green.
2. ~~Fringe tree port~~ **DONE 2026-07-14** (commit 061c7fc, merged to
   main): direct-only adapter (no Fix, no Box — children by value),
   project/embed, Functor instance, layer_fold; embed maintains the
   cached-measure invariant via branch(); 67/67 tests green. Notable
   for the paper: same-sequence-different-shape folds equal — the
   monoid-law payoff test.
3. ~~Fold family~~ **DONE 2026-07-14** (commits e5939d2 + 225af3c,
   merged to main): explicit tier and lookup tier both shipped.
   Four-argument everyday spelling resolves layer_fold_typeclass /
   project_typeclass / functor_typeclass; instances registered for
   BinaryTree, FringeTree, and ExprF (constants-sum 6 vs eval 9
   contrast, compile-time pinned). DECISIONS.md carries the dated
   scope amendment. 68/68 tests green, 17 headers verify.
4. ~~Paper edits~~ **DONE 2026-07-14** (commit ddbab20, merged to main):
   the DnnnnR0 draft now proposes the six-verb family — new §Trees you
   don't own and §Folding and traversing trees, synopsis mirrors all
   anchored regions (re-diff ledger updated), fold_with naming table,
   four-representation implementation experience with the non-monoid
   test-policy anecdote, Monad-absence acknowledgment. Remaining paper
   work is external-input only: real paper number ([S-5]), essay URL
   for the companion citation, and the MEASURE re-measurement flags
   carried on the punch list.
5. Representation round per Steve's 2026-07-16 direction — **in working
   tree 2026-07-17, uncommitted**: Fix-native BST example
   (`examples/tree_algorithms/search_tree_on_fix.cpp` — verbs where they fit, plain
   wrap/unwrap recursion where they don't), rose tree
   (`include/beman/tree_algorithms/rose_tree.hpp` + tests; Fix-native, no Box, pre-order
   contract; pins that in-order is binary-only, not generic), fringe
   `view_l`/`view_r` mirroring Paper C's View vocabulary +
   `examples/tree_algorithms/sequence_algorithms.cpp` (quotient-interface derivations),
   design note `docs/tree_algorithms/notes/representations-and-sequence-interfaces.md`,
   anchor inventory extended. Opens [S-6]. Paper delta drafted in the
   2026-07-17 documentation pass (next item).
6. Relationships essay — specified in `tree-coordination/essay/SPEC.md`
   (r2, exhibit-driven): six transcluded code exhibits carry the piece,
   prose ≤ 1,200 words as captions, code ≤ 90 lines from UUID-anchored
   CI-covered source only. Skim test, hallway/hand-sell test, truth
   test. Prerequisites: P3200's "Why not Monad"/"why not apply" sections
   (transpose items 1, 5) and exhibit anchors confirmed in transpose and
   fingertree repos (E1, E5 — anchors may need creating there). Publish
   per [S-4].
7. ~~Push main to GitHub~~ **DONE 2026-07-17**: pushed through 8d02a60
   (representation round + docs pass). This meta-repo also now has a
   GitHub home: `steve-downey/tree-coordination` (private). The
   "superseded Catch2 stash" note turned out stale — the stash list is
   empty; nothing to drop.

## transpose (Paper A) — worklist: `docs/transpose/coordination-worklist-2026-07-13.md`

1. ~~"Why not Monad"~~ **DONE 2026-07-14** (commit b21e8da): deferred-
   not-rejected framing per SYNC entry 4, with P0798/P2505 citations.
2. ~~Evidence labels~~ **DONE** (same commit): fold.hpp/monad.hpp
   header notes, provenance entry, non-goals bullets.
3. ~~Traversable superclass pin~~ **DONE** (same commit): documented
   deliberate constraint in traverse.hpp.
4. Cite essay when published (blocked on [S-4]).
5. ~~Pure/apply ruling~~ **SETTLED 2026-07-14** (commits b21e8da then
   b77b4cd, after two refinements — SYNC entry 5): `ap` is a supported
   *basis* (`pure`+`invoke` or `pure`+`ap`, base derives the other) and
   a secondary operation; `invoke` is the sole user-facing interface;
   the spelling `apply` is gone. Binary tree example restored as the
   ap-basis exemplar; laws invoke-form with basis-coherence checks;
   simd invoke-only pin is the interface argument. 54/54 tests.
6. Standing: BinaryTree example cross-check with tree_algorithms —
   NOTE: semantics now stated n-ary; tree_algorithms' copy unaffected
   (it has no applicative instance) but any future one follows the
   n-ary formulation.

## fingertree (Paper C) — worklist: `docs/coordination-worklist-2026-07-13.md` in the retired fingertree repository (not carried into this one)

1. Track direct-verb naming (blocked on [S-1]); update pencils.
2. Companion-section hygiene when the C draft is written (cite essay;
   instances are implementation not wording; O(n) traverse honesty).
3. Standing: monoid vocabulary gate (`identity`/`combine`).

## trees/main (origin) — addendum: `docs/notes/standardization-plan-addendum-2026-07-13.md`

1. Fold addendum into `standardization-inverted-triangle-plan.md` on its
   next revision.
2. Extract fringe tree to tree_algorithms when Paper D item 2 starts
   (one-way; record provenance at destination).

## fixpoint — no open items

Evidence repo complete (S00–S16, 214 tests). Referenced by Paper D's
implementation-experience section; compatibility checklist consumed by
tree_algorithms extraction-plan §7.

## Blog collection (monadic-algorithms re-cast) — plan: `blog/PLAN.md`

1. Reviews of both existing series delivered 2026-07-21:
   `blog/CRITIQUE-fixpoint.md`, `blog/CRITIQUE-transpose.md`. The five
   blocking findings are planned as an execution pass in
   `blog/MUSTFIX.md` (ordered MF-3 → MF-5 → MF-2 → MF-1 → MF-4; three
   small decisions listed at its end unblock the two that need them).
   Fixes land in the source repos; SYNC entry pins SHAs when done.
2. Spine post drafted: `blog/where-are-the-monads.org` — the
   Monad-scarcity thesis, the advance answer to "where's Monad?" for the
   campaign; cites Deane's reflection-monad post (elbeno.com,
   2026-03-04). Awaiting Steve's read.
3. Instances series (new writing): reflection-monad post first — needs
   gcc-16 consteval experiments; placement open (see PLAN.md questions).
4. Re-cast edits to both series indexes and framing posts, per the
   critiques and PLAN.md dispositions.

## Done

- 2026-10-12: machinery deduplication — one definition of the
  typeclass machinery, in beman.transpose; SYNC entry of 2026-10-12
  (entry 3), [machinery-deduplication.md#outcome](machinery-deduplication.md#outcome).
- 2026-07-13: extraction plan, coherence skill, per-repo worklists,
  trees addendum, this meta-repo scaffolded; SYNC ledger entry 1.
