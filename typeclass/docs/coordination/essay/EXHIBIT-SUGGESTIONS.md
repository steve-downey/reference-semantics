# Exhibit suggestions — concrete code blocks (2026-08-08)

Companion to `MAP-DRAFT.org`. Every candidate below was verified in the
working trees today; paths, line ranges, and anchor status are as found,
not as remembered. Pinned states:

| Repo | Checkout | HEAD | Note |
|---|---|---|---|
| transpose | `~/src/transpose/typeclass-operation-cpos` | `003f5bb` | line numbers below surveyed here; the branch is 7 commits ahead of main (operation-object + naming work), so mint anchors on this branch and let them ride the merge — the `bind_fn`/`join_fn` regions may not exist on main yet |
| tree_algorithms | `~/src/tree_algorithms/main` | `0587577` | main |
| fingertree | `~/src/fingertree/fingertree` | `0a1d79b` | main |

(Layout note, 2026-08-08: `~/src/transpose/main` had been switched to
`typeclass-operation-cpos` in place; it is back on `main` (`6be88d8`)
and the branch now has its own sibling worktree, per the
`${reponame}/main` convention. The coherence skill's map table has stale
paths — `~/src/transpose/transpose` and `~/src/fingertree/main` don't
exist. Worth a fix on its next edit.)

**Anchor mechanics, as actually practiced:** a bare UUID in a line comment
opens the region, `<uuid> end` closes it; the org side transcludes with

```org
#+transclude: [[file:<path>::<uuid>]]  :lines 2- :src cpp :end "<uuid> end"
```

Only three files relevant here are anchored today: the nonce-tree
ingredients, the fingertree monoid header, and tree_algorithms'
expression header. Everything else needs UUIDs minted. **Before minting
anything in tree_algorithms, reconcile with
`docs/notes/anchor-inventory.md`** — it already reserves anchors as
"essay exhibit E3/E4 candidate" and tracks consumers.

The three blog-draft exhibits (critique §5 / edit-letter move 6) come
first; the rest rounds out SPEC.md's E1–E6 for whichever piece ships
them.

---

## 1. Transpose, one verb three domains (SPEC E1; blog exhibit 1)

**Primary: `transpose/examples/transpose_example.cpp` lines 16–41** (the
body of `main`). Unanchored. Self-narrating — the three domains are
labeled `// Domain 1 — fallible value:` / `// Domain 2 — deferred
result:` / `// Domain 3 — lanewise / SIMD:` and the prolog says "Paper A
in one screen". At ~26 lines it's over SPEC's 15-line cap; for the blog
that's fine, for the exhibit essay trim the source region (the truth
rule: fix the source, not the quotation).

**Alternative, if assertions persuade better than output:**
`transpose/tests/beman/transpose/transpose.test.cpp` (65 lines, whole
file is the three-domain proof). The sender case, lines 30–48, is the
strongest single block because it proves deferral with a counter:
`transpose` runs, `*runs == 0`; `.get()`, `*runs == 3`.

**Caveat for the prose:** the third domain in both files is
`bt::zip_list<int>`, a portable stand-in — say "lanewise", not "SIMD",
or the exhibit contradicts the caption. Real `std::simd` lives in
separate `__has_include(<simd>)`-gated files (see §6).

## 2. `fold_with` over a tree you already own (SPEC E3; blog exhibit 2)

**Ingredients: `tree_algorithms/examples/nonce_tree_direct.cpp` lines
23–63 — already anchored**, `04e450a4-3614-4f09-a185-1835f935673a`, and
already earmarked "essay exhibit E3" in the anchor inventory. Covers the
three ingredients exactly: `Node` (owned `unique_ptr` tree), `NodeF`
layer, `fmap_node`, `project`.

**Gap: the anchor stops before the payoff.** The `fold_with` call is at
~76–81 and the `unfold_with` dual at ~86–102, both outside the region.
Mint a second anchor. If only one, take the `unfold_with` block — its
comment is the sharper claim: a balanced BST built directly into
`unique_ptr` nodes, "a move-only carrier no copy-based conversion
pipeline could produce."

## 3. The fingertree hand-off (blog exhibit 3) — **must be written**

This is the one exhibit that does not exist. Sharing and O(1) snapshot
are asserted in comments, a test *title*, and a docs table
(`fingertree/docs/allocator-design.md:96–98`), but no test observes
them. Closest seeds:

- `tests/.../finger_tree.test.cpp:250–260` `PersistenceAfterMutation` —
  `t0` fans out to `t1 = t0.cons(0)` and `t2 = t0.snoc(4)`, all three
  checked intact. Right shape, no cost or sharing observation.
- `tests/.../finger_tree_pmr.test.cpp:~185` already installs a counting
  `operator new` — currently used to prove no allocations escape to the
  global heap, but it's exactly the instrument for the missing claim.

**Suggestion:** a new `fingertree/examples/persistence_handoff.cpp`,
anchored from birth: build a sequence; take the snapshot (a copy);
assert **zero allocations** for the hand-off using the counting
resource; keep appending to your own version; assert the snapshot is
byte-for-byte untouched. That turns the docs table's O(1) claim into an
observed fact, which is what lets the essay concede ongoing cost while
claiming the hand-off — and the `shared_ptr<const vector>` comparison
lives in the caption, not the code.

## 4. One hook, the whole query family (SPEC E4)

**Recommended: `tree_algorithms/tests/.../fold_map.test.cpp:269–286`
`LookupOverloadOverTreesInTheirOwnRepresentation`.** Unanchored.
Four-argument calls (`fold_map<int>([](int){return 1;}, plus, 0, bt)`)
instead of six, and it runs the same three queries over *two different
tree types* — binary and fringe — with identical syntax. Stronger claim
in less space than the six-argument `DerivedQueriesFromOneHook` at
253–267 (note: `TEST_CASE`s, not `SECTION`s).

**If the claim is "derived, not merely convenient":** lines 124–140,
`fold_map_matches_handwritten_algebra()` — a `static_assert`ed constexpr
proof that `fold_map` *is* `fold_fix` with the concat algebra.

The inventory already tags `8f25579d-443a-4685-b3af-01f8103f6863`
(`ExprLayerFoldMap`, the constants-sum-6-vs-eval-9 contrast) as an E4
candidate; decide between it and the fold_map test before minting.

## 5. Before/after: `std::visit` recursion vs `fold_fix` (SPEC E2)

**Hazard first: the paper's cmptable (`algorithms-for-trees.md:35–79`)
is hand-typed markdown, not transcluded.** Reusing it in the essay
violates the truth rule as it stands.

- The **After** half is anchored and ready in
  `include/beman/tree_algorithms/expression.hpp`:
  `bbf73c10-b63e-434a-91f1-d1a3a7c23b96` (`eval_algebra`) and
  `66235297-8e2a-4610-b6a4-a3f2a8837fb0` (`eval`).
- The **Before** half exists only as incidental code
  (`examples/fixpoint_tree_example.cpp:103`,
  `examples/expression_algorithms.cpp:54,76`, several tests). None is a
  clean before-exhibit. Suggestion: a small purpose-written, anchored
  hand-rolled evaluator (e.g. `examples/expression_by_hand.cpp`), which
  also retroactively puts the paper's cmptable on compiled footing.

Also: the paper's own unretired marker — `MEASURE: codegen size and
per-node cost versus a manual std::visit walker have not been
re-measured` — so the essay caption makes no performance claim here.

## 6. The holes, shown not argued (SPEC E6)

- **Monad:** `transpose/include/beman/transpose/monad.hpp:81–87` —
  `join` as five lines of `bind`. Tightest possible "the mechanism
  carries it" evidence. The comment at 152–157 (why the operation-object
  form lets the name be `bind` at all — it's a variable, never found by
  ADL, never in overload resolution with `std::bind`) is caption
  material. Unanchored.
- **`apply`:** `transpose/tests/.../simd.test.cpp:89+` — a `TEST_CASE`
  literally titled "ap does not exist here -- the invoke-interface
  proof", over real `std::simd::vec<int, 4>`. The unary/binary/ternary
  `invoke` progression at 40–57 is the constructive half. Unanchored,
  and `<simd>`-gated: check the transclusion still renders when CI runs
  without `<simd>`.

## 7. Measured split, and the monoid (SPEC E5)

**Recommended: `fingertree/tests/.../finger_tree.test.cpp:454–470`
`WeightedSplitAtMeasure`.** Unanchored. The measure is a weight, not a
count, so the monoid is visibly doing work, and the comment walks the
arithmetic (10+20+…+60 crosses 200 at element 6). The plain
`SplitAtMeasure` (361–380) shows the same machinery doing positions —
i.e. the "change the monoid, change the structure's meaning" clause the
critique wants (§11c): position, weight, priority
(`finger_tree_priority_queue.test.cpp:12–48`, where `pop_min` is a
measured split in disguise), intervals
(`finger_tree_interval_index.test.cpp:19–52`).

For the law: `SplitRoundTripsViaConcat` (440–452).

**Already anchored, if the essay shows the monoid spelling:**
`fingertree/include/beman/fingertree/typeclass/monoid.hpp` —
`c3a1e0f8-6b5d-4c2a-a8e3-3d7b9f4a1c06` (the `Monoid<Count>`
specialization: `identity()`/`combine()`, eleven lines) and
`b5f3d1a9-7c4e-4b2f-9a5d-6e3c7b8d4f02` (the generic entry points). The
unanchored `std::string` instance at 77–83 is the cheapest non-numeric
example.

## 8. Bonus: the quotient-interface bridge

`tree_algorithms/examples/sequence_algorithms.cpp` (unanchored) is the
natural bridge exhibit between P4322 and P4325: the
`persistent_sequence` concept at 64–74 (whose comment names what's
*absent* — branch access, measures, balance), and the payoff at 169–180
(same sequence built by `snoc` and by `cons`, different fringe shapes,
`sequence_equal` agrees). If quoted, keep its scoping disclaimer:
example-local evidence, placeholder names, not proposed API.

---

## The short version

Ready today (anchored): nonce-tree ingredients, fingertree monoid,
expression After-half. Exists but needs UUIDs: everything in transpose,
all fold_map and fingertree split tests, `sequence_algorithms.cpp`.
Needs writing: the fingertree persistence hand-off (the blog's third
exhibit) and a clean `std::visit` Before-half. And transpose's anchors
have to land on main before anything pins a SHA.
