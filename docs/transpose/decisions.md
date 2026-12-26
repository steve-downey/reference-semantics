# Decision Log — grading in beman.transpose

Convention: each section answers one **question**, identified by a slug named
for the question, never the chosen answer (so the slug survives reversal:
`#empty-grade-spelling`, not `#bare-t`). All references anywhere in the repo
render as links to these anchors. Open questions live in the same namespace
with `Status: OPEN`; answering one graduates it in place — the slug and every
existing link stay valid. Divergences append dated entries to the implicated
question's Log; they do not get their own files.

Entry shape: Question / Status / Decision / Why / Log.
New or amended DECIDED entries also carry `Decided by` so later agents can distinguish Steve rulings from stage-local observations.

---

## empty-grade-spelling

**Question:** How is the ∅ (empty) grade spelled — bare `T` or
`expected<T, error_set<>>`?
**Status:** DECIDED 2026-08-28
**Decided by:** Planning discussion; Stage 8 generalization affirmed by Steve Downey 2026-08-30.
**Decision:** Bare `T`. The uniform degenerate-expected form remains available
as an explicit spelling with the isomorphism documented once
(see [uniform-form-surface](#uniform-form-surface)).
**Why:** Bare `T` makes the unit fiber *identical* to the ungraded API, not
merely isomorphic — pure paths deduce character-for-character what they deduce
today, so grading has zero footprint until `error_set` is uttered. The
subsumption coercion out of ∅ is `expected`'s existing converting constructor
from `T`; the standard already implements η's coercion. Known deliberate
divergence from libfn, which spells the identity monad
`fn::expected<T, fn::copack<>>` (uniform family, unconstructible error
alternative) — a coherent choice for a closed pipeline library, the wrong
trade for an open boundary.
**Sentinel:** any framework path materializing `expected<T, error_set<>>`
without the user writing it violates this decision.
**Log:**
- 2026-08-28 — Adopted in planning discussion (graded monads thread).
- 2026-08-28 — Sentinel partially mechanized by stage
  [baseline-capture](transpose-grading-plan.md#baseline-capture): bare `int`
  is pinned as an *unregistered* context in the golden tests, so promotion at
  ∅ (stage [crtp-absorption](transpose-grading-plan.md#crtp-absorption))
  cannot arrive by quietly registering bare values as a carrier.
- 2026-08-30 — Sentinel generalized off the shipped model by stage [law-harness](transpose-grading-plan.md#law-harness): the harness asserts for EVERY model that re-indexing a carrier at that model's bottom yields the bare value, so "no framework path materializes an ∅-graded carrier the user did not write" is now checked for the Boolean model too, not only for `error_set`.
  Doing so surfaced that this decision's ∅ and the framework's `unit_grade` are different types that behave differently here — see [bottom-grade-identity](#bottom-grade-identity).
  Steve's ruling accepts the generalization but changes the implementation target: framework-∅ is a pure sentinel, not a model grade or carrier.
- 2026-11-01 — The explicit uniform spelling is now reachable by name,
  `fallible` ([uniform-form-surface](#uniform-form-surface)). The sentinel is
  re-asserted in golden section 10 of `baseline_deduction.test.cpp`:
  re-indexing a bare value or an `expected` at the empty set is still the
  bare value, and `grade_subsume<error_set<>>` on a bare value is still the
  bare value.

---

## grading-footprint

**Question:** What is grading permitted to change for existing clients at the
API level?
**Status:** DECIDED 2026-08-28
**Decided by:** Planning discussion; amended by Steve Downey 2026-08-30.
**Decision:** Grading claims only previously-ill-formed territory. For any
input combination that deduces a type today, the graded framework deduces the
same type. `error_set` appears in a deduced result only when an input already
carried one, or the combination was previously ill-formed (mixing
`expected<T,E1>` with `expected<T,E2>`, which now joins). Corollary — no
spontaneous singletons: unmixed `expected<T,E>` pipelines never become
`expected<T, error_set<E>>`; join is lazy, entering only at a genuine mixing
point. Graded and ungraded paths are mutually exclusive by semantic
`grade_of` / `graded_context` constraints; expected's lazy-spelling path also
requires declared-error matching, so foreign graded carriers are not treated
as bare operands.
**Why:** This is the entire additive-compatibility story, and it is available
only because of [empty-grade-spelling](#empty-grade-spelling). Accepted
residue: previously-ill-formed combinations becoming well-formed flips
detection idioms (`requires`, SFINAE) — additive and tolerated; changed
deductions on previously-valid code are not tolerated.
**Log:**
- 2026-08-28 — Adopted; mechanized as the golden deduction tests in stage
  [baseline-capture](transpose-grading-plan.md#baseline-capture).
- 2026-08-28 — DIVERGENCE, raised by
  [baseline-capture](transpose-grading-plan.md#baseline-capture). *Plan said:*
  the baseline matrix includes unmixed
  `expected<T,E>`, and the newly-well-formed territory is "mixing
  `expected<T,E1>` with `expected<T,E2>`". *Reality:* `std::expected` appears
  nowhere in the repository — not registered as an applicative, monad, or
  functor — so neither the unmixed nor the mixed case deduces anything today.
  Both are ill-formed, and for the same reason: no instance, rather than no
  join. *Assessment:* the Why is unharmed and arguably strengthened. For
  `expected` the graded framework claims entirely new territory, so additive
  compatibility there is trivially satisfied; the real compatibility burden
  falls on the optional / vector / sender / zip_list / array paths, which the
  goldens now pin. *Proposed resolution:* keep this decision as written;
  capture the baseline over the carriers that exist; pin `expected`'s
  non-registration as an explicit negative golden so a later stage flipping it
  is deliberate; and settle where the ungraded instance comes from under
  [expected-instance-introduction](#expected-instance-introduction).
- 2026-08-28 — Closed by
  [expected-instance-introduction](#expected-instance-introduction):
  `expected` was registered ungraded first, then the later grade stages
  preserved its existing same-error carrier spelling while adding only the
  previously ill-formed mixed-error territory.
- 2026-10-30 — Residue noted by the libfn comparison
  ([review](review/libfn-comparison.md)). libfn grades only on opt-in: it
  rejects `expected<T, E1>` bound to `expected<U, E2>` unless one side already
  carries a `copack`, on the principle that the algebra never silently
  reinterprets a plain type. This decision joins them implicitly. The accepted
  residue is a user whose two plain error types were meant to unify by
  conversion, and who now deduces an `error_set` where they expected a
  diagnostic. Recorded, not reopened: the choice stands on the
  previously-ill-formed argument above.

---

## error-set-identity

**Question:** Is `error_set` a nominal type or any suitably normalized
structural sum?
**Status:** DECIDED 2026-08-28
**Decided by:** Planning discussion; amended by Steve Downey 2026-08-29.
**Decision:** Nominal. `error_set<Es...>` is its own type: canonicalization
(sorted, deduplicated via type ordering) is a class invariant enforced at
construction; converting constructors encode exactly the `⊆` widenings and
nothing else; the data-facing API is deliberately impoverished **but Regular**
(visitation and membership for `recover`, plus equality and copy/move; not a
variant competitor). May share storage/visit machinery with a structural sum
by composition or private inheritance; the public identity never slices into
the structural world.

**Value-level invariant (amended 2026-08-29, see
[accumulation-evidence](#accumulation-evidence)):** a value holds a *non-empty
witnessed subset* of its grade — for each raised type, at most one witness.
The type says *may raise*; the value says *did raise*, and did-raise is a
subset of may-raise. Storage is per-type slots bounded by |grade|, not a
one-of union: no allocation, constexpr-clean. Equality is "same present set,
and equal witnesses". "Impoverished" was always about not competing with
`variant` — no monostate conveniences, no assignment gymnastics — never about
irregularity.
**Why:** Type as semantics. A sum of types is representation; "the set of
errors this computation may raise" is an interpretation, and interpretations
need names. Nominality makes structural grade detection sound (it conscripts
only the willing) and dissolves the datum-vs-grade ambiguity at the
declaration site: `expected<T, variant<A,B>>` is a value-level sum error,
`expected<T, error_set<A,B>>` is the graded carrier. Having *only* the subset
conversions is the coherence argument compiled into the overload set (sorted
normalization = names-not-positions; inclusions unique). Precedents:
`chrono::duration`, `std::byte` — semantics carried by what the type refuses.
**Log:**
- 2026-08-28 — Adopted.
- 2026-08-29 — ADDITION, made by stage
  [graded-deduction](transpose-grading-plan.md#graded-deduction); flag if
  unwanted. `error_set_of` gained a defaulted `operator==`, which the
  impoverished-API list (visitation, membership) did not enumerate. *Reason:*
  `std::expected<T,E>` compares equal whenever `E` does, so without it
  `expected<T, error_set<...>>` silently loses equality and grading becomes a
  usability regression at precisely the point it claims to be additive. That
  reads as against the spirit of [grading-footprint](#grading-footprint) even
  though its letter does not apply, these types being new. *Assessment:*
  equality on a sum of comparable alternatives is not a step toward competing
  with `variant` — it exposes no alternative, no index, and no storage. It is
  defaulted, so it is deleted rather than ill-formed when an alternative is
  not comparable.
- 2026-08-29 — Ruling (Steve): keep the `operator==`, and amend the decision
  rather than the code. "Impoverished" meant not a variant competitor — no
  monostate conveniences, no assignment gymnastics — not irregular. Regularity
  is table stakes and was already half-present via copy/move. Decision text
  above now reads "impoverished but Regular".
- 2026-08-29 — AMENDMENT at the value level, from
  [accumulation-evidence](#accumulation-evidence): the invariant moves from
  "exactly one alternative" to "at least one", storage from a one-of union to
  per-type slots, and equality to "same present set, equal witnesses". Note
  for whoever reads this slug next: this is the second amendment to it in a
  week, and both times the cause was the same — value semantics left
  underspecified relative to type semantics. Worth suspecting that pattern
  anywhere else the log states a type-level rule without saying what the
  values do.
- 2026-08-29 — `visit` is now PARTIAL, and checked. The witnessed-subset
  amendment made it possible to hold more than one witness, which left `visit`
  with a documented but unenforced precondition and a `to_variant` that
  silently returned the leftmost witness — a dropped error surfacing far from
  its cause. Violation is now a compile error in a constant expression
  (`to_variant` calls a non-constexpr function on that path) and stops the
  program at runtime. `witness_count()` is public so a caller can check rather
  than trip: an unenforceable contract callers cannot inspect is a trap, not a
  contract. Note this is a real narrowing of the surface — `visit` was total
  before the amendment, and `error-set-identity` lists visitation as one of
  the two things the API does offer — so the multi-witness case now has no
  visitation verb at all, only per-type `witness<E>()`. If
  [recover-narrowing](transpose-grading-plan.md#recover-narrowing) wants one,
  that is a question for a new slug rather than an addition to this one.

---

## grade-machinery-home

**Question:** Where does grade machinery live — typeclass surface, or
framework/grade-algebra infrastructure?
**Status:** DECIDED 2026-08-28
**Decided by:** Planning discussion; Stage 9 amendments by Steve Downey 2026-08-30.
**Decision:** Never on the typeclass surface. `grade_of<Ctx>` and
`rebind_grade<Ctx,G>` are framework traits: `grade_of` defaults unregistered
carriers to the ungraded sentinel, and models specialize registered carriers
to model grades. `join`/`bottom`/`subsume` are operations of the grade algebra
(`grade_semilattice` concept), written once, with `error_set` as the shipped
model. Plain-error `std::expected<T, E>` is semantically graded at
`error_set<E>` per [plain-error-grade-reading](#plain-error-grade-reading);
lazy join remains a carrier-spelling rule, not a second grade trait. The CRTP
base carries ap-from-bind and the defaulted `grade_subsume` coercion as
constrained members that SFINAE away silently. Mixing-point bare-operand
lifting lives in the model-dispatched deduction helpers, where an ungraded
operand is lifted to the current model's bottom.
**Why:** Gadget-author ergonomics: registering a kind must stay "a couple of
functions," and duck typing at use sites is a feature to preserve. Invariant:
an instance that knows nothing about grades works verbatim, treated as
uniformly ∅-graded; the monad instance remains *identical to* the applicative
instance because grades ride in deduced return types — there is no separate
graded spelling to diverge into.
**Sentinel:** a typeclass instance that must declare grade participation, or a
second grade-reading trait beside `grade_of`, means the factoring has leaked.
**Log:**
- 2026-08-28 — Adopted.
- 2026-08-28 — Spelling snag found by
  [baseline-capture](transpose-grading-plan.md#baseline-capture): `join` in
  this library already means monadic join. Deferred to
  [grade-operation-spelling](#grade-operation-spelling); does not disturb the
  decision, which is about where the operations live, not what they are
  called.
- 2026-08-30 — Amended by [plain-error-grade-reading](#plain-error-grade-reading) and [grade-model-identity](#grade-model-identity).
  The framework still owns the traits, but the ungraded sentinel is no longer a grade and registered carriers report model grades through the single `grade_of` question.

---

## applicative-objects

**Question:** How do the two applicative structures over one carrier
(short-circuit, accumulating) relate, and which owns bind?
**Status:** DECIDED 2026-08-28
**Decision:** Two distinct NTTP-pinned typeclass objects over the same carrier
and grade algebra. Bind belongs to the short-circuit (monad-derived) object
only; the framework never auto-derives bind for the accumulating object.
Traverse takes an explicit, defaulted applicative-object policy
(see [traverse-policy-surface](#traverse-policy-surface)). Traversal order is
specified normatively: left-to-right.
**Why:** Accumulation has no graded bind — when the first computation failed
there is no value to feed the continuation, so the promised joined grade
cannot be honored; a value-flow obstruction no grade bookkeeping fixes.
Normative order is required because grades are order-blind (∪ commutes) while
short-circuit *values* are order-sensitive (which error is observed first
depends on child order) — the types cannot pin what the wording must.
**Log:**
- 2026-08-28 — Adopted.
- 2026-10-19 — steve-downey/typeclass#19: the accumulating object refused
  `bind` with a `static_assert` in a deduced body. A call got the message,
  but asking was a hard error: `monad_object` of the accumulating object
  instantiated the body while the concept was checked, so an algorithm
  dispatching with `if constexpr (monad_object<P, C>)` failed to compile
  on exactly the policy it is handed. `bind` is now a deleted function,
  `BEMAN_TRANSPOSE_DELETE_WITH_REASON` in `detail/typeclass_base.hpp`
  carrying the message where the language mode has P2573 and dropping it
  otherwise (Clang defines `__cpp_deleted_function` in C++23 mode too, so
  the macro tests `__cplusplus` as well). An operation an object refuses is
  refused as a constraint, so asking is never an error. The member is
  `\omit`ted, and the wording is unchanged. Tests in
  `accumulating_object.test.cpp` replace the hand-verified note there and
  fail against the previous headers.

---

## recover-grade-inference

**Question:** Are grades narrowed by `recover` inferred or annotated at fold
boundaries?
**Status:** DECIDED 2026-08-28
**Decision:** Annotated and checked. `recover` handling {H} takes grade e to
(e ∖ H) ∪ raised; inside recursive folds, inference of the resulting grade is
a least-fixed-point computation on the lattice. The user annotates the
intended grade; the framework verifies. Inference only where no fixpoint is
required.
**Why:** The fixpoint is finite (bounded lattice) but runs as template
recursion — compile-time cost and specification complexity for a rare
construct. Annotate-and-check keeps grade computation a fold of joins.
**Log:**
- 2026-08-28 — Adopted.
- 2026-11-01 — Scoped exception, by
  [generic-closure-at-empty-grade](#generic-closure-at-empty-grade): at the
  empty grade `recover` does not check `HANDLED` against the grade, because
  the grade is empty and the check would reject every annotation. `HANDLED`
  is still annotated and still non-empty; nothing is inferred. Everywhere
  the grade is non-empty the check stands unchanged.

---

## grade-generality

**Question:** How general is the grade algebra — is `error_set` the grade, or
one model of a grade concept?
**Status:** DECIDED 2026-08-28
**Decision:** One model of a concept. The framework layer speaks only grade
vocabulary (`grade_of`, `join`, `subsume`, `bottom`); error vocabulary
(`error_set`, `recover`, ⊆-as-may-raise) is confined to the model layer. A
future algebra is adopted by supplying a `grade_semilattice` model with
decidable type-level canonical forms. Deliberately excluded: non-idempotent
grade monoids (cost, fuel) — fold grades would become runtime-shape-dependent,
forcing indexed data types; fuel is a perpendicular NTTP axis prototyped in
compile-time-scheme, entering (if ever) as a componentwise product of grades,
never through the error door.
**Why:** The three semilattice properties are load-bearing everywhere:
commutative ⇒ order-free grade arithmetic; idempotent ⇒ shape-independent
fold grades (Fix stays ungraded); order-from-join ⇒ canonical, coherent
subsumption. The concept-with-one-shipped-model posture is kept honest by a
second test-only model (see [optional-grade-model](#optional-grade-model) and
stage [law-harness](transpose-grading-plan.md#law-harness)): an abstraction
with one model is renamed, not generic.
**Log:**
- 2026-08-28 — Adopted.
- 2026-08-30 — LEAK-DETECTOR RESULT, from stage [law-harness](transpose-grading-plan.md#law-harness).
  The Boolean semilattice was registered as the promised second model and the full harness run against both.
  Verdict is split, and the split is exactly along the layer boundary this decision draws.
  *Upheld at the algebra and the carrier traits:* `tests/beman/transpose/laws.hpp` includes `grade.hpp` and nothing else from the library, never names `error_set`, `recover`, or `expected`, and both models pass it — so the framework layer really can state and check the semilattice laws without naming its shipped model.
  *Not upheld at the mixing point,* which is the one place the algebra exists for: `grade_join_t` has no callers in `include/` at all, and every graded deduction joins through `detail::joined_error_t` in error vocabulary.
  Filed as [mixing-point-vocabulary](#mixing-point-vocabulary), which is a contradiction of this decision's letter and needs Steve's ruling on whether it re-opens it.
  *A third finding,* smaller but structural, is that the framework and every model each carry their own ∅ and the two are never identified — [bottom-grade-identity](#bottom-grade-identity).
  Nothing was patched: this stage's charter is to log what the second model exposes, not to smooth it.
- 2026-08-30 — REPAIR, by stage [model-dispatched-mixing](transpose-grading-plan.md#model-dispatched-mixing).
  `grade_join_t` now drives expected mixing points and the Boolean model drives an actual mixed deduction, so the leak detector's positive result has been repaired rather than documented around.
- 2026-10-30 — The canonical type-set machinery (`canonical_t`, the sort and
  dedupe over `type_list`) lives in `error_set.hpp` as detail, under the
  model, although it is the half a second model or any other canonical set
  would reuse. Filed as [canonical-set-home](#canonical-set-home).

---

## uniform-form-surface

**Question:** What is the surface for the explicit uniform spelling (the
documented iso from [empty-grade-spelling](#empty-grade-spelling)) —
constructor, named function, or both?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed
answer on 2026-11-01.
**Decision:** A named function, `fallible`, in `error_set.hpp`: on a value
that is not an `expected` it yields `expected<remove_cvref_t<T>, error_set<>>`;
on any `expected` it is the identity, at whatever grade that carries. The
constructor is `std::expected`'s own and remains available by hand. The empty
`error_set_of<>` gains a defaulted, vacuous `operator==`, so the uniform form
compares equal whenever its value does, as the bare value it stands for.
**Why:** Generic code needs one spelling it can apply to an operand that may
or may not already be fallible, which a constructor cannot be. The name says
what the carrier is for; `graded` would be framework vocabulary in the
model's header. Equality is what keeps a graded carrier as usable as an
ungraded one, per [error-set-identity](#error-set-identity).
**Log:**
- 2026-08-28 — Raised during planning.
- 2026-10-30 — The libfn comparison ([review](review/libfn-comparison.md))
  supplies a requirement any answer must meet: generic code must stay
  well-formed at the empty grade, which means the uniform spelling has to be
  reachable from generic code, and the error-side operations on it have to be
  vacuous rather than rejected. Filed as
  [generic-closure-at-empty-grade](#generic-closure-at-empty-grade); the two
  questions are closed together in stage
  [unit-and-closure](transpose-surface-plan.md#unit-and-closure).
- 2026-11-01 — Shipped by that stage: `fallible` and its wording section
  `[transpose.errset.fallible]`, included in the paper after `recover`; the
  grade-model registration got its own section
  `[transpose.errset.model]` at the same time, having ridden in `recover`'s
  fragment before.

---

## datum-entry-point

**Question:** Is an `as_computation`-style explicit entry needed for the rare
"error_set as a datum" author, or does the
[error-set-identity](#error-set-identity) fence make it YAGNI until a
divergence proves otherwise?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** No explicit entry: YAGNI. Reopen if a real divergence shows up.
**Why:** The [error-set-identity](#error-set-identity) fence covers the author
who treats an `error_set` as a datum, and nobody has met a case it does not.
**Log:**
- 2026-08-28 — Raised during planning; default posture is YAGNI.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## traverse-policy-surface

**Question:** How is the traverse applicative-object policy spelled at call
sites — NTTP object parameter or tag type?
**Status:** DECIDED 2026-08-29
**Decision:** The policy is *the existing NTTP-pinned applicative object
itself* — not a new type — passed as a **trailing defaulted value parameter**,
the shape `std::ranges` algorithms use for `comp = {}, proj = {}`. POLICY is
constrained by a concept ("is an applicative object for this carrier"). No tag
types.
The constraint is load-bearing twice over: a stray third argument — someone's
extra container — fails loudly instead of being silently swallowed as a
policy, and it is the enforcement hook at the traverse boundary for the
framework refusing bind-derivation on the accumulating object.
**Why:** An explicit template parameter (`traverse<accumulating>(f, xs)`)
would rule out ever spelling `traverse` as a CPO, since call syntax cannot
supply template arguments to `operator()` — and in a HOF-centric library
`traverse` wants to be passable to other combinators. Working around it by
making `traverse` a variable template of callables breaks the *default* call:
`traverse(f, xs)` becomes `traverse<>(f, xs)`, changing every existing call
site and failing the goldens. So the explicit-template spelling quietly
forecloses the object form; the surface decision would settle a
customization-point question nobody has asked.
The trailing defaulted parameter costs nothing to get this: the objects are
stateless, so type is identity, dispatch is type-directed and constant-folded,
and default call sites are character-identical to today. Composition comes
free — `bind_back(traverse, accumulating)` is the accumulating traverse as a
first-class object, no wrapper lambda. It is also the LEWG-friendliest
precedent to cite, being the ranges convention rather than the
`sort(par, ...)` policy-first one.
Tag types are rejected as a *shadow identity*: `accumulating_t` would be a
second name for a structure that already has a nominal one, the applicative
object itself — precisely what the NTTP-object design exists to prevent.
**Log:**
- 2026-08-28 — Raised during planning.
- 2026-08-29 — Answered: trailing defaulted constrained value parameter, on
  the ranges `comp={}, proj={}` precedent; no tag types. The deciding
  consideration was that an explicit-template spelling forecloses a CPO
  `traverse`.

---

## optional-grade-model

**Question:** Where does the Boolean semilattice model ({⊥,⊤}, the "may-fail
bit") live long-term — test-only leak detector, or shipped as `optional`'s
official grade registration?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** Test-only. `std::optional` is not registered as the Boolean
model's graded carrier, and `grade.test.cpp`'s
`is_ungraded<std::optional<int>>` stands. `optional` and `expected` are
related by [licensed-context-crossings](#licensed-context-crossings), without
a shared lattice. The paper's rationale may still describe the model.
**Why:** Registering it is a public-surface change that the crossing rule
makes unnecessary.
**Log:**
- 2026-08-28 — Raised during planning. Note: shipping it quietly unifies
  optional and expected under one framework and likely belongs in the paper's
  rationale either way.
- 2026-08-30 — The model now EXISTS, test-only, in `tests/beman/transpose/laws.test.cpp`, built by stage [law-harness](transpose-grading-plan.md#law-harness).
  Still open, and deliberately so: the carrier is a purpose-built `Fallible<T>`, not `std::optional`, because registering `std::optional` as a graded carrier would answer this question by fiat — and would contradict `grade.test.cpp`'s `is_ungraded<std::optional<int>>`, which stage [grade-concept](transpose-grading-plan.md#grade-concept) pinned as part of its ∅-default tripwire.
  Two facts for whoever answers this.
  *The price is now measured:* the algebra is ten trivial specializations and slides in cleanly, but the carrier costs four more, all transliterations of `error_set.hpp`'s, and two of the four exist only because of [bottom-grade-identity](#bottom-grade-identity).
  *The benefit is currently unavailable:* per [mixing-point-vocabulary](#mixing-point-vocabulary) a registered algebra is not a usable one, so shipping this today would register `optional` as graded without letting it join with anything.
  Answering yes probably wants that resolved first.
- 2026-08-30 — Superseded by
  [model-dispatched-mixing](transpose-grading-plan.md#model-dispatched-mixing):
  the Boolean model now drives a real mixed deduction, so the "registered but
  not usable" objection above is closed. The question remains open because
  shipping the Boolean model as `optional`'s grade registration is a public
  surface decision, not an implementation-blocker.
- 2026-10-30 — A route to an answer that is not "register `optional` as
  graded": libfn licenses moves between its contexts by the information
  preserved, not by a shared lattice. Filed as
  [licensed-context-crossings](#licensed-context-crossings).
- 2026-11-01 — Advanced by that slug's decision: the Boolean model and the
  error-set model now have a stated crossing rule, so `optional` and
  `expected` can be related without sharing a lattice. What remains open
  here is narrower than before: whether `std::optional` is registered as the
  Boolean model's carrier at all, which is a public-surface decision and not
  needed for the crossing rule to apply to it.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## plain-error-grade-reading

**Question:** What grade does `grade_of<std::expected<T, E>>` report when `E` is a plain error type rather than an `error_set`?
**Status:** DECIDED 2026-08-30
**Decided by:** Steve Downey.
**Decision:** It reports the singleton model grade `error_set<E>`.
This is type-level bookkeeping only: an unmixed pipeline still deduces `std::expected<T, E>`, not `std::expected<T, error_set<E>>`.
Lazy join is a discipline on deduced carrier spellings, not on semantic grade reading.
There is no parallel grade-reading trait; consumers ask `grade_of` once.
**Why:** `std::expected<T, E>` is a registered carrier in the `error_set` family, so reporting the framework's ungraded sentinel would violate [bottom-grade-identity](#bottom-grade-identity), which says `grade_of` yields either ungraded or a model grade.
The singleton reading materializes no new runtime or deduced carrier form; it only lets the framework compute joins in grade vocabulary.
**Log:**
- 2026-08-30 — Raised by the Opus sanity check before [grade-concept](transpose-grading-plan.md#grade-concept), but not given its own slug at the time.
  The grade-concept stage pinned the opposite answer in tests by treating plain-error `expected` as ungraded.
- 2026-08-30 — Stage [model-dispatched-mixing](transpose-grading-plan.md#model-dispatched-mixing) initially tried to route around the tension with a second per-model `mixing_grade` hook.
  Steve stopped that direction: two grade-reading traits would make every consumer know which one lies.
  The repair instead changes `grade_of<std::expected<T, E>>` to the singleton semantic grade and preserves lazy spelling at deduction sites.

---

## grade-model-identity

**Question:** How does the framework know whether two grades belong to the same model?
**Status:** DECIDED 2026-08-30
**Decided by:** Steve Downey.
**Decision:** A public `grade_model<G>` trait maps every model grade to a nominal model tag.
Same-model constraints compare those tags.
The tag carries identity only: joins, bottoms, and subsumption remain operations on grades through `grade_join`, `grade_bottom`, and `grade_subsumes`.
Join-fold and sentinel-lift helpers used by implementation code stay in `detail`.
**Why:** [cross-model-mixing](#cross-model-mixing) needs a way to reject operands from different grade models without inventing a product model.
Nominal model tags are the smallest public vocabulary that expresses that constraint while keeping model operations on the existing grade algebra hooks.
**Log:**
- 2026-08-30 — Added by stage [model-dispatched-mixing](transpose-grading-plan.md#model-dispatched-mixing) under Steve's ruling.
  The aborted `mixing_grade` direction was not kept; the only new public framework hook is model identity.

---

## expected-instance-introduction

**Question:** Where does the *ungraded* `std::expected` applicative/monad
instance come from — its own stage before
[graded-deduction](transpose-grading-plan.md#graded-deduction), or does
grading introduce `expected` to this library already graded?
**Status:** DECIDED 2026-08-28
**Decided by:** Planning discussion; amended by Steve Downey 2026-08-30.
**Decision:** Ungraded first, as its own stage. `std::expected<T,E>` is
registered as an ordinary applicative and monad — one pinned error type per
instance object, so mixing `E1` with `E2` remains ill-formed until
[graded-deduction](transpose-grading-plan.md#graded-deduction) — and folded
into the golden deduction matrix before grade machinery reaches its
deductions. Placed immediately after
[baseline-capture](transpose-grading-plan.md#baseline-capture) as stage
[expected-instance](transpose-grading-plan.md#expected-instance), earlier than
the "before graded-deduction" minimum the question asked for. Amended by
[plain-error-grade-reading](#plain-error-grade-reading): once grade machinery
exists, `grade_of<std::expected<T, E>>` reports the singleton semantic grade;
the ungraded-first before-state is about carrier spelling and typeclass
registration, not the final grade trait answer.
**Why:** Without an ungraded before-state the no-spontaneous-singletons
corollary of [grading-footprint](#grading-footprint) has nothing to be true
*of*: "unmixed pipelines never become `expected<T, error_set<E>>`" would be an
assertion about a type that never existed, unfalsifiable by the goldens that
exist to falsify exactly that. Registering it before
[grade-concept](transpose-grading-plan.md#grade-concept) rather than after
also puts `expected<T,E>` into the matrix before graded deduction can change
its carrier spelling, which is the hard case the no-spontaneous-singletons
corollary needs. Keeping one error type per instance object is what holds the
previously-ill-formed territory closed until
[graded-deduction](transpose-grading-plan.md#graded-deduction) opens it
deliberately.
**Log:**
- 2026-08-28 — Raised by stage
  [baseline-capture](transpose-grading-plan.md#baseline-capture). No stage in
  the plan registers `expected` at all, graded or otherwise, yet
  [graded-deduction](transpose-grading-plan.md#graded-deduction) and
  [recover-narrowing](transpose-grading-plan.md#recover-narrowing) both assume
  the carrier is present. Two consequences worth weighing before answering.
  *First,* sequencing: only an ungraded-first introduction gives the
  no-spontaneous-singletons corollary of
  [grading-footprint](#grading-footprint) something to be true *of* — with no
  ungraded `expected<T,E>` ever in the library, "unmixed pipelines never
  become `expected<T, error_set<E>>`" has no before-state to preserve and
  degrades from a compatibility guarantee into an assertion about a type that
  never existed. *Second,* `pure`: an `expected` instance can only name an
  error type by taking it from the pinned instance object, so the ∅ grade has
  no `pure` of its own — which is exactly the bare-value promotion that stage
  [crtp-absorption](transpose-grading-plan.md#crtp-absorption) absorbs, and it
  arrives earlier than the plan's ordering suggests.
- 2026-08-28 — Answered: ungraded first, as a new stage placed directly after
  baseline-capture. Divergence closed; work resumed.
- 2026-08-30 — Amended by [plain-error-grade-reading](#plain-error-grade-reading).
  The original "ungraded first" answer remains true for the staged
  introduction and the deduced carrier spellings, but not for the final
  semantic `grade_of` reading after grade machinery is installed.

---

## grade-operation-spelling

**Question:** How are the grade-algebra operations spelled, given that `join`
in this library already means monadic join?
**Status:** DECIDED 2026-08-28
**Decided by:** Planning discussion; amended by Steve Downey 2026-08-30.
**Decision:** `grade_`-prefixed operations — `grade_join`, `grade_bottom`,
the order predicate `grade_subsumes`, and the carrier coercion
`grade_subsume`. Monadic `join` keeps its name unqualified and unchanged.
**Why:** This is the library's own established shape one level up:
`monoid_combine` and `monoid_identity` are free verbs dispatching to
`Monoid<T>`, and the grade semilattice is the same kind of object. It keeps
the free-verb surface every other operation in the library presents, keeps
lookup static and explicit per the typeclass-object invariants in
`detail/typeclass_base.hpp`, and resolves the collision without introducing a
namespace level the library does not otherwise use. The prefix also reads
correctly at the call site, where the operand is a grade and not a monad.
**Log:**
- 2026-08-28 — Raised by the vocabulary audit of stage
  [baseline-capture](transpose-grading-plan.md#baseline-capture)
  ([baseline-vocabulary-audit.md](baseline-vocabulary-audit.md)).
  `beman::transpose::join(MMA&&)` and `Monad::join` are the monadic join,
  `join mma = mma >>= id`; [grade-machinery-home](#grade-machinery-home) gives
  the grade algebra an operation also named `join`, in the same namespace.
  Shallow — a spelling question, not a design one — but cheapest to settle
  before stage [grade-concept](transpose-grading-plan.md#grade-concept) writes
  the name down. Candidates: a nested `grades::` namespace, a `grade_` prefix,
  or members of the `grade_semilattice` model rather than free functions.
  Nothing else collides: `grade`, `semilattice`, `bottom`, `subsume`, and
  `lattice` return zero hits on the public surface.
- 2026-08-28 — Answered: `grade_`-prefixed free verbs, on the
  `monoid_combine` precedent. Divergence closed; work resumed.
- 2026-08-30 — Amended by stage
  [model-dispatched-mixing](transpose-grading-plan.md#model-dispatched-mixing):
  the order question and the value coercion have distinct names.
  `grade_subsumes` is the type-level predicate used in constraints;
  `grade_subsume` is the coercion that re-indexes a carrier at a wider grade.

---

## accumulation-evidence

**Question:** What carries the evidence of *multiple* failures, when the
accumulating applicative object collects every error rather than the first?
**Status:** DECIDED 2026-08-29
**Decision:** The `error_set` value itself, as a **non-empty witnessed subset
of its grade**: for each raised type, one witness value. The grade says "may
raise {A,B}"; the value says "did raise", and did-raise is a subset of
may-raise. Both applicative objects therefore share the carrier exactly as
[applicative-objects](#applicative-objects) states — short-circuit only ever
produces singletons, accumulating combines by witnessed union.
Combining is **left-biased per type**: two A-witnesses keep the first. That is
associative, allocation-free, and deterministic *because*
[applicative-objects](#applicative-objects) already made left-to-right
traversal normative — that decision pays for this one.
Multiplicity loss is real and documented: the second A witness is dropped. The
escape hatch is honest and needs no new machinery — a user who must keep every
witness chooses a collecting error type as their `E`.
**Why:** The alternatives conflated two levels. The grade join is type-level ∪
and is always available, needing no monoid at all; what accumulation needs is
a semigroup on the *evidence*, the value-level record of what did raise.
Requiring `Monoid<E>` on user error types looks for that semigroup in the
wrong place and makes graded accumulation unavailable by construction; its
kernel survives here as "`error_set` supplies the semigroup itself". Making
the accumulating object yield a different carrier was rejected because it
breaks the decided same-carrier premise and makes the result type depend on
the policy, which poisons composition.
The confirming sign that this is the right shape rather than a patch for
accumulation: it makes `recover` compositional. Under one-of semantics,
recovering type A from a value that raised {a,b} has no meaning. Under subset
semantics it is set-difference at both levels — the handler consumes the A
witness, {b} remains an error, empty means success — so the value semantics
and the grade arithmetic become the same operation at two levels.
**Cost:** amends [error-set-identity](#error-set-identity) at the value level:
invariant from "exactly one alternative" to "at least one", storage from a
one-of union to per-type slots (bounded by |grade|, still no allocation, still
constexpr-clean), equality to "same present set, equal witnesses". The
`error_set` shipped by stage
[error-set-type](transpose-grading-plan.md#error-set-type) implements the
one-of form and must be revised before the accumulating object can exist.
**Log:**
- 2026-08-29 — Raised by stage
  [accumulating-object](transpose-grading-plan.md#accumulating-object): the
  plan specified the accumulating object's existence, its grade behaviour, and
  its lawlessness for bind, but never what carries multiple witnesses at the
  value level. The protocol's "question nobody has asked yet" case.
- 2026-08-29 — Answered by Steve.

---

## multi-witness-elimination

**Question:** How is a multi-witness `error_set` value eliminated, now that
`visit` is partial and defined only for the singleton case?
**Status:** DECIDED 2026-08-29, amended 2026-11-01
**Decided by:** Steve Downey.
**Decision:** `visit` stays the one-of eliminator — partial, precondition
checked — and is **not** extended to multi-witness. Multi-witness elimination
is a **static per-type fold over the handled set**. Until 2026-11-01 that fold
was `recover`'s internal mechanism only, fenced until a second client outside
`recover` demonstrated the need. The fence moved on 2026-11-01: two public
verbs ship from the compiled sketch in
[error-set-eliminators-sketch.md](error-set-eliminators-sketch.md), named
`fold_witnesses(errors, init, handler)` and
`collapse<TARGET>(errors_or_expected, handler[, combine])`. `collapse`'s
combine defaults to the left-biased pick of `combined_with`; `collapse` on the
`std::expected` returns the ungraded `std::expected<VALUE, TARGET>`, and a
caller who wants to stay graded names `collapse<error_set<TARGET>>`. The
elimination vocabulary is then `visit`, `recover`, `collapse`,
`fold_witnesses`, and nothing else; the join-of-arms result type of
[heterogeneous-arm-elimination](#heterogeneous-arm-elimination) is not part of
it. Whether `recover` is re-expressed through `fold_witnesses` is left to
stage [set-elimination](transpose-surface-plan.md#set-elimination).
**Why:** No runtime visitation verb is required, because the handled set {H}
is a compile-time type-set. Elimination is a static fold over the grade with
runtime presence filtering: for each E in H, if a witness is present, feed it
to the handler and remove it. That is expressible entirely in the API that
already exists — membership plus `witness<E>()` — so a public eliminator would
be machinery with exactly one caller.
Note also that the option one reaches for instinctively — statically excluding
multi-witness visits — does not exist. *Which* witnesses are present is a
runtime property of the value even though the grade is static, so `visit` is
*inherently* partial under the witnessed-subset amendment of
[error-set-identity](#error-set-identity). The only real choice was between a
checked precondition and a silent leftmost pick, and leftmost is a lie: it
reports "the error" of a value holding two.
This retroactively settles the narrowing logged under
[error-set-identity](#error-set-identity). The absent multi-witness visitation
verb is not a gap awaiting a verb; it is the fence line.
**Log:**
- 2026-08-29 — Raised by the `visit` hardening: making the precondition
  checked left the multi-witness case with no visitation verb at all, and it
  was unclear whether that was a hole or a boundary.
- 2026-08-29 — Answered by Steve, deliberately *before*
  [recover-narrowing](transpose-grading-plan.md#recover-narrowing) starts. The
  answer is forced, and under the fresh-agent-per-stage cadence an agent would
  otherwise hit this wall in its first hour and spend a stop-and-report cycle
  on a question that was never open.
- 2026-10-30 — Challenged by the libfn comparison
  ([review](review/libfn-comparison.md)). The second client this fence waits
  for arrived in libfn's own history: an exhaustive overload-set elimination
  over a canonical sum is the most used operation in that library, and an
  exhaustive `transform_error` is how its users collapse a grade to one error
  type. The witnessed-subset representation makes the eliminator a fold rather
  than a visit, which is the mechanism `recover` already uses internally. Not
  reopened here. The ruling is stage
  [set-elimination](transpose-surface-plan.md#set-elimination) of the surface
  plan, taken together with
  [heterogeneous-arm-elimination](#heterogeneous-arm-elimination), which wants
  the same join-of-arms result type.
- 2026-10-31 — The challenge expanded at Steve's request, so that stage
  [set-elimination](transpose-surface-plan.md#set-elimination) rules on
  named sub-questions. The fence is **not** moved by this entry.
  *What the fence guards.* The decision's premise was that a public
  eliminator would have exactly one caller, `recover`. The challenge is not
  that `recover` is the wrong mechanism. It is that two further callers
  exist and today write the fold by hand. (a) *The boundary collapse:*
  mapping every alternative of a grade to one error type at the edge of a
  graded region, libfn's exhaustive `transform_error`. Today this is
  expressible only by bending `recover`: handle every alternative with a
  handler that returns `std::expected<VALUE, error_set<Common>>` and spells
  `std::unexpected` by hand, so that the grade becomes `{Common}`. The
  capability exists without a spelling, and it goes through the
  value-or-raise return shape of a verb whose name says the opposite of what
  is happening. (b) *The report:* doing something with every present
  witness, as the consumer-story test in `accumulating_object.test.cpp` and
  `graded_gadgets_example.cpp` both do, where the code reads `witness<E>()`
  once per alternative and must be edited whenever the grade grows. The
  fence says this is the whole story for a multi-witness value. Neither
  client is `recover`, and the second is already in the tree.
  *Two joins, not one.* libfn's `apply` solves one problem: the result type
  is the join of the arms, so the arms may be heterogeneous. Its copack is
  one-of, so it never meets a second problem that the witnessed-subset
  amendment under [accumulation-evidence](#accumulation-evidence) creates
  here: a value may hold several witnesses, so an eliminator applied per
  witness yields several results at runtime and must say how they combine.
  The type-level join of arms and the value-level combination of results
  are different operations, and a total eliminator over `error_set` needs
  the second whether or not it has the first. That is the strongest
  argument the fence has, and the 2026-10-30 entry did not state it.
  *The sub-questions a ruling must answer.*
  1. *Multiplicity.* When two witnesses are present and each arm returns a
     result, what is the result of the elimination? The options: a required
     combine on the result (a semigroup, or the left-biased pick `recover`
     already uses, matching `combined_with`); a fold with an explicit
     accumulator and initial value, so that the user names the combine; or a
     per-witness effect with no result, the `for_each` shape. A silent pick
     drops the second result, which is the lie the `visit` precondition
     exists to refuse. A fold is honest, and it is what both clients become
     when written out.
  2. *Heterogeneous arms under multiplicity.* If the arms disagree and the
     result is a sum, two witnesses give two values of possibly different
     alternatives, and no combine exists for that in general. The honest
     answers are to require the arms to agree wherever multiplicity is
     possible, or to make the fold's accumulator the one place a sum meets a
     sum.
  3. *Exhaustiveness.* Checked against the grade, with the `overloaded`
     catch-all's diagnostic naming the unhandled alternative. This is the
     per-type form of the check `std::visit` gives per variant and is not in
     doubt.
  4. *Relation to `recover`.* Whether `recover` is re-expressed through the
     public fold, one mechanism as
     [functor-monad-grounding](#functor-monad-grounding) prefers, or left as
     is with the fold beside it. Re-expression is a refactor with no
     observable change provided the tie-break is preserved.
  *Likely shape if the fence moves.* Two verbs rather than one, because the
  clients differ. A `fold` over present witnesses, taking an initial
  accumulator and an overload set of `(Acc, E) -> Acc` arms exhaustive
  against the grade, for the report. A `collapse` to a single error type,
  whose arms all return `E2` and whose multiplicity rule is the left-biased
  pick `combined_with` uses, for the boundary. `visit` stays partial and
  unchanged. Neither verb needs the join-of-arms result type: `fold`'s arms
  return the accumulator and `collapse`'s return `E2`. The
  [heterogeneous-arm-elimination](#heterogeneous-arm-elimination) mechanism
  is a third thing, over one-of sums, and is the `std::visit` result-type
  problem and nothing else. The 2026-10-30 entry's claim that it and the
  `error_set` eliminator want the same result type is withdrawn.
  *Likely shape if the fence holds.* The consumer story stays as written.
  The boundary collapse is documented as the `recover`-with-raise idiom and
  given a test of its own, since nothing pins it today. The hand-written
  per-witness read is accepted as the cost of the witnessed-subset
  representation and said so in the paper.
  *What would move it.* Either client written a third time in this tree, or
  the boundary-collapse idiom proving unteachable in the paper's
  implementation-experience section. The ruling is Steve's and is taken in
  stage set-elimination.
- 2026-11-01 — Steve asked to see the two verbs before ruling, since the
  library's job is to provide the forms so programmers write less. Sketched,
  compiled against the current `error_set.hpp`, and run:
  [error-set-eliminators-sketch.md](error-set-eliminators-sketch.md). The
  forms are `fold_witnesses(errors, init, handler)` and
  `collapse<TARGET>(errors_or_expected, handler[, combine])`, with the points
  the ruling must settle listed there: the name beside the Foldable family in
  `fold.hpp`, whether `collapse` may default its combine to keep-first, and
  that `collapse` on the `std::expected` leaves the grade. Still not a ruling.
- 2026-11-01 — Answered by Steve: the fence moves, and yes on the sketch's
  three points as written (the names `fold_witnesses` and `collapse` beside
  the Foldable family; `collapse` keeps its keep-first default; `collapse` on
  the `std::expected` leaves the grade). The library's job is to provide the
  forms so that programmers write less. Decision text amended above; the
  original 2026-08-29 Why stands as the record of why the fence existed.
- 2026-11-01 — Shipped by stage
  [set-elimination](transpose-surface-plan.md#set-elimination):
  `fold_witnesses` and `collapse` in `error_set.hpp`, with `keep_first` as
  the named default combine, wording sections `[transpose.errset.fold]` and
  `[transpose.errset.collapse]` included in the paper after `recover`, and
  tests in `error_set.test.cpp` (both witnesses reach the accumulator in
  canonical order; a combine keeps the second; a named target converts; a
  void computation collapses; the single-witness `collapse` agrees with
  `visit`). Sub-question 4 is answered: `recover` is **left as is**. Its fold
  carries two accumulators, the recovered value and the surviving witnesses,
  and threads the unhandled witnesses through `carry_witness`; re-expressing
  that through `fold_witnesses` would mean a tuple accumulator and a second
  pass for the carry, which is more mechanism than it removes. The two folds
  are built from the same two public observers, which is the sharing
  [functor-monad-grounding](#functor-monad-grounding) asks for.

---

## golden-vs-scheduled-assertions

**Question:** How does the golden file separate assertions that must never
change from assertions a named stage is *expected* to flip, and what does
[graded-deduction](transpose-grading-plan.md#graded-deduction)'s tripwire say
about the latter?
**Status:** DECIDED 2026-08-29
**Decided by:** Steve Downey.
**Decision:** Separate translation units, and drop the word "golden" for the
scheduled kind. `baseline_deduction.test.cpp` is golden in full: nothing in it
is scheduled to change, and rule 4 applies to all of it.
`current_state.test.cpp` holds assertions that record what the library does
today at a point the plan intends to move; each block names the stage that
will move it. Editing the latter is ordinary work, editing the former is a
stop-and-ask. graded-deduction's tripwire names the distinction rather than
relying on the reader to infer it.
**Why:** A golden is defined by not changing, so an assertion with a scheduled
flip was never one — the fix is the vocabulary, not an exception to the rule.
Separate files make the distinction structural instead of a matter of reading
a comment carefully: "any golden test changes → STOP" stays literally true,
and the scheduled file is visibly droppable. Splitting first also makes the
block available for red/green: flipping the three negatives to their post-
graded-deduction form fails the build today, which is the failure that stage
is defined to fix.
**Log:**
- 2026-08-28 — Raised by stage
  [expected-instance](transpose-grading-plan.md#expected-instance). That
  stage's deliverable asks for "negative tests pinning the mixed case as still
  ill-formed"; [graded-deduction](transpose-grading-plan.md#graded-deduction)'s
  acceptance requires those same mixed cases to become well-formed and deduce
  `expected<T, error_set<E1,E2>>`. Filed as goldens, they make graded-deduction
  trip its own tripwire — "any golden test changes → STOP" — on assertions its
  charter requires it to reverse.
  *Fixed on the test side:* `baseline_deduction.test.cpp` is now split by
  lifetime rather than polarity. Sections 1–8 are goldens; section 9 is
  SCHEDULED, names graded-deduction as its expiry, and carries paired
  permanent controls so the negatives cannot pass vacuously. The split also
  surfaced a misfiling: `!applicative_registered<int>` is permanent and
  load-bearing — under [empty-grade-spelling](#empty-grade-spelling) promotion
  at ∅ must not arrive by registering bare values — yet it sat under a heading
  reading "what is NOT a context today", beside two pins that were about to
  flip.
  *Unresolved, and Steve's call:* graded-deduction's tripwire still says any
  golden change stops the stage, with no mention of a scheduled block.
  Amending a tripwire is what rule 4 forbids and rule 5 reserves, so the plan
  is deliberately left untouched. Options: amend the tripwire to name the
  licensed exception; move the scheduled block to its own file so "golden
  file" stays literally true; or drop the mixed-case negatives from stage 1
  and let graded-deduction assert only the positives.
- 2026-08-29 — Answered: combine the first two — rename away from "golden"
  AND split into `current_state.test.cpp`. Done before graded-deduction
  starts, so the block can be driven red first: the three negatives flipped
  to their post-stage form fail the build at this commit. Divergence closed.
- 2026-08-30 — Narrow ruling by Steve, logged during grading-fidelity
  remediation: after a scheduled block has expired, a stage may append that
  block's positive post-stage form to the golden file only when no existing
  golden assertion is weakened or edited. This retroactively licenses the
  Stage 5 shape; it is not permission to change established golden coverage.

---

## bottom-grade-identity

**Question:** Is the framework's `unit_grade` the same ∅ as a model's
`grade_bottom_t<G>`, or a second bottom sitting below every model's?
**Status:** DECIDED 2026-08-30
**Decided by:** Steve Downey.
**Decision:** The framework ∅ is a pure sentinel, not a grade in any model lattice and not a carrier-bearing bottom.
`grade_of` yields either that ungraded sentinel or a model grade.
Bottoms exist only per model, such as `error_set<>` and `never_fails`.
Promotion is where the sentinel and a model meet: an ungraded operand entering a mixing point lifts to that mixing point's model bottom.
One sentinel, N bottoms, zero duplication.
**Why:** Bare `T` is the unit fiber of every graded family simultaneously, so materializing a framework bottom as if it were a grade with carrier machinery creates a shadow model.
The Boolean model exposed that duplication by forcing the framework bottom and model bottoms to be compared outside the shipped `error_set` vocabulary.
**Log:**
- 2026-08-30 — Raised by stage [law-harness](transpose-grading-plan.md#law-harness).
  Registering the Boolean semilattice as a second model made visible something the shipped model alone hid: the framework and every model each carry their own ∅, and nothing identifies them.
  Each fact below was confirmed by a negative control — invert or delete it, watch the build break, restore.
  * They are DISTINCT TYPES, and STRICTLY ORDERED.
    `unit_grade` and `error_set<>` are not the same type; `grade_subsumes_v<unit_grade, error_set<>>` is true and `grade_subsumes_v<error_set<>, unit_grade>` is false.
    So the framework's ∅ sits strictly BELOW the model's ∅ in the order the framework itself computes.
    A bounded join-semilattice has one bottom; what is registered is the model's lattice with a second bottom glued underneath.
    Everything stays internally consistent — order-from-join is satisfied in both directions — which is why no earlier stage tripped on it.
  * THE ROUND TRIP FAILS AT THE BOTTOM.
    `grade_of_t<rebind_grade_t<T, error_set<>>>` is `unit_grade`, not `error_set<>`, because the ∅ carrier is bare `T` ([empty-grade-spelling](#empty-grade-spelling)) and bare `T` reports the framework's ∅.
    The harness states the round-trip law with that carve-out written into it; removing the carve-out fails the build, so the carve-out is describing reality rather than being defensive.
  * "RE-INDEX AT ∅" IS TWO DIFFERENT FUNCTIONS.
    `rebind_grade_t<expected<int, error_set<A,B>>, unit_grade>` is `expected<int, error_set<A,B>>` — the framework's default leaves a carrier alone.
    `rebind_grade_t<expected<int, error_set<A,B>>, error_set<>>` is `int` — the model's bottom strips the carrier off.
    Under [empty-grade-spelling](#empty-grade-spelling) the second is what ∅ is supposed to mean, so the framework's single carrier-facing default is the one that is wrong for a graded carrier, and a model can only correct it for its own bottom, never for `unit_grade`.
  * THE COST TO A SECOND MODEL, measured.
    The ALGEBRA is ten trivial specializations (four joins, two bottoms, four order facts) and slides in with no friction at all.
    The CARRIER costs four more — `grade_of` on the carrier, promote-bare at ⊤, do-not-nest at ⊤, and strip-to-bare at ⊥ twice, once from the bare value and once from the carrier — and all four are transliterations of `error_set.hpp`'s, with the carrier's name swapped.
    Deleting any one of them breaks the harness.
    The framework supplies exactly one carrier specialization, `rebind_grade<CONTEXT, unit_grade>`, and it is the only one of the five no model needs.
    Two of the model's four exist purely because its ⊥ is not the framework's ∅.
  * THE FAILURE MODE IS BAD.
    Omitting one of those registrations produces `invalid use of incomplete type 'rebind_grade<...>'` pointing inside `grade.hpp`, with nothing naming the registration that is missing.
  * A SENSOR THE HARNESS NOW CARRIES: "one model, one bottom" — every grade in a sample agrees on `grade_bottom_t`.
    `unit_grade` satisfies `grade_semilattice` yet fails this the moment it is admitted to a model's grade sample, which is the cleanest statement of the problem: the framework's ∅ is a grade that belongs to no model's lattice.

  *Not patched, deliberately.*
  Candidate resolutions, none obviously right.
  (a) Identify them: require `grade_bottom_t<G>` to be `unit_grade` for every model, and models stop declaring a bottom type.
  Smallest, and it lets the framework own carrier-stripping once; but it costs `error_set<>` its standing as a grade while keeping it as the explicit uniform spelling, which reaches [empty-grade-spelling](#empty-grade-spelling) and [uniform-form-surface](#uniform-form-surface).
  (b) Keep them distinct but give the framework a constrained `rebind_grade` at any model's bottom, so stripping is written once.
  (c) Accept the duplication and document it as the price of models owning their own lattice.
  Both halves of the disagreement are now pinned by the harness, so whichever is chosen cannot happen silently.
- 2026-08-30 — Ruling by Steve: choose the sentinel interpretation, not identification and not documented duplication.
  Framework-∅ is the model-less state "not yet in a family"; model bottoms remain model-owned.
  The repair belongs in stage [model-dispatched-mixing](transpose-grading-plan.md#model-dispatched-mixing), where promotion at a mixing point lifts ungraded operands to that point's model bottom.
- 2026-08-30 — Implemented by stage [model-dispatched-mixing](transpose-grading-plan.md#model-dispatched-mixing).
  `unit_grade` no longer models `grade_semilattice`, `rebind_grade<CONTEXT, unit_grade>` no longer exists, and implementation helpers lift the sentinel to the current model's bottom only inside model-dispatched joins.

---

## mixing-point-vocabulary

**Question:** In whose vocabulary is the join at a mixing point computed —
the framework's `grade_join`, or the model's own?
**Status:** DECIDED 2026-08-30
**Decided by:** Steve Downey.
**Decision:** Fix the mixing point rather than documenting around it.
Mixing-point deduction is `rebind_grade<Carrier, grade_join<g1, g2>>`, dispatched through the operands' grade model.
No shipped mixing-point code utters `error_set` outside the model layer.
If an ungraded operand participates in a typed mixing point, it is first lifted to that point's model bottom as decided by [bottom-grade-identity](#bottom-grade-identity).
**Why:** [grade-generality](#grade-generality) says `error_set` is one model of a grade concept, and the Boolean model proved that the current deduction path registers a second algebra without letting it drive the machinery.
The repair must happen while Steve is still the sole client, because after a second client this change would alter meanings rather than only repair an abstraction boundary.
**Log:**
- 2026-08-30 — Raised by stage [law-harness](transpose-grading-plan.md#law-harness), and it is the sharp half of what the second model was put there to detect.
  [grade-generality](#grade-generality) decides that the framework layer speaks only grade vocabulary.
  That holds for the algebra and the carrier traits — see the leak-detector entry logged there.
  It does not hold at the mixing point.
  * `grade_join_t` HAS NO CALLERS.
    Not one, anywhere in `include/`.
    The only framework verb any shipped header consumes is `grade_subsume`, in the defaulted `subsume` member of the two CRTP bases.
    Every join a graded deduction actually performs runs through `detail::joined_error_t` in `expected.hpp`, written end to end in error vocabulary (`error_elements`, `error_set_of_elements`, `error_set<...>`).
    The framework's join verb is registered by the model, asserted by tests, and used by nothing.
  * WHERE THEY AGREE, THEY AGREE BY CONSTRUCTION.
    For two operands that are already graded, the deduced result's grade equals `grade_join_t` of the operand grades.
    That is now pinned as a sensor — but it is agreement, not dispatch, and a second algebra gets no benefit from it.
  * WHERE THEY CANNOT AGREE.
    Lazy join ([grading-footprint](#grading-footprint), no spontaneous singletons) makes `grade_of_t<expected<int, errc>>` equal `unit_grade`.
    So for the bare mixing point the framework's verbs compute ∅ ∨ ∅ = ∅ and predict a bare `int`, while the instance deduces `expected<int, error_set<errc, io_errc>>`.
    The step the instance takes and the grade layer cannot express is LIFTING A BARE ERROR TYPE INTO A SINGLETON SET — which is error vocabulary by definition.
    This is not a bug in either layer; it is the observation that the newly-claimed territory of [grading-footprint](#grading-footprint) is reachable only in the model's language.
  * THE PRACTICAL CONSEQUENCE.
    A second algebra can be REGISTERED but not USED.
    The Boolean model passes every law in the harness and still cannot participate in a graded deduction, because the graded core of `ExpectedApplicativeImpl` produces an `error_set` regardless of which algebra the operands' grades belong to.
    "An abstraction with one model is renamed, not generic" is the test [grade-generality](#grade-generality) set for itself; on this reading the abstraction currently has one model at the layer that matters.

  *Steve's call, and it may re-open a DECIDED entry.*
  Logging rather than stopping is what stage [law-harness](transpose-grading-plan.md#law-harness) instructs for exactly this finding, so the stage completed; but this contradicts the letter of [grade-generality](#grade-generality), which is more than a stage-local divergence.
  *Not patched:* routing the mixing point through `grade_join` needs the grade layer to gain something the ∅ grade currently forbids — either a singleton-lifting operation, or a `grade_of` that reports a singleton for `expected<T,E>`, which [grading-footprint](#grading-footprint) rules out at the deduction level even if not necessarily at the trait level.
  Either is a design decision, not a stage deliverable.
- 2026-08-30 — Ruling by Steve: this is a design bug with the same root cause as [bottom-grade-identity](#bottom-grade-identity), not an acceptable documented limitation.
  The next stage must make the Boolean model drive an actual mixed deduction before [paper-revision](transpose-grading-plan.md#paper-revision) starts.
- 2026-08-30 — Implemented by stage [model-dispatched-mixing](transpose-grading-plan.md#model-dispatched-mixing).
  The aborted `mixing_grade` direction was removed; mixing deductions use `grade_of`, same-model checks via `grade_model`, and `grade_join_t` folded over operands after lifting only ungraded operands to the current model bottom.

---

## cross-model-mixing

**Question:** May a mixing point combine graded operands from different grade models?
**Status:** DECIDED 2026-08-30
**Decided by:** Steve Downey.
**Decision:** No.
Both graded operands at a mixing point must belong to the same grade model; cross-model mixing is ill-formed by constraint.
Do not build product-of-models machinery.
**Why:** Model-dispatched mixing needs one model to supply the join and bottom-lift vocabulary for the deduction.
A product of grade models is a new semantic feature with no current client, the same YAGNI boundary recorded for fuel and other perpendicular axes in [grade-generality](#grade-generality).
**Log:**
- 2026-08-30 — Raised and answered by Steve's ruling on the Stage 8 leak-detector findings.
  The absence of cross-model products is intentional and belongs in the log so the next stage treats it as a constraint, not an oversight.
- 2026-08-30 — Grading-fidelity review found a constraint divergence in
  expected's same-error-plus-bare cores: "bare" meant "not `std::expected`,"
  so a foreign graded carrier could enter the lazy expected path and bypass
  the same-model check. Fixed by making "bare" mean semantic ungraded
  (`grade_of_t<T> == unit_grade`, spelled through `graded_context`) while
  preserving declared-error matching for the unmixed expected spelling.
- 2026-10-30 — This decision forbids mixing at a mixing point. It says
  nothing about a deliberate, named move of one value from one model's
  carrier into another's. That question is
  [licensed-context-crossings](#licensed-context-crossings), which must not
  weaken this one.
- 2026-11-01 — licensed-context-crossings decided; the mixing-point tests
  in `laws.test.cpp` are unchanged by it, as required.

---

## evidence-combine-surface

**Question:** What public surface combines value-level failure evidence for
the accumulating expected applicative object?
**Status:** DECIDED 2026-08-30
**Decided by:** Steve Downey.
**Decision:** There is no generic public `combine_errors`.
The shipped error-set model exposes its native `error_set_combine` operation.
Framework-facing evidence dispatch stays private as
`detail::combine_grade_evidence`, with a left-biased same-type default and
model-specific overloads where needed.
**Why:** Evidence combination is value-level model vocabulary, not a generic
grade-algebra operation. A public generic name would either encode the
shipped model's assumptions as framework API or promise a cross-model
semigroup the grade concept does not require.
**Log:**
- 2026-08-30 — Raised by the grading-fidelity review.
  Stage accumulating-object introduced public `combine_errors`, but the later
  model-dispatched repair moved the only framework fold to
  `detail::combine_grade_evidence`, leaving `combine_errors` and its support
  trait `is_error_set_of_v` as caller-less residue. They were removed; the
  intentional public model-native operation remains `error_set_combine`.

---

## graded-context-role

**Question:** Is `graded_context` the public spelling of
[grading-footprint](#grading-footprint)'s graded/ungraded exclusivity
constraint?
**Status:** DECIDED 2026-08-30
**Decided by:** Steve Downey.
**Decision:** Yes.
`graded_context<C>` means `grade_of_t<C>` is a model grade rather than the
framework's ungraded sentinel. It is public semantic vocabulary, and shipped
mixing-boundary constraints use it to distinguish true ungraded operands from
foreign-model carriers.
**Why:** Structural checks such as "not `std::expected`" or "contains
`error_set`" do not survive multiple grade models. `graded_context` is the
single framework question that matches the sentinel/model split decided by
[bottom-grade-identity](#bottom-grade-identity).
**Log:**
- 2026-08-30 — Raised by the grading-fidelity review after `graded_context`
  was public and tested but unused in shipped headers. The expected
  same-error-plus-bare constraints now make it load-bearing: plain `int`
  remains bare, `expected<T, E>` keeps the declared-error lazy spelling path,
  and `Fallible<T, may_fail>` is rejected at the expected cross-model
  boundary.

---

## wording-generation

**Question:** Where does P3200's normative wording come from, and how does it
reach the paper?
**Status:** DECIDED 2026-09-03
**Decision:** The shipping headers are the wording source.
`beman.specgen` reads each in-scope header on its own and renders mpark/wg21
markdown fragments into `papers/wording/`; `D3200R0.md` splices them with a
per-paper pandoc filter, `papers/filters/transclude.py`, selected by
`papers/defaults.yaml`.
`make wording` regenerates, `make wording-check` is the drift gate, and the
fragments are checked in so the paper builds without specgen installed.
**Why:** Hand-written wording drifts from the reference implementation it
claims to specify, and the drift is invisible until review. Generating it
means the paper cannot describe an operation the code does not have.
Splicing through a per-paper filter keeps the MPark.WG21 subtree unpatched, so
`git subtree pull` costs nothing.
**Consequences:** specgen reads only the main file's declaration/comment
interleave, so each header contributes its own synopsis subclause rather than
there being one `[transpose.syn]`. Marked-up headers declare members in-class
and define them out of line, so that a member's wording is placed by the
definition's lexical position.
**Log:**
- 2026-09-03 — Decided, and the pipeline built for the eight in-scope headers.
- 2026-09-04 — Regenerated against a specgen carrying eight fixes
  (steve-downey/specgen#1 and #3--#8). The generated wording had been wrong in
  ways the old tool could not see, and the checked-in fragments carried every
  one of them: a dozen documented namespace-scope aliases, variable templates
  and concepts rendered as *empty* code blocks with their descriptions
  discarded (#1); `\expos` on a namespace-scope alias was inert, so
  `traverse_context_t` published its underscore spelling rather than
  `traverse-context-t` (#1 follow-up); `\seebelow` on `recover` was inert
  against an explicit trailing return type (#6); and `grade_lifted_into_model`
  published a stray `public:` above a `type` naming an elided private alias,
  which would not compile if copied (#7). Four error-severity findings and
  four synopsis defects were fixed in the markup: the `detail` machinery each
  header declares is now `\omit`ted rather than published as specification
  (#3 made the leak visible by reporting a qualifier wherever its namespace is
  declared, not only in the main file), `error_set`'s canonicalizing
  right-hand side is masked with `\seebelow`, `applicative_eval` gained a
  namespace-scope spelling under
  [wording-visible-internals](#wording-visible-internals), and two
  `// NOLINT` comments stopped rendering into the published `error_set_of`
  synopsis. Two rules this decision imposed are relaxed: an in-class body is
  now spliced out of the synopsis whichever entities it names (#5), and a
  `\rSec` title may wrap across `//` continuation lines (#8).
- 2026-09-04 — Raised while regenerating and filed as
  steve-downey/specgen#18: a documented class or class-template *definition*'s
  own description elements were silently discarded. The `\remarks` on
  `unit_grade` and on `grade_of`, and the `\mandates` and `\remarks` on
  `error_set_of`, appeared in no generated fragment, and the authored
  `\mandates` did not replace the derived one. The silent-drop family #1
  closed for namespace-scope entities, which the #1 backstop missed because a
  definition does produce a synopsis.
- 2026-09-05 — Regenerated against a specgen carrying seven further fixes
  (steve-downey/specgen#18, #20--#24 and #31). #18 is the one that moved this
  paper: all four dropped descriptions now render, and `error_set_of`'s
  authored *Mandates* replaces the derived paragraph, so the canonical-pack
  requirement the class exists to enforce is finally stated in the terms it was
  written in. Nothing else in the wording moved, and no new finding appeared.
  Four of the remaining six fixes address shapes this markup does not have --
  transpose spells every constraint as a trailing requires-clause rather than
  in the template head (#20), defines no member in class (#21), declares no
  deduction guide (#22), and marks no class template `\expos` (#23) -- and #31
  concerns gathered regions. #24 is the one with leverage: bare `\seebelow`
  now masks a namespace-scope variable's type, so `applicative_eval` is
  described as `inline constexpr unspecified applicative_eval;` rather than
  `\omit`ted, and a name the synopsis puts in front of a reader is one the
  reader can now look up. Masking a *reference*-typed variable renders a stray
  `const` and loses a space (steve-downey/specgen#33), so it is declared as a
  forwarding object rather than a forwarding reference.
- 2026-09-06 — Regenerated against a specgen carrying seven more fixes
  (steve-downey/specgen#33--#41 and #47's qualifier normalization). The one
  that matters is #36: `\expos` now reaches a declaration in an included
  header, which reverses
  [wording-visible-internals](#wording-visible-internals) and removes ten
  namespace-scope spellings the pipeline had added to the library. #33 fixed
  the reference mask filed from here, though `applicative_eval` stays a
  forwarding object: it reads as the same thing and there is no reason to churn
  it back. #47 moved nothing, these headers being west-const throughout. Two
  new gaps went the other way and are filed rather than worked around:
  steve-downey/specgen#49, a partial specialization of an `\expos` primary
  rendering its raw name -- visible in `transpose.errset.recover.md`, where
  `is_expected_v`'s specialization sits unrenamed under its own
  `$is-expected-v$` primary -- and steve-downey/specgen#50, `\expos` and
  `\seebelow` not composing on an alias or a concept, which is what would end
  the three exposition-only chains that still name an undeclared helper.
- 2026-09-06 — Rechecked against the next beta (fba1271). Its one functional
  change is steve-downey/specgen#45, which concerns gathered regions this
  pipeline does not use, and the generated wording is byte-identical. Two
  defects found by reading the output rather than by the validator, both filed
  and neither worked around: steve-downey/specgen#56, a class template's
  parameter list keeping `std::` in the synopsis while the next line of the
  same code block drops it -- visible in `transpose.array.syn.md` against
  `transpose.array.tuple.md` -- and steve-downey/specgen#57, the `--paper`
  paragraph-number placeholders restarting at `x` in every wording block, which
  gives `[transpose.grade.syn]` nine paragraphs all numbered `x`. Spelling
  `size_t` unqualified in `array.hpp` would silence the first, and that is the
  edit [wording-visible-internals](#wording-visible-internals) now refuses to
  make: the specification does not get to change the library to suit itself.

- 2026-09-06 — Regenerated against the beta that closes every issue filed from
  here (steve-downey/specgen#48--#50, #56, #57). All four defects this paper
  carried are gone: the `[x]` placeholders now run ascending across a whole
  subclause, so `[transpose.grade.syn]`'s nine paragraphs are `x` through
  `x+8` rather than nine `x`s; `ArrayApplicativeImpl`'s head reads
  `template<class T, size_t N>`; and `is_expected_v`'s specialization renders
  under its primary's exposition name.
  The markup adapts to two of them rather than only benefiting. #49 lets a
  specialization follow its `\expos` primary, so the two-case helpers
  `carrier_value` and `mixes_with_model_impl` are exposed whole instead of
  `\omit`ted whole -- an exposition-only primary and the specialization
  carrying the real case, which is what such a helper looks like in the draft.
  #50 lets `\seebelow` mask an alias's definition under `\expos`, which ends
  the one chain that does not terminate usefully: `mixed_result_t` now renders
  `= see below` rather than opening four levels of grade-algebra plumbing to
  say one thing about a return type. **No raw implementation name reaches the
  wording any more**, and every exposition-only name in the document is
  declared in it -- the residue this log recorded on 2026-09-05 is closed.
  One cosmetic defect remains, filed as steve-downey/specgen#67: an
  exposition-only rename does not re-flow a continuation line, so the second
  line of `mixes-with-model`'s definition sits nine columns short of its
  arguments.

- 2026-11-30 — Regenerated with specgen 0.58.0, up from 0.21.1. The
  normative text is unchanged. The output changed in four ways:
  - A requires-clause that an item states as *Constraints* no longer appears
    in the synopsis, so each constraint is stated once.
    `derive_traversable`'s members lost the visible clauses this way.
  - Plain `//` implementation comments inside a class body no longer reach
    the synopsis (`derive_traversable`'s "Alternate-core" note,
    the `HANDLER &` note in `handler_result_of`).
  - Code is reflowed for a `\small` listing font. Each fragment now carries
    the raw-LaTeX group that sets that font.
  - `std::forward` and `std::move` keep their qualifier, as in the draft.

  Two changes were needed in this repo. First, the mpark backend no longer
  writes the old `{- .sref}` spelling for proposed stable names: every
  heading came out as `.sref`, and mpark/wg21 warned about all of them. The
  render now passes `--new-root transpose`. Second, the render passes
  `--warnings-as-errors`, since it produces no warnings.
  The new drift validator printed 45 notes, one for each derived conjunct
  that it could not find in the authored *Constraints* or *Mandates* prose.
  Each one was checked against its prose and claimed with `\covers`, so the
  render now prints only the `to_variant` note. A claim must stay on one
  line, so the `.clang-format` files exempt `//! \covers` lines from comment
  reflow.
  One cosmetic defect remains, filed as steve-downey/specgen#481: the formatter wraps
  a trailing `// exposition only` onto a second line when the declaration is
  long (`$recover-return-t$` in `transpose.errset.lattice.md`,
  `$collapse-nothrow$` in `transpose.errset.recover.md`).
  Checking this regeneration also turned up an older leak that validation
  never reported: five of `recover`'s `detail` helpers are rendered as public
  `std::` names in `transpose.errset.lattice.md`, so the 2026-09-06 entry's
  claim that "no raw implementation name reaches the wording any more" does
  not hold for them. Filed as steve-downey/typeclass#57, with the tool gap as
  steve-downey/specgen#482.

---

## wording-visible-internals

**Question:** specgen refuses to render a declaration that carries a
`beman::transpose::detail` qualifier. What gives way -- the header layout, or
the wording?
**Status:** DECIDED 2026-09-03; reversed 2026-09-05
**Decision:** The wording. A `detail` entity that appears in a *declaration*
the specification shows -- a constraint, a template-parameter default, or a
trailing return type -- is marked `\expos` where it is defined, and its uses
render as the exposition-only spelling. The header layout is unchanged and the
namespace is not widened. Machinery below an exposition-only entity is
`\omit`ted. Bodies keep their `detail` spellings, because a body specgen does
not render cannot leak.
The original answer was the header layout, and stood while specgen could not
read a marker on an entity it was not specifying; the log records the reversal.
**Why:** A generated specification should not be able to require an edit to
the thing it specifies. Every forwarding spelling was a public name the library
did not want, added to satisfy a tool, and the names were real: they changed
lookup and ADL, and nothing outside the headers ever used them. Marking the
entity where it lives says the same thing to the reader -- the standard has no
`detail` namespace, so a declaration that names one is not specification text
-- and says it without moving anything.
**Consequences:** the following are `\expos` where they are defined, in
`beman::transpose::detail` unless noted. Their uses render as the
exposition-only spelling and no public name is added:
`is_expected_with_error_v`, `bind_result_t`, `all_declare_v`,
`declares_or_bare_v`, `all_declare_or_bare_v`, `carrier_value_t`
(`expected.hpp`); `mixes_with_model`, `mixed_result_t` (`grade.hpp`);
`error_set_is_canonical_v`, `error_set_names_distinct_v`, `recover_return_t`
(`error_set.hpp`); and `applicative_eval`, which stays in `beman::transpose`
under `\seebelow` because the wording describes it rather than only naming it
(`apply.hpp`). `traverse_context_t`, `is_expected_v` and `error_set_has_v` stay
where they are: the first two because the wording shows their declarations, and
`error_set_has_v` because it also answers a language problem -- one spelling of
the membership constraint usable both in class and on an out-of-line
definition, where class scope is not in effect.
Three exposition-only definitions name an entity the document does not declare:
`carrier_value_t` names `carrier_value`, `mixes_with_model` names
`mixes_with_model_impl`, and `mixed_result_t` names `mixed_grade_t`. Each is a
helper whose own definition would drag in more machinery than it settles, and
the marker that would end the chain -- `\seebelow` on an exposition-only alias
-- does not compose yet (steve-downey/specgen#50).
**Log:**
- 2026-09-03 — Raised while marking up `traverse.hpp`. `\verbatim-itemdecl`
  was tried first and emits *both* the authored declaration and the parsed
  one, which is a specgen defect (steve-downey/specgen#4, reproducible in ~15
  lines). `\verbatim-synopsis` has the same defect, and that is the one that
  would have mattered: most of the leakage errors here were on the class
  synopsis, which `\verbatim-itemdecl` does not reach. `\expos` does not
  remove a `detail` qualifier, since the entity is still in `detail`, and
  `\seebelow` masks a return type rather than a constraint, so the entity
  itself has to move or be forwarded. A working `\verbatim-synopsis` plus an
  authored `\constraints` would have avoided every promotion listed above.
- 2026-09-04 — The premise has been superseded and the decision is retained
  anyway. Both verbatim markers now replace the extracted declaration instead
  of duplicating it (steve-downey/specgen#4), and bare `\seebelow` now reaches
  an explicit trailing return type (#6), which alone would cover
  `recover_return_t`, `carrier_value_t`, `bind_result_t` and `mixed_result_t`.
  So the trigger this entry names has fired: masking a constraint in a
  synopsis is now possible. It is not being taken, because the way to take it
  is `\verbatim-synopsis`, and an authored synopsis is a hand-maintained one —
  reintroducing, for exactly the classes most worth generating, the drift
  [wording-generation](#wording-generation) exists to prevent. `\seebelow` is
  being taken where it masks rather than replaces: `error_set`'s
  canonicalizing right-hand side, and `recover`'s trailing return type, whose
  marker had been inert since it was written. Unwinding the remaining
  promotions is a live option and a separate change; the count grew by one
  first, because `applicative_eval` was leaking through a hole in the leakage
  checker (#3) rather than being caught and forwarded like its siblings.
- 2026-09-05 — REVERSED. steve-downey/specgen#36 makes `\expos` reach a
  declaration in an included header, so the marker can be written on the
  `detail` entity itself and its uses render as the exposition-only spelling
  with no qualifier and no finding. That removes the whole reason the header
  had to give way. Ten forwarding spellings are gone -- six deleted from
  `expected.hpp`, three moved back into `detail` in `error_set.hpp`, and
  `carrier_value_t` -- with the uses re-qualified to `detail::`, which is where
  they were before the pipeline existed. Nothing outside the headers referenced
  any of them: the one test that touches this machinery
  (`laws.test.cpp:274-286`) already spelled it `detail::mixes_with_model` and
  `detail::mixed_result_t`. The wording is better for it, not merely no worse:
  a constraint that used to name a bare `all_declare_v` now names
  `$all-declare-v$`, which the same document declares as exposition-only. The
  issue's own commit message names this project's #3 workaround as the thing
  that put the entities out of reach, so the reversal is the report closing its
  own loop.
- 2026-09-05 — One promotion stops being a bare `\omit`. Bare `\seebelow` now
  masks a namespace-scope variable's declared type (steve-downey/specgen#24),
  so `applicative_eval` is described as `inline constexpr unspecified
  applicative_eval;` instead of being omitted. That is a better answer than
  either horn of this question: the synopsis shows the name in `ap`'s
  constraint, and the reader can now find out what it is without the wording
  claiming a type for it. The rest of the list is unchanged -- masking a
  variable does not help a trait whose *value* is the point, and
  `error_set_is_canonical_v` rendered as `unspecified` would be worse than
  omitted.
- 2026-09-08 — `probe_witness` and `probe_witness2` were placed in the main
  namespace by `typeclass-object-concepts` and reached
  `transpose.applicative.syn.md` and `transpose.traversable.syn.md` undeclared:
  they are implementation machinery -- witness callables that let a concept
  check a derived operation's existence for one representative callable,
  never a proof it holds for every callable -- and nothing outside the
  concept definitions ever named them. They now live in `detail` and are
  marked `\expos` where they are defined, and their uses -- inside the
  `applicative_impl`/`applicative_object`/`traversable_impl`/
  `traversable_object` concept bodies themselves, not merely a declaration
  that names them -- render as `$probe-witness$`/`$probe-witness2$` with no
  qualifier and no leakage finding. That the `\expos` marker composes on a
  concept's own requires-expression, not only on a trailing return type or a
  constraint, was the open question this step existed to answer; it does.
  `applicative_value_t` was deliberately left alone as public vocabulary the
  baseline audit lists and `examples/transpose/binary_tree.hpp` uses -- its wording
  problem is the pipeline's, not the library's, and the specification does
  not get to change the library to suit itself. Filed upstream as
  steve-downey/specgen#84 (`--validate` should catch a name that appears in
  generated wording but is declared nowhere in it).

---

## wording-spec-names

**Question:** Are the reference implementation's spellings the ones the
wording should use?
**Status:** DECIDED 2026-10-11, except for the explicit object parameter.
**Decided by:** Steve Downey, 2026-10-11.
**Decision:** Names in the wording are snake_case, by
[proposal-name-case](#proposal-name-case). The lookup variables and CRTP
bases already were, after [lookup-variable-naming](#lookup-variable-naming).
The instance classes the wording shows — `optional_applicative_impl` and
`_map`, and the same pairs for `expected`, accumulating `expected`, `array`
and `vector`'s Traversable — are renamed to snake_case and marked
exposition-only. They describe the instances as if they were built that way;
a program reaches an instance through `applicative<T>` or `traversable<T>` and
never names its class. What a program may rely on is stated instead: each such
object is of a non-final class type that models `semiregular`, which is what
deriving an algorithm object from several instances needs.
The explicit object parameter (`this auto&& self`) in every item declaration
is still open.
**Why:** The wording is the proposal's text, and the instances' class
structure is an implementation choice that a specification should not commit
to. The class-type promise is not optional: the paper's one-namespace argument
rests on inheriting from instances, and `traverse` already value-initializes
an object of the instance's type.
**Log:**
- 2026-09-03 — Recorded when the wording pipeline landed.
- 2026-10-11 — Graduated for names. The ten instance classes renamed and
  marked `\expos`; the class-type promise added to `applicative`,
  `accumulating_applicative` and `traversable`. Rendering them needed a
  specgen fix: an `\expos` class definition was copied into the synopsis as
  written, member bodies, `\omit`ted members and comments included.

---

## monoid-carrier-canonicity

**Question:** Which carriers get a default `Monoid<T>` registration, and
which are named instead?
**Status:** DECIDED 2026-09-07
**Decided by:** Steve Downey, in the typeclass-relationships design
discussion of 2026-09-07, recorded in
`docs/transpose/coordination-worklist-2026-09-07.md`.
**Decision:** A raw carrier gets a default `Monoid<T>` registration only where
one instance is canonical: string and vector concatenation, and `Count`.
Where no instance is so right that any one of them can be the default —
numbers, booleans — the choice is spelled by a named carrier type instead of
a registration on the bare type.
**Why:** Addition and multiplication are both monoids on a number; maximum
and minimum are both monoids on any ordered type; a `bool` carries both
conjunction and disjunction. Registering one of these as `Monoid<int>` or
`Monoid<bool>` makes the library pick for the caller, silently, at every
`fold_map` whose function happens to return that type. Naming the carrier —
`Sum<int>`, `Max<int>`, `Any` — makes the choice something the caller writes
down instead.
**Log:**
- 2026-09-07 — [named-monoid-carriers](../tmp/plan/step-named-monoid-carriers.md)
  added the six named carriers (`Sum`, `Product`, `Max`, `Min`, `Any`, `All`)
  to `monoid.hpp`, and moved `fold.hpp`'s `detail::Any`/`detail::All` onto the
  new public `Any`/`All` so `any_of`/`all_of` exercise them. The carrier set
  is provisional: six because these are what the fold family and the
  worklist named; a consumer needing a seventh (`First`, `Last`, `Endo`)
  extends the set rather than working around it. The bare-numeric
  `Monoid<int|long|size_t>` registrations are still present; removing them is
  the following step,
  [numeric-monoid-defaults](../tmp/plan/step-numeric-monoid-defaults.md).
- 2026-09-07 — [numeric-monoid-defaults](../tmp/plan/step-numeric-monoid-defaults.md)
  removed the three bare-numeric `Monoid<int>`, `Monoid<long>`, and
  `Monoid<std::size_t>` registrations from `monoid.hpp`. The only in-tree
  consumer was `monoid.test.cpp`'s additive-int `TEST_CASE`, migrated to
  `Sum<int>`. The sentinel is a `has_monoid` concept with
  `static_assert(!has_monoid<int>)` (and `long`, `std::size_t`), so a future
  re-registration fails a test instead of silently restoring the old default.
- 2026-09-07 —
  [monad-induced-monoids](../tmp/plan/step-monad-induced-monoids.md) added
  two more induced, named, unregistered carriers, in their own header
  (`induced_monoid.hpp`, not `monoid.hpp`, which knows about no typeclass
  instances): `KleisliEndo<MONAD_OBJECT, A>`, the Kleisli endomorphism
  monoid on `A -> M<A>` arrows (identity `pure`, combine `>=>`), and
  `LiftedMonoid<APPLICATIVE_OBJECT, CONTEXT>`, `F<A>` lifted from a
  `Monoid<A>` through an applicative object (identity `pure(identity_A)`,
  combine `invoke(combine_A, ·, ·)`). Both are registered only on their own
  carrier type; `std::optional<int>` and `std::optional<Sum<int>>` gain no
  `Monoid`. Worth not rediscovering: the categorical statement "a monad is a
  monoid in the category of endofunctors" is inexpressible at `Monoid<T>` —
  its tensor is composition, not product, and its carrier is a type
  constructor, not a type — and `KleisliEndo` is the value-level statement
  that survives that gap, not the categorical statement itself. The Kleisli
  carrier erases its arrow through `std::function`, following
  `detail::LeftFoldProgram` (`fold.hpp`): a monoid's `combine` must return
  what it takes, and a bare lambda type does not close under composition.
  `Monad<Impl>::kleisli`'s derived branch returns a closure that captures
  `self` by reference, so `combine` cannot store the result of
  `MONAD_OBJECT{}.kleisli(...)` directly; it instead stores a lambda that
  constructs its own `MONAD_OBJECT{}` and calls `kleisli` on it in the same
  full expression that invokes the result, keeping the temporary alive for
  exactly as long as it is used.
- 2026-10-07 — The named-carrier half of this decision is superseded by
  [monoid-selection](#monoid-selection): the choice among several monoids on
  one type is now spelled by passing an instance object over the bare type,
  not by wrapping the value in a carrier type. The registration half stands
  unchanged — a bare `int` or `bool` still has no `Monoid<T>` registration,
  and the `has_monoid` sentinels keep failing a test if one returns.
- 2026-10-08 — The six named carriers are removed from `monoid.hpp`;
  `monoid.test.cpp` now also asserts `!has_monoid<bool>`.

## impl-access-through-bases

**Question:** How does a derived member of a typeclass base (`Functor`,
`Applicative`, `Monad`, `Foldable`, `Traversable`) address its `Impl`, given
that `self` is a deducing-this parameter typed as the most-derived class —
which may be a `Map`, a user class, or another typeclass object wrapping this
one?
**Status:** DECIDED 2026-09-07
**Decided by:** Steve, for the half that keeps `protected`: the published
wording is not changed as a side effect of an implementation convenience.
`struct Applicative : protected Impl` and `struct Traversable : protected
Impl` are published wording, appearing verbatim in
`papers/wording/transpose.applicative.syn.md` and
`transpose.traversable.syn.md`, generated from these headers, so the
inheritance keyword itself is out of scope for any refactor. The mechanism
that reaches `Impl` under that constraint is decided by this step, from
compile evidence gathered in the amendment consult's throwaway worktree.
**Decision:** Three parts, all needed by later steps:
- The five bases keep `protected Impl`. Not renegotiable by a later step:
  `Applicative` and `Traversable`'s class heads are published, and changing
  the inheritance changes what D3200R0 proposes.
- Addressing goes through **`impl_of(self)`, a private member of each
  base**, with the const rule shared as `impl_ref_t` in
  `include/beman/transpose/detail/typeclass_base.hpp`. A namespace-scope
  helper cannot perform the conversion, because it is a member or friend of
  nothing, and under protected inheritance only a member of the base that
  owns the `Impl` sub-object may cast to it.
- **A base exposes an operation as its own member, never as a `using
  Impl::op;` re-export, wherever that base may itself be wrapped.** This is
  the half that keeps a two-deep composition (`Functor<SomeMonadMap>`, where
  `SomeMonadMap` is itself built from `Monad<Impl>`) reachable: an external
  call enters the outer base's own member, which hands the inner base's
  member a `self` typed as the `Map` — one level deep, where addressing
  already works. If a later step turns a probing member back into a
  re-export, the deep chain re-forms and the inner base's `impl_of` sees a
  `self` typed as the *outer* wrapper instead of the `Map`, and the cast
  fails: `'X' is an inaccessible base of 'Functor<SomeMap>'`, raised from
  inside the inner base's member.
**Why:** Measured, with the inheritance untouched:
- A namespace-scope helper performing `static_cast<Impl &>(self)` fails
  access control even one level deep — it is a member or friend of nothing,
  and protected base-class accessibility has no clause that walks upward
  into it.
- A member of an *inner* base cannot touch an *outer* object's inherited
  surface at all: `Monad<Impl>` is a base of `Functor<Map>`, not a friend or
  member of it, and base-class accessibility does not walk upward.
- A `using Impl::op;` re-export at the wrapping base fails the two-deep case
  specifically, with `'Probe' is an inaccessible base of 'Outer<InnerMap>'`
  (reproduced directly in
  `tests/beman/transpose/detail/typeclass_base.test.cpp`'s two-deep
  `TEST_CASE`s, which use the own-member shape and pass; the re-export
  failure itself is documented here rather than compiled, since it is a hard
  error rather than a SFINAE-friendly one).
- The full suite is green and unchanged after converting
  `Applicative<Impl>::invoke`, `Applicative<Impl>::ap`, and
  `Monad<Impl>::invoke` from the open-coded `SELF`/`IMPL_BASE` cast to
  `impl_of(self)` — same probes, same derivations, same passing count
  (119, then 124 with this step's five added `TEST_CASE`s exercising the
  mechanism directly).
- The generated wording is byte-identical: `scripts/gen-wording.sh` produced
  a diff against only the four fragments already known to drift for
  unrelated reasons (`transpose.errset.recover.md`,
  `transpose.errset.syn.md`, `transpose.expected.syn.md`,
  `transpose.grade.syn.md`); neither `transpose.applicative.syn.md` nor
  `transpose.traversable.syn.md` appears. `impl_of` is `//! \omit`-marked and
  in a trailing private section in `apply.hpp` and `traverse.hpp`, which
  renders as nothing.

A trailing *requires-clause* is not a complete-class context, so `impl_of`
cannot be named there: `Applicative<Impl>::ap`'s declaration-level
disjunctive `requires`-clause keeps its existing `requires(const Impl &impl)
{ impl.op(...); }` form rather than being rewritten to name `impl_of`.
Member *bodies* are complete-class contexts and use `impl_of(self)` freely;
this split — declaration clauses one way, bodies another — is the shape
every later probing member copies.

**Provisional:** the cast is repeated in five classes rather than shared.
What would justify sharing it is a language change that lets a non-member
perform the conversion, or a base gaining genuinely private state, which no
typeclass object has today — every one of them is stateless and empty. What
is not repeated is the const propagation, which lives once in `impl_ref_t`.
**Log:**
- 2026-09-07 — [impl-probe-helper](../tmp/plan/step-impl-probe-helper.md)
  added `impl_ref_t` to `detail/typeclass_base.hpp` and a private `impl_of`
  to each of `Functor`, `Applicative`, `Monad`, `Foldable`, `Traversable`,
  then converted the three existing native-`Impl` probes
  (`Applicative<Impl>::invoke`, `Applicative<Impl>::ap`,
  `Monad<Impl>::invoke`) to call through it. Pure refactor: no other member
  gained a probe, no `: protected Impl` changed, no `using Impl::op;`
  re-export changed. The own-member rule (this decision's third part) is
  applied to a real member for the first time by
  [monad-fmap-basis](../tmp/plan/step-monad-fmap-basis.md), the next step.

## functor-monad-grounding

**Question:** How does a type with a `Monad` instance and no separate
`Functor` registration obtain its `fmap`, given that `fmap f x == bind(x,
pure . f)` is a theorem rather than a coincidence?
**Status:** DECIDED 2026-09-07
**Decided by:** the design, applied by
[monad-fmap-basis](../tmp/plan/step-monad-fmap-basis.md).
**Decision:** Structurally, not by a superclass constraint. `Monad<Impl>`
provides the Functor **basis** operation, `fmap`, derived as `bind(ma, pure .
f)` with native preference for an `Impl::fmap` when the instance supplies
one. The full Functor instance is then spelled at the registration or call
site as `Functor<SomeMonadMap>{}` — no adapter type, no nominal wrapper
requirement. The CRTP base is the adapter.

**Monad grows only the basis operations of the classes it can ground, never
their derived operations.** `replace` stays on `Functor<>` and is reached
through the layered instance, not duplicated onto `Monad`. This is what
keeps a monad-grounded instance tracking Functor's derived surface instead
of forking from it as that surface gains operations.

**Why:** Conformance in this library is structural throughout — provide the
operations, claim the laws at the registration site — so a superclass
constraint would be foreign to the rest of the design where a theorem
suffices. Growing only the basis, and never the derived surface, is the rule
that keeps the two typeclasses from drifting: if `Monad` also grew `replace`
directly, a change to `Functor::replace`'s derivation would have to be
mirrored onto `Monad` by hand, and nothing would catch a missed mirror. The
agreement test in `laws.test.cpp` is the sentinel: where a hand-written
`Functor` and a `Monad` coexist on the same carrier (`std::optional`), the
hand-written `fmap` and the Monad-derived one are checked equal, so the
redundancy cannot drift silently.

`fmap`'s `requires`-clause is a disjunction — native `Impl::fmap`, or
`Impl::bind` — spelled in the `Applicative<Impl>::ap` shape from
`apply.hpp`, for the same reason: an unconstrained probing member is
satisfied by substitution alone, so a later deep object concept checking for
`fmap` would find it vacuously present even when neither `Impl` operation
exists. Both branches address `Impl` directly, never `self` — `fmap` and
`bind` are one of the mutually-derivable pairs (`bind` is recoverable from
`join` + `fmap`) that `apply.hpp`'s cycle discipline exists to keep from
recursing into each other, and generalizing Impl-direction to other members
is out of scope for this decision.
**Log:**
- 2026-09-07 — [monad-fmap-basis](../tmp/plan/step-monad-fmap-basis.md) added
  `fmap` to `Monad<Impl>` and converted `Functor<Impl>::fmap` from a `using
  Impl::fmap;` re-export to its own forwarding member — the own-member rule
  from [impl-access-through-bases](#impl-access-through-bases), applied to a
  real member for the first time. That conversion is what makes
  `Functor<OptionalMonadMap<int>>` compile at all: with the re-export, an
  external call landed directly in `Monad<Impl>::fmap` with `self` typed as
  the outer `Functor<...>`, where the protected-inherited `Impl` is
  unreachable (`'OptionalMonadImpl<int>' is an inaccessible base of
  'Functor<OptionalMonadMap<int>>'`); with `Functor` owning the member, the
  call enters `Functor::fmap` first, where the conversion is accessible, and
  hands `Monad<Impl>::fmap` a `self` typed as the `Map` — one level deep,
  where addressing already works. Surfaced along the way: `OptionalMonadImpl
  ::bind` computed its result type only in the body (bare `auto`, `using
  Result = ...std::invoke_result_t<F, const A &>...`), which is exactly the
  non-SFINAE-friendly shape `apply.hpp`'s basis invariant warns against —
  probing it from `fmap`'s disjunctive `requires`-clause with an
  incompatible `F` produced a hard error rather than a clean constraint
  failure. Given a trailing return type (`-> remove_cvref_t<
  std::invoke_result_t<F, const A &>>`), the probe fails cleanly, matching
  the invariant `apply.hpp` already states for `Applicative` impls. Suite
  went from 124 to 131.
- 2026-09-07 — [as-functor-presentation](../tmp/plan/step-as-functor-presentation.md)
  added `Monad<Impl>::as_functor()`, the free presentation member this
  section's decision text forward-pointed to: `Functor<remove_cvref_t<
  decltype(self)>>{}`, constructed fresh at the call site rather than looked
  up. It deliberately does not consult `functor_typeclass<T>` — that
  registered object may be an unrelated optimized instance, and the coherent
  functor here is the one derived from the monad object in hand,
  law-compatible with its `bind` by construction. It is free because every
  typeclass object is stateless and empty (asserted with
  `std::is_empty_v`), and it is optimization-preserving because the derived
  members it exposes already probe `Impl` first: the sentinel test presents
  a monad object whose own `Impl`-equivalent (the Map itself, since
  `Functor<ThisMap>`'s `Impl` is the Map) supplies a native `replace`
  returning a doubled-replacement marker, and asserts `as_functor().replace`
  returns the marker, not the `fmap`-derived answer. Suite went from 154 to
  159.
- 2026-11-01 — The one-off agreement test is generalized by the instance-law
  harness, stage [instance-laws](transpose-surface-plan.md#instance-laws).
  `tests/beman/transpose/laws.hpp` now carries Functor (identity,
  composition), Applicative (identity, homomorphism, interchange,
  composition, each in invoke/pure form and in its n-ary form) and Monad
  (left identity, right identity, associativity) checkers quantified over an
  object and a sample, each law its own `static_assert` message, plus the
  coherence checks that pin every grown or derived operation to its basis:
  `fmap(f, m) == bind(m, pure . f)` (this entry's theorem, as a law),
  `join`/`bind`, the synthesized n-ary `invoke` against nested `bind`, `ap`
  against `invoke(evaluate, ...)`, and `map`/`lift`/`zip_with` against
  `invoke`/`pure`. The agreement itself is `fmap_agrees_with_invoke`, run
  for the hand-written Functor, the Monad-grown `fmap` and the layered
  `derive_functor<OptionalMonadMap>` against the Applicative's unary
  `invoke`. Run in `laws.test.cpp` over `std::optional` and the test
  `Identity` at compile time, and over `std::expected` (both objects; the
  accumulating one takes no monad laws), `std::array` and `zip_list` at
  runtime, because those instances' basis operations are not `constexpr`
  (logged under
  [derived-op-constant-evaluation](#derived-op-constant-evaluation)). The
  probe algebra is string concatenation, not addition: a lawless `pure` that
  leaves a mark is caught by the homomorphism law only because `x + "pure"
  + "f"` and `x + "f" + "pure"` differ.

## derived-op-native-preference

**Question:** How does a derived operation on a typeclass base find a
better native implementation, and what may it address?
**Status:** DECIDED 2026-09-07
**Decided by:** the design, applied by
[functor-monad-derived-probing](../tmp/plan/step-functor-monad-derived-probing.md).
**Decision:** Two parts.
1. Every derived member probes `Impl` for a native version and forwards to
   it when present, deriving otherwise, and carries a disjunctive
   `requires`-clause: native present, or the derivation's own requirement on
   the basis holds.
2. **A derived member's second alternative must name the same expression
   its body's derivation branch evaluates — same receiver, same spelling.**
   An alternative may address `Impl` only if the operation it names is one
   `Impl` is required to supply directly: a hard requirement, or the other
   half of a mutually-derivable pair — `invoke`/`ap`, `fold_map`/
   `fold_right`, `bind`/`join`+`fmap`. Anything the base can *synthesize* is
   addressed through `self`.

`Functor::replace`, `Monad::join`, `Monad::kleisli` and `Monad::ap` all
adopted the shape. `join`/`bind` is one of the mutually-derivable pairs, so
its derivation addresses `impl_of(self).bind(...)` directly, matching
`fmap`'s bind-basis branch; `replace`, `kleisli` and `ap`'s bind + pure
derivation are one-way and keep routing through `self`. `subsume` and
`bind_with` were deliberately left unprobed: `subsume` is grade machinery
defaulted from the algebra, not a derivation over `Impl`, and `bind_with` is
explicit delegation to an object the caller passed — neither has an `Impl`
operation to prefer.

**Not every member has an expressible second alternative.** `kleisli`
returns a function whose body calls `bind` on an argument type ("a") that is
not known until that function is called, so nothing about `f` and `g` can be
checked at `kleisli`'s own instantiation. Its second alternative requires
only what building the composition needs, that `f` and `g` can be moved in,
and the composition's call operator carries the real constraint, on the
`bind` it makes. Where a derivation's continuation is a lambda over an
element only `bind` or `fold_map` knows the type of, the alternative names
the call with a witness that stands in for the lambda, constrained on what
the lambda does with the caller's callable. (Revised 2026-10-18; until then
`kleisli`'s alternative was `true`, and `invoke`'s checked only that `bind`
accepts `FIRST`. See the Log.)

**Why:** The constraint keeps the deep object concept a later step
introduces from being satisfied vacuously by substitution alone, and
restores "missing basis" as a clean constraint failure. The pairs-only rule
keeps `Map`-level shadows at exactly their current reach — broad
Impl-direction would let external calls hit a shadow while internal
derivations skipped it. Hand-rolled objects never touch the bases and are
unaffected.

**Record as provisional:** which pairs are mutually derivable is a fact
about the current basis sets, and admitting an alternate Monad basis would
add one.
**Log:**
- 2026-09-07 —
  [functor-monad-derived-probing](../tmp/plan/step-functor-monad-derived-probing.md)
  converted `Functor::replace` and `Monad::join`/`kleisli`/`ap`/`invoke` to
  the probe-then-derive shape and added preference tests, including one
  per-instantiation test (`Monad::join` native for
  `std::optional<std::optional<int>>` only, falling back for
  `std::optional<std::optional<std::string>>` on the same Map) exercising
  the property a Map-level `using`-declaration could never express. No
  `Map`'s `using`-declarations were removed. Suite went from 131 to 135.
- 2026-09-07 —
  [applicative-derived-probing](../tmp/plan/step-applicative-derived-probing.md)
  converted `Applicative`'s five derived members — `map`, `lift`,
  `zip_with`, `discard_first`, `discard_second` — to the probe-then-derive
  shape, all one-way (`Applicative` has no mutually-derivable pair besides
  `invoke`/`ap`, already converted). This is the first conversion to reach a
  wording-generating header: the `\effects-equiv` markup on all five, which
  renders the body, had to become explicit `\constraints`/`\effects`/
  `\returns` prose in the shape `ap` already uses, since a probing body is
  not specification text. `papers/wording/transpose.applicative.derived.md`
  and `transpose.applicative.syn.md` were regenerated and copied over; the
  five pre-existing drifted fragments (`transpose.errset.obs.md`,
  `transpose.errset.recover.md`, `transpose.errset.syn.md`,
  `transpose.expected.syn.md`, `transpose.grade.syn.md` — one more than this
  step's own file expected, `errset.obs.md` having drifted since) were left
  untouched. `discard_first` and `discard_second` needed a second alternative
  that names a callable, and a lambda-expression cannot be spelled
  identically at both an in-class declaration and its out-of-line
  definition — each occurrence is a distinct, unrelated closure type, so the
  two declarations stop matching. `apply.hpp` gained two small named
  evaluator objects, `discard_first_eval` and `discard_second_eval`, in a
  `\omit`ted nested `detail` namespace, the same role `applicative_eval`
  already plays for `ap`. Traversable's derived members (`for_each`,
  `transpose`, `traverse_with`, `transpose_with`) were deliberately left
  unconverted per this step's file: two are delegation to a caller-supplied
  object rather than derivations over `Impl`, and `traverse.hpp` carries a
  DELIBERATE CONSTRAINT comment that makes widening it a decision rather
  than a chore. Suite went from 135 to 146 (11 added, all in
  `apply.test.cpp`: preference and fallback tests for `map`, `zip_with`,
  `lift`, `discard_first`, `discard_second`, plus one per-instantiation test
  for `map`).
- 2026-09-07 —
  [foldable-derived-probing](../tmp/plan/step-foldable-derived-probing.md)
  converted `Foldable`'s whole surface — `fold_map`/`fold_right` (the third
  mutually-derivable pair) plus the nine one-way derived members (`length`,
  `fold_left`, `combine_all`, `fold`, `any_of`, `all_of`, `empty`,
  `to_vector`, `find_first`) — to the probe-then-derive shape, closing the
  latent `fold_map`/`fold_right` mutual-recursion hazard structurally:
  before this step, a `Map` that omitted a `using`-declaration for one side
  of the pair sent the two derivations into unbounded mutual template
  recursion (each round nesting another `RightFoldProgram`); both
  derivations now address `Impl` directly (`impl_of(self)`), so neither can
  re-enter the other through `self`, and an `Impl` with neither basis fails
  as a clean constraint (its `fold_map`/`fold_right` members do not exist,
  verified with a `has_fold_map` concept the way the library's other
  "does not exist" cases are tested), with a `static_assert` naming both
  acceptable bases as a last-resort message that is unreachable given the
  declaration-level constraint already did the work. `VectorFoldableImpl`
  gained a native `length` (`values.size()`) with **no** edit to
  `VectorFoldableMap` — the ergonomics demonstration this step exists to
  make. One correction to the one-way members' shape, found empirically: the
  seven members deriving directly from `fold_map` (`length`, `fold_left`,
  `combine_all`, `any_of`, `all_of`, `to_vector`, `find_first`) must probe
  `self.fold_map(...)` in their second alternative, not `impl.fold_map(...)`
  — since `fold_map` is now itself conditionally available via either basis,
  the Impl-level shallow check the rest of the codebase uses for one-way
  derivations (`map`, `zip_with`, ... in `apply.hpp`) wrongly excludes an
  `Impl` that only provides `fold_right` + `element_type`; a hazard-Impl test
  calling `to_vector` caught this directly (compiled-away member, not a
  runtime failure). `fold`/`empty`, which derive from `combine_all`/`any_of`
  rather than `fold_map` directly, already needed this `self`-routed shape
  per this step's own file. Two lambda-related GCC/Clang portability notes
  worth carrying forward: a lambda that captures a declaration-level
  parameter (`function`, `predicate`) inside a trailing requires-clause
  fails under GCC (`-Wtemplate-body`, "use of parameter outside function
  body"), and a lambda that captures a local variable inside a `requires{}`
  used in a `static_assert` body fails under the Clang front end the wording
  generator uses ("variable cannot be implicitly captured" / "reference to
  local variable declared in enclosing function") even though GCC accepts
  it; both are fixed the same way, with a non-capturing marker lambda whose
  return-type shape is all the probe needs. `fold.hpp` is not
  wording-generating and stayed that way; `sequence.hpp`'s new native
  `length` is `\omit`ted, confirmed by regenerating and diffing wording —
  only the five pre-existing drifted fragments appear, nothing under
  `transpose.range.*`. Suite went from 146 to 151 (5 added: a native-`length`
  preference test, a per-instantiation `to_vector` test, the hazard test
  exercising a `fold_right` + `element_type` `Impl` through a `Map` with no
  `using`-declaration at all, the `has_fold_map` non-existence test, plus one
  more assertion added to the existing `sequence.hpp` `length` test for
  empty/one-element vectors).
- 2026-09-07 —
  [applicative-ap-only-probing](../tmp/plan/step-applicative-ap-only-probing.md)
  found bullet 2 above stated too broadly for a dual-basis class: `map`,
  `zip_with`, `discard_first` and `discard_second`'s second alternative,
  written by
  [applicative-derived-probing](../tmp/plan/step-applicative-derived-probing.md),
  probed `impl.invoke(...)` while their bodies derive through
  `self.invoke(...)`. For an ap-only `Impl` (`pure` + `ap`, no native
  `invoke`) the body still compiles, through the base's own synthesized
  `invoke`, but the Impl-directed clause is false, so the member silently
  vanished from overload resolution — a regression against the commit
  before that step, invisible because no in-tree `Impl` is ap-only. `lift`
  was unaffected: its second alternative names `pure`, a hard `Impl`
  requirement, so `impl.pure` and `self.pure` cannot disagree. The four
  members' second alternatives were readdressed to `self.invoke(...)`;
  `lift` converted to `self.pure(...)` too, not because it was broken, but
  so clause and body agree everywhere rather than carrying one documented
  exception. `ap` itself is untouched — `invoke`/`ap` is the
  mutually-derivable pair, and both of its alternatives correctly address
  `Impl` directly, which is what closes the derivation cycle.
  `Monad::fmap`'s Impl-directed derivation is a licensed exception distinct
  from both patterns: it is reached only through a wrapping
  `Functor<SomeMonadMap>`, where `self` is the outer `Functor` and the
  inner base's own surface is `protected` and unreachable, so
  `self`-routing is not an option there, and `bind`/`pure` are hard
  requirements, so nothing can vanish. The rider that matters downstream: a
  self-routed probe is only as strong as the constraint on the member it
  names — `self.fold_map(...)` is strong because `Foldable::fold_map` is
  itself constrained, while `self.invoke(...)` is weak, because
  `Applicative<Impl>::invoke` carries no `requires`-clause at all and
  reports a missing basis only through its own body's `static_assert`, by
  design, the GHC-`MINIMAL` message. The four converted members' second
  alternatives are therefore vacuously satisfied for a `Map` with no
  `using Impl::invoke;` re-export — correct, since the class invariant
  already guarantees a complete basis, but no later step may treat those
  clauses as proof that `Impl` itself has one; the strong check belongs on
  `applicative_impl`, over `Impl` directly. Left open: constraining
  `Applicative::invoke` itself would make the probe strong, and was
  deliberately not done here — its ap-derivation runs through
  `detail::terminating_partial` currying and has no spellable
  single-expression probe, which is a design change to a published basis
  member, not a defect fix. `papers/wording/transpose.applicative.derived.md`
  and `transpose.applicative.syn.md` were regenerated and copied over,
  alongside the five pre-existing drifted fragments
  (`transpose.errset.obs.md`, `transpose.errset.recover.md`,
  `transpose.errset.syn.md`, `transpose.expected.syn.md`,
  `transpose.grade.syn.md`), left untouched. Suite went from 151 to 153 (2
  added: an ap-only `Impl`/`Map` exercising the whole derived surface, and
  a `has_map`/`has_zip_with` concept pair proving an inapplicable callable
  still makes `map`/`zip_with` disappear rather than hard-error against the
  shipped invoke-basis object).
- 2026-10-17 — The item left open above turned out to be a defect, not
  only a weak probe. A bug report from the steve-downey/overload project,
  which checks typeclass obligations in Lean, showed it: with an ap-only
  basis, `invoke(not_callable{}, optional<int>{1})` compiled, satisfied a
  `requires`-expression, and returned `optional<terminating_partial<...>>`.
  The cause was the partial inferring its own arity. It invoked as soon as
  the function accepted the bound arguments and otherwise bound one more,
  so a callable that could not take the arguments, or was given too few,
  just produced a half-applied function in the context. Over-application
  differed from native `invoke` too: it applied the unary function's result
  to the next argument. Fixed in three parts. `terminating_partial` now
  takes its arity from the number of arguments `invoke` was given, and its
  saturating call is constrained and spells its result type. A recursive
  trait, `detail::ap_chain_valid`, names each `ap` step's type, which makes
  the derivation probeable after all: the single-expression probe this
  entry said did not exist is a trait over each step, relying on the
  existing rule that every `Impl`'s `ap` is SFINAE-friendly.
  `derive_applicative::invoke` now carries a `requires`-clause: native
  `invoke`, or `detail::invocable_through_ap` (`\expos`), or no basis at
  all. The last alternative keeps the GHC-`MINIMAL` `static_assert`
  reachable for an `Impl` with no basis, now reported as a *Mandates*
  element. Making `invoke` strong makes the four `self.invoke`-routed
  alternatives strong as well. The rider above no longer applies: a
  `has_map` probe on an ap-only `Map` now fails for an inapplicable
  callable. Also fixed: the old non-const extend step moved its bound
  arguments into the next partial, so a context whose `ap` calls one held
  function more than once (a list's cartesian `ap`) gave every call after
  the first a moved-from argument. Extension now copies. No shipped
  instance has an ap-only basis, so no shipped behaviour changes.
  `transpose.applicative.basis.md` and `transpose.applicative.syn.md` were
  regenerated. Three test cases were added in `apply.test.cpp`: an ap-only
  `invoke` rejects wrong-type, under- and over-applied callables (and `map`
  and `zip_with` follow); it agrees with native `invoke` on what it
  accepts; and a vector ap-only instance reuses its bound strings across
  calls. All three fail against the previous header.
- 2026-10-18 — Filed as steve-downey/typeclass#7 (the ap-only defect
  above) and #6 (an invoke-basis `Map` without `using Impl::invoke;` made
  every invalid probe a hard error, since `invoke`'s deduced return type
  instantiated the body). Checking both reproductions against the previous
  entry's fix found two gaps. First, its third alternative, "`Impl` has no
  basis for the first argument's context", is true for any foreign
  argument. A probe passing an `optional<int>`, or an `int`, to a `box`
  object's `invoke` therefore still reached the `static_assert` as a hard
  error. The alternative and its *Mandates* element are removed.
  `invoke` is now constrained the way `Foldable::fold_map` is: native
  basis or derivation, nothing else, with the MINIMAL `static_assert`
  kept as a provably redundant last-resort message. An `Impl` with no
  basis at all now gets "constraints not satisfied", as a Foldable `Impl`
  already does. Second, `invoke_with` (both forms) was unconstrained with a
  deduced return type. That made a probe with a rejected callable a hard
  error even against the shipped `optional` object, where the
  using-declaration convention does not help. Both forms are now
  constrained on the delegate's `invoke` call. The `derive_applicative`
  doc comment now says re-exposing `Impl::invoke` is an optimization, not
  an obligation. That was #6's alternative fix, and it is no longer needed.
  `transpose.applicative.basis.md`, `.delegate.md` and `.syn.md` were
  regenerated. The tests added to `apply.test.cpp`: a template test over
  three `box` instances (invoke basis without the using-declaration,
  invoke basis with it, ap only) that checks the member call, `bt::invoke`
  and `invoke_with` probes are soft for valid, rejected-callable,
  foreign-context and non-context arguments; and an `invoke_with` test
  against the shipped `optional` object. Monad and Traversable have
  public derived members of the same unconstrained, deduced-return shape,
  but they are untested and left for a separate issue.
- 2026-10-18 — That separate issue is steve-downey/typeclass#8, now fixed.
  Probing each member from inside a concept showed hard errors from
  `bind_with`, `for_each`, both `traverse_with` forms, and `transpose` and
  `transpose_with` given a structure that is not theirs. The shipped
  instances' own `traverse` was the root: `vector`'s two overloads and all
  five finger-tree instances were unconstrained, with deduced return types.
  Each instance's `traverse` is now constrained on the function being
  invocable with the element as it will be passed, and on the policy
  satisfying `applicative_object_for` for the context it returns. That is
  the contract `traverse_fn` already imposes, so a direct call and the
  operation object now accept the same things. Each derived member is
  constrained on the call it forwards to, per this entry's rule. `transpose`
  and `transpose_with` now use `std::identity` rather than a lambda, so
  that the constraint can name the same callable the body passes.
  `detail::traversal_argument_t` moved above `derive_traversable` so the
  in-class constraints can name it. `bind_with` is constrained on the
  delegate's `bind`.
  One design change to specified surface: `vector`'s two `traverse`
  overloads (`const vector&` and `vector&&`) are now one, taking `VALUES&&`
  and passing each element as `$traversal-argument-t$<vector_traversable_impl,
  VALUES>`. With two constrained overloads, an rvalue `vector` made both
  viable, so both constraints were checked. Checking the `const&` one asked
  whether the function accepts a `const` element, which for a generic
  lambda over a move-only element instantiates a copy inside the lambda: a
  hard error. `type_requirements.test.cpp`'s move-only traversal caught
  this. One overload asks only about the category the traversal will
  actually pass, and the two identical bodies became one.
  `transpose.range.*` and `transpose.traversable.*` were regenerated. The
  range synopsis renders a lone `;` after the merged declaration's
  `requires`-clause. The header is formatted normally; specgen's reflow
  leaves a clause's deeply nested final line over-width and puts the
  terminator on a line of its own
  ([steve-downey/specgen#157](https://github.com/steve-downey/specgen/issues/157)).
  Tests: vector `traverse` probes in `traverse.test.cpp` (including an
  rvalue-only callable, accepted for an rvalue `vector` and rejected for an
  lvalue one), probes of every derived Traversable member, `bind_with`
  against `bind` in `monad.test.cpp`, and a template test over the five
  finger-tree structures in `finger_tree_traversable.test.cpp`. All fail
  against the previous headers.
- 2026-10-18 — steve-downey/typeclass#12: the remaining derived members
  whose second alternative was weaker than their body. Each checked that
  *some* derivation could run, with a witness that accepts anything, and
  never the caller's callable, so the body then failed inside a lambda.
  - Foldable: `fold_left`, `fold_right`, `any_of`, `all_of` and
    `find_first` probe `fold_map` with witnesses that carry the caller's
    callable (`detail::fold_left_probe_witness` and its siblings), each
    constrained on what its derivation's lambda does with it. Only the fold
    knows the element type, and it deduces it when it calls the witness, so
    the check uses the element as the fold will pass it, for an Impl with or
    without `element_type`. `any_of` and `all_of` declare `-> bool`, so a
    probe never instantiated their bodies: they answered *true* rather than
    failing hard.
  - `fold_map`'s `fold_right` alternative now requires the function to be
    invocable with `const element_type&` and its result to combine into the
    accumulator. That alternative already requires `element_type`, so the
    answer does not depend on whether `Impl::fold_right` checks the callable
    it is given.
  - `fold_left` and `fold_right` now name `std::move(initial_state)` in
    their native alternative, as the body passes it.
  - Monad: `invoke`'s alternative binds `FIRST` with
    `detail::invoke_continuation_probe`, which binds each further argument
    in turn and at the last requires the function to take every element and
    `pure` to take its result. It follows the derived path all the way down,
    as `ap_chain_valid` does for Applicative. `fmap`'s alternative checked
    `bind(ma, function)`, treating the function as a continuation; it now
    binds with a witness for the `pure . function` continuation the body
    uses. It had passed for `optional` only because `optional`'s `bind`
    accepts a continuation that does not return an `optional`
    (steve-downey/typeclass#13).
  - `kleisli`, decided with the issue: the composition is checked when it
    is called, not when it is built. Its alternative was `|| true`; it now
    requires only that `f` and `g` can be moved in, and the returned
    function is `detail::kleisli_composition`, whose call operator is
    constrained on `self.bind(f(a), g)`. So `kleisli(not_callable{},
    not_callable{})` still builds, and calling the result is a soft failure,
    as with `std::bind_front`. The rejected alternative was a form that
    names the argument type (`kleisli<A>(f, g)`), which could be checked
    when built but is new surface.
  The rows for `invoke_with`, `for_each`, `traverse_with` and `bind_with`
  were fixed by steve-downey/typeclass#6 and #8. Neither header is in the
  wording, so nothing was regenerated. Tests: probes of each member in
  `fold.test.cpp`, over a `fold_map` basis (the `vector` instance) and a
  `fold_right` basis, including the operation objects, and of `fmap`,
  `invoke` and `kleisli`'s composition in `monad.test.cpp`. All fail against
  the previous headers.
- 2026-10-19 — steve-downey/typeclass#10 and #11: two shipped instances
  whose own members were constrained on shape only, with deduced return
  types, so a probe instantiated the body and failed hard on a function
  that cannot take the element. `OptionalFunctorImpl::fmap` and
  `VectorFunctorImpl::fmap` now require the function to be invocable with
  `const VALUE_TYPE&` (as `F` and `F&` respectively, as each body invokes
  it). The Maps re-expose those members, which hides
  `derive_functor::fmap`, and dropping the using-declarations instead would
  not have helped: the derived member's constraint calls the same
  unconstrained impl. `array_applicative_impl::invoke` now also requires
  `invocable<FUNCTION&, $element-ref-t$<FIRST>, $element-ref-t$<REST>...>`,
  the call its body makes, so an rvalue operand admits a function that
  takes its elements by rvalue and an lvalue operand does not.
  `transpose.array.*` were regenerated. Tests: probes in
  `functor.test.cpp` and `apply.test.cpp`, which fail against the previous
  headers.
- 2026-10-19 — steve-downey/typeclass#13: `OptionalMonadImpl::bind`
  accepted a continuation `a -> b` where `a -> m b` is meant, returned its
  plain result, and value-initialized one for the empty case, breaking the
  monad laws. `join` inherited it through the same `bind`. It now requires
  the continuation's result to be a `std::optional`, so both fail softly.
  `ExpectedMonadImpl::bind` already required an `expected`: the ungraded
  `bind` one with the same error type, the graded `bind` one whose error
  grade joins with it (`expected<int, string>` bound with a continuation
  returning `expected<int, int>` gives `expected<int, error_set_of<int,
  string>>`, by design). Tests in `monad.test.cpp` fail against the
  previous headers.
- 2026-10-19 — steve-downey/typeclass#18 and #17. A callable that returns
  `void` gives a result that `optional`, `vector`, `array`, `zip_list` and
  `sender` cannot hold, and each of those instances named its context over
  the result (`optional<void>`, `sender<void>`) outside the immediate
  context: a hard error on a probe. Each now requires the result, decayed as
  it decays it, to model `detail::holdable_value` (an object type, not an
  array, destructible), or for `optional`, `detail::optional_holdable_value`,
  which also excludes `nullopt_t` and `in_place_t`. `expected` already
  handled `void`; `std::expected<void, E>` is a type.
  `zip_list`'s and the sender's `invoke` decay-copy the callable. Following
  the Standard's rule for its algorithms ([algorithms.requirements]), a
  member may copy the callable and a caller who needs identity passes
  `std::ref`; what the rule asks of the member is that its constraint state
  the copy, `constructible_from<remove_cvref_t<F>, F>`. Both do now, so a
  move-only lvalue is a soft failure rather than `zip_list`'s hard error or
  the sender's probe that says yes to a call that fails. `zip_list`'s
  `invoke` was not constrained on callability at all; it is now.
  `transpose.applicative.*` and `transpose.array.*` were regenerated. The
  optional *Constraints* text renders `invoke_result_t< FUNCTION&` with a
  stray space, a specgen rendering bug for a line break after `<`
  ([steve-downey/specgen#168](https://github.com/steve-downey/specgen/issues/168)).
  Tests in `apply.test.cpp`, `functor.test.cpp` and `sender.test.cpp` fail
  against the previous headers.

## typeclass-conformance-depth

**Question:** What does a typeclass concept check — the basis, or the full
operation surface?
**Status:** DECIDED 2026-09-07
**Decided by:** the design, applied by
[typeclass-object-concepts](../tmp/plan/step-typeclass-object-concepts.md).
**Decision:** Two concepts, at two depths. The concept for a typeclass
**object** (`functor_object`, `applicative_object`, `monad_object`,
`foldable_object`, `traversable_object`, one per class, carrier-indexed)
checks all operations, basis and derived, with conditionally-available
operations required conditionally and operations templated over an
arbitrary callable probed with one representative witness
(`probe_witness`/`probe_witness2` in `detail/typeclass_base.hpp`). There are
no superclass edges: `monad_object` does not require `functor_object`, and
`traversable_object` does not require a Foldable object — the latter is the
DELIBERATE CONSTRAINT `traverse.hpp` already carried and the former is the
whole point of `as-functor-presentation`, the next step. The restricted
`Impl` concept — the other half, naming only the minimal complete bases — is
`typeclass-impl-concepts`, the step after that.

`traverse.hpp`'s existing `applicative_object_for<POLICY, CONTEXT>` becomes
sugar over `applicative_object`, strengthened with the
`pure`-returns-exactly-`CONTEXT` requirement `traverse`'s policy parameter
needs and `applicative_object` itself does not make (that concept only asks
that `pure` exist, not what it returns).

**Why:** Conformance in this library is structural throughout — a program
may hand-implement a typeclass object without ever touching the CRTP base —
so the previous single object concept, `applicative_object_for`, probed
`pure` alone. It accepted an object with `pure` and nothing else and
deferred the failure to whenever some code written much later first reached
a derived operation, three frames deep inside a template, with a diagnostic
about the wrong thing. The deep concept moves the surprise to the gate and
doubles as the specification's statement of the class's full surface, which
is what a specification wants to say anyway.

Record the two cautions from the step file as part of the decision, not as
footnotes: an unconditional `ap` requirement wrongly rejects the simd
object, and a witness is a witness, not a proof that an operation holds for
every callable.

**Record as provisional:** which operations are conditional, and what
licenses each, is a fact about the current basis sets and the current
shipped instances; a new instance's shape could add one. The witness
instantiation is one representative callable because that suffices for "the
operation is missing entirely"; what would justify revisiting is a failure
mode a single witness cannot see.

**Log:**
- 2026-09-07 — [typeclass-object-concepts](../tmp/plan/step-typeclass-object-concepts.md)
  added the five concepts and found two conditional operations the step
  file's own text did not name, on top of the two (`ap`, `subsume`) it did:
  `Foldable::combine_all`/`fold` fold over the *elements themselves* via the
  identity function, so they need the element type — not a wrapped
  accumulator type — to have a registered `Monoid`; `std::vector<int>` is
  Foldable but `int` carries no `Monoid` since
  [monoid-carrier-canonicity](#monoid-carrier-canonicity), so probing them
  unconditionally on `VectorFoldableMap<int>` is a hard, non-SFINAE error
  (`monoid_v<int>`'s definition needs `Monoid<int>` complete), not a graceful
  constraint failure — confirmed empirically, not assumed. The fix is a
  `detail::has_registered_monoid<VALUE_TYPE>` guard in `fold.hpp`, gating
  `combine_all`/`fold` the same way `ap` and `subsume` are gated elsewhere.
  Symmetrically, `Traversable::transpose`/`transpose_with` are hard-wired to
  `applicative_typeclass<element_type>`, which names no applicative object
  for a structure like `std::vector<int>`; probing them unconditionally is
  the same class of hard error, guarded the same way.
  Also measured directly (see `applicative-ap-only-probing`'s existing
  rider, now confirmed rather than merely asserted): probing an
  unconstrained member like `Applicative<Impl>::invoke` or
  `Monad<Impl>::kleisli` with real, type-compatible arguments against an
  `Impl` that has *no* basis at all is not reliably vacuous — it can be a
  hard, non-SFINAE compile error (the `ap`-derivation's own
  `static_assert` fires during the body instantiation a `requires`-expression
  forces to resolve the deduced return type). The concepts here never rely
  on such a member as basis evidence, and the one negative test that needs a
  "pure and nothing else" object (`applicative_object`'s shallow-gate
  regression) uses a hand-rolled, non-CRTP struct for exactly that reason:
  such an object has no `invoke`/`map`/etc. member at all, so probing it is
  a plain, always-safe name-lookup failure rather than a body instantiation.
  `papers/wording/transpose.applicative.syn.md` and
  `transpose.traversable.syn.md` were regenerated and copied over, alongside
  the five pre-existing drifted fragments left untouched. Suite went from
  153 to 154: one new test executable, `objects`, added to
  `tests/beman/transpose/CMakeLists.txt`.
- 2026-09-07 —
  [typeclass-impl-concepts](../tmp/plan/step-typeclass-impl-concepts.md)
  added the other half: `functor_impl`, `applicative_impl`, `monad_impl`,
  `foldable_impl` and `traversable_impl`, each naming only the minimal
  complete basis its class's CRTP base needs, beside that class's object
  concept. `applicative_impl` admits `pure` with either `invoke` or `ap`;
  `foldable_impl` admits `fold_map` alone or `fold_right` with
  `element_type`; both disjunctions are now sayable in one place instead of
  spread across a `static_assert` message and a comment. `monad_impl`
  admits only `pure` + `bind` — Monad's other complete bases (`pure` +
  `fmap` + `join`, and `pure` + `kleisli`) are deliberately not admitted, a
  recorded contingency and not scheduled work. The sentinel for the whole
  discipline is a paired assertion, present for all five classes in
  `tests/beman/transpose/objects.test.cpp`: an `Impl` supplying only its
  basis satisfies the `Impl` concept and fails the object concept
  (`OptionalFunctorImpl`, `OptionalApplicativeImpl`, `OptionalMonadImpl`,
  `VectorFoldableImpl` and `VectorTraversableImpl` against their object
  concepts). The dual-basis assertion from `applicative-ap-only-probing`
  carries over unchanged in spirit: `ApOnlyImpl` (`pure`+`ap`, no `invoke`)
  and `OptionalApplicativeImpl` (`pure`+`invoke`, no `ap`) both satisfy
  `applicative_impl`, and a local `FoldRightOnlyImpl`
  (`fold_right`+`element_type`, no `fold_map`) alongside the shipped
  `VectorFoldableImpl` (`fold_map`, no `fold_right`) both satisfy
  `foldable_impl`. A basis-less struct with no operations at all fails all
  five.
  `applicative_impl` and `foldable_impl` had to be declared *before* their
  CRTP base (`Applicative`, `Foldable`), not merely beside their object
  concept: each base's `invoke`/`fold_map`/`fold_right` body now names the
  concept in a `static_assert`, so two-phase lookup needs the concept
  visible at the class template's definition point. `functor_impl`,
  `monad_impl` and `traversable_impl` are not referenced from inside their
  bases — `Functor::fmap` has no derivation branch to assert from, and
  `Monad`/`Traversable` already enforce their one basis unconditionally via
  `using`-declarations at the top of the class — so those three stayed
  beside their object concept, after the base.
  `Applicative<Impl>::invoke`'s existing basis `static_assert` (message:
  "Applicative Impl must provide pure and at least one basis…") and
  `Foldable<Impl>::fold_map`/`fold_right`'s existing basis `static_assert`s
  (both already documented as provably redundant given the declaration's
  own constraint, per the comments this step left in place) were replaced
  with the concept-based condition rather than duplicated, per this step's
  file. No new diagnostic site was added for `Functor`, `Monad` or
  `Traversable`, since none of the three has a class-body location where a
  concrete `CONTEXT`/`STRUCTURE` is both known and a derivation-branch body
  already exists to hold the assert.
  `papers/wording/transpose.applicative.syn.md` and
  `transpose.traversable.syn.md` were regenerated and copied over again
  (this step's two new concepts), alongside the five pre-existing drifted
  fragments left untouched. Suite stayed at 154: the additions are
  `static_assert`s in the existing `objects` translation unit.
- 2026-09-19 — `applicative_object_for`'s refinement is now a DISJUNCTION,
  by Steve's ruling under [collect-hook](#collect-hook) part 2. The depth
  principle this entry states is untouched: the policy concept still checks
  the full object surface, and the added alternative is at the same depth as
  the one it sits beside. What changed is that the refinement no longer
  assumes the traversal will perform the pairwise composition it describes —
  an object supplying `collect` performs a different one, and is asked for
  that instead. Read as this entry's own rule, the refinement was checking a
  basis operation's return type for a derivation the object does not use.

---

## lean-model-sync

**Question:** How does a law proved in the Lean model of this design
(steve-downey/lean-graded) become a check on this implementation, and what
did the first such check find?
**Status:** DECIDED 2026-09-10
**Decided by:** Steve, by vendoring; the findings are stage-local
observations from the first run.
**Decision:** The Lean repository exports every proved law with a C++
consequence as one equation in its generated `docs/probe-harness.md`. This
repository discharges that list in ONE translation unit,
`tests/beman/transpose/probe_harness.test.cpp`, one `TEST_CASE` per
equation, named `probe-harness: <Module>.<theorem>` after the Lean theorem
it checks, with a second translation unit (`probe_harness_cross_tu.test.cpp`)
for the one claim a `static_assert` cannot make — that two TUs spelling an
`error_set` pack in different orders agree on the type. The file is a test
deliverable in the sense of `tests/beman/transpose/laws.hpp`: checked by
example at std types, never a registration gate, never included by a
shipped header. A harness verb with no library operation behind it is
recorded in the file as a finding, not approximated.
The Lean repository carries this one as a `git subtree` under
`cpp/transpose/`, unsquashed, so a change made there against the model is
sent back here as ordinary commits. This decision is the first such
send-back.
**Why:** The harness had 58 obligations and nothing ran any of them; the
Lean side had stated, correctly, that "probes green" is this repository's
definition of done and not its own. Discharging them here rather than in a
parallel C++ tree keeps one implementation under test.
**Findings from the first run** (all 56 cases green; three obligations
pinned as negatives instead):
- **`first_error` is not an operation of this carrier.** The model's
  accumulating carrier is a list in source order and its projection to the
  short-circuiting carrier takes the head; `toGraded_traverseK` and
  `toGraded_apK` are equations about that head. Here the accumulating
  object keeps one witness PER TYPE, left-biased, in canonical type order
  ([accumulation-evidence](#accumulation-evidence)), so which kind failed
  first is not recorded and no projection from the accumulated value alone
  recovers the short-circuit result. What holds instead, and is what the
  probes check, is the per-kind consequence: the witness kept for the
  short-circuit error's kind IS that error, and with exactly one failing
  operand the two carriers are equal outright. The Lean side owes the
  per-kind statement over a per-kind carrier; nothing here changes.
- **A composed applicative cannot be a `traverse` policy.** `traverse`
  reads the element type of the context it builds from the context TYPE
  (`applicative_value_t`, the carrier's `value_type`); for a nested
  `expected` that is the inner carrier, not the value the composed
  applicative holds, so a composed policy's `pure` fails
  `applicative_object_for` and the accumulator would be
  `vector<expected<B, H>>`. `traverseComp_eq` is checked against a hand
  fold over the library's own two objects instead. Whether the policy
  surface should let an applicative object declare its value type is an
  open question this does not decide.
- **At the empty grade there is nothing to traverse.** A function
  returning bare `T` is not a context, and the explicit uniform form
  `expected<T, error_set<>>` is a graded context whose re-indexing at its
  own grade is bare `T`, so it fails `applicative_object`'s subsumption
  requirement and `traverse` refuses it. Both refusals follow from
  [empty-grade-spelling](#empty-grade-spelling) and are pinned as negative
  `static_assert`s with a positive control. `traverse_fromEmpty` and
  `traverse_fromEmpty_map` — a no-fail traversal is a transform — are
  therefore not equations this code can get wrong: the only spelling for
  the left side is `std::ranges::transform`.
- Two side conditions the model states (`ap_flip` and `flatten_ap`) were
  confirmed necessary by exhibiting the excluded case as an inequality,
  not merely by checking the included ones.
- `rename_cast` has no residue: a same-set grade cast is type identity.
**Log:**
- 2026-09-10 — First run, 56 cases / 217 assertions green on GCC 15.2,
  C++23. The harness's `first_error`, `traverse` with a composed policy,
  and traversal at the empty grade recorded as above.
- 2026-09-11 — The Lean side answered the `first_error` finding with a
  carrier shaped like this one: `Accum.Kinds`, a value or a nonempty
  sub-grade of kinds, with a one-way projection from its list carrier and
  a theorem (`Kinds.noFirstError`) that no projection back exists. The
  four accumulation cases here are renamed for the theorems they now
  discharge — `Kinds.mem_kindsOf_traverseK`, `Kinds.kindsOf_widen`,
  `Kinds.kindsOf_apK`, `Kinds.toGraded_mem` — and the list-form rows
  carry no C++ equation. Assertions unchanged; the left-bias clause (the
  witness kept for a kind is the leftmost) is still checked here and is
  not yet stated there, pending payload-bearing accumulation.

---

## operand-value-category

**Question:** In what value category does an Applicative object's `invoke`
take its operands, and what may a traversal therefore promise about
complexity and about move-only values?
**Status:** DECIDED 2026-09-11
**Decided by:** Steve, answering the P3200 reference-implementation review.
**Decision:** Every Applicative object this library registers deduces its
operands through forwarding references and passes each held value on with
that operand's own value category. `detail::forward_contained` and
`detail::forward_at` are the two spellings of that. The vector Traversable
hands its accumulated result to each composition as an rvalue. It also opts in
to consuming traversal, so that `transpose(std::move(v))` expresses that
intent through to `function`.

Consuming traversal is an instance capability, not a promise made by every
Traversable. An object declaring `consumes_rvalue_structure = true` presents
the elements of a non-`const`, non-`volatile` rvalue structure as rvalues; an
object that makes no declaration, or any lvalue or cv-qualified rvalue
structure, presents them as `const` lvalues. The default is non-consuming.
Context inference asks the object that will perform the traversal what category
it presents: the registered object for free `traverse`, `self` for `for_each`,
and the supplied map for `traverse_with`.

`transpose`'s Complexity clause is stated in *composition operations* per
element, not in element operations. The element bound is added as a Remark,
conditioned on the applicative object composing an rvalue operand without
duplicating what it holds.
**Why:** With `const&` operands the only thing an accumulation can do is copy
the whole prefix built so far, once per element, so a successful
`transpose(vector<optional<T>>)` over 100 elements performed 5,150 element
copies while the wording promised linear. The same `const&` path made
`transpose(std::move(v))` a copy, so a move-only element type was rejected by
a call that looked like it consumed its argument.

The Complexity clause is split the way it is because the unconditional
element bound is not the algorithm's to promise. A user-supplied applicative
object that composes only `const` lvalues is still a perfectly good one, and
against it the traversal is quadratic in element operations however the
traversal is written. Promising linear regardless would be a guarantee the
generic front door cannot keep; promising nothing would understate what the
registered objects do.
**Consequences:** An applicative object registered by a program need not opt
in -- the test suite's `Identity` instance is deliberately left composing
`const&` operands so that this stays covered -- but only an object that does
opt in gets the linear element bound.

`zip_list` is the one registered object that cannot simply move: a repeating
list's single stored value logically occupies every position, so it is read
once per lane and `forward_zip_list_value_at` copies for exactly that case.
This is not a corner: the seed of any traversal into that context is
`pure(...)`, which *is* a repeating list.
**Log:**
- 2026-09-11 — Decided. Converted `optional`, `expected` (both the
  short-circuiting and the accumulating object), `array`, `simd_lanes`,
  `zip_list` and the demonstration `sender`. The two `expected` homogeneous
  cores moved from matching `const expected<T, ERROR_TYPE>&` by pattern to
  constraining on `all_declare_v`, which keeps them exactly complementary to
  the ungraded-mixed and graded-mixed cores they sit beside. Measured: 5,150
  element copies to 100 for a 100-element `optional` traversal, and the same
  for `expected`; the two-size ratio is what the regression test reads, since
  an absolute bound alone cannot separate a linear implementation with a
  large constant from a quadratic one.
- 2026-09-11 — Extended to the conformance concepts, which had the same
  defect one level up and hid it behind a diagnostic. `applicative_impl` and
  `applicative_object` probed `pure` and `lift` with a `const` lvalue
  element, and `applicative_object` probed `discard_first` and
  `discard_second` with `const` lvalue operands. Those are the two directions
  a value crosses the context boundary -- in through `pure`/`lift`, out
  through the `discard_*` pair -- and neither operation's specification asks
  for a copy. For an element type that can be moved but not copied the probes
  were not merely stricter, they were ill-formed: the derived operations have
  deduced return types, so probing instantiates the body, and a body that
  cannot copy is a hard error rather than an unsatisfied constraint. A
  concept that diagnoses cannot detect. Every probe now reads in the category
  the operation is used in. `applicative_object_for` already probed `pure`
  with an rvalue for its exact-return refinement, so the concept file was
  already inconsistent with itself.

  Two consequences. `applicative_context` had been introduced the same day as
  a narrower stand-in, because `applicative_object` would have rejected the
  consuming traversal added in this same entry; with the probes corrected it
  is exactly `applicative_object` over the looked-up object again, and the
  stand-in is gone. And `traverse_context_t` inferred the context from a
  `const` lvalue element whatever the category of the structure, so the free
  `traverse` could not reach the consuming path that `transpose` could:
  `traverse(identity, std::move(v))` over a move-only element type did not
  compile. It now names `traverse_element_t`, which is the element category
  declared by the registered Traversable object for the structure category it
  receives. That makes explicit the vector instance's consuming behavior
  without imposing it on every Traversable. Without that category agreeing
  with the selected object, the context cannot be inferred before the
  traversal is instantiated.

  Verified on GCC 16 and Clang 23: 241 and 239 tests, the conformance
  concepts satisfied over `optional<unique_ptr<int>>`, and the negative
  detection cases still evaluating false rather than diagnosing.
- 2026-09-22 — Restricted consuming traversal to instances that declare it.
  The default is non-consuming so that persistent structures need not copy
  elements into temporaries merely to manufacture rvalues. Added
  `detail::traversal_argument_t<OBJ, T>` so derived operations infer their
  context from the category of the map that actually performs the walk:
  `self` for `for_each`, and the supplied map for `traverse_with`. Free
  `traverse` specializes the same rule to the registered object. Only an
  unqualified rvalue structure takes the consuming route; `const T&&` and
  `volatile T&&` remain non-consuming. Conformance probes a declaring object
  with an rvalue-only witness, so declaration and implementation cannot
  silently disagree. Verified with consuming `for_each` and `traverse_with`
  probes and a `const T&&` category check on Clang 21.

---

## p2300-front-door-shape

**Question:** Does the proposed Applicative and Traversable surface actually
accommodate `std::execution` (P2300) senders, and what evidence says so?
**Status:** DECIDED 2026-09-11
**Decided by:** Steve, answering the P3200 reference-implementation review.
**Decision:** An Applicative object over genuine senders lives at
`examples/transpose/p2300_adapter.hpp`, written against `bemanproject/execution` and
exercised by `tests/beman/transpose/p2300.test.cpp`. It is opt-in behind
`BEMAN_TRANSPOSE_BUILD_P2300_EVIDENCE`, OFF by default, and lives under
`examples/` rather than `include/` so that nothing an installation of this
library pulls in depends on it.

The demonstration `sender<T>` in `include/beman/transpose/sender.hpp` stays,
and its header comment now says what it does and does not show.
**Why:** The paper's second motivating domain is deferred computation, and the
only evidence for it was a `std::function<T()>` wrapper. That is enough to
show the front door preserves laziness and exercises none of what makes a
P2300 sender a sender. The review was right that the claim could not rest on
it.

The adapter supplies only the `pure` + `invoke` basis, so `map`, `zip_with`
and `lift` in the test are the library's own CRTP derivations running over a
context they were not designed against. Values, laziness, the error channel
and move-only values all compose.
**Consequences:** Writing it established two limits, which are the more
valuable half of the result.

*The vector front door cannot take real senders.* `VectorTraversableImpl::
traverse` accumulates with `accumulated = applicative.invoke(...)`, an
assignment, so the context type must be invariant under composition. It is
for `optional<vector<T>>`. It is not for a real sender: `then(when_all(acc,
elem), f)` names a new type at every step, so a runtime-sized traversal
cannot be written as a loop at all. Transposing a runtime-sized structure of
senders needs a type-erased sender, which `bemanproject/execution` does not
ship. The toy `sender<T>` passes only because `std::function<T()>` is already
type-erased -- the very thing that made it a convenient demonstration is what
hid the limit. Compile-time-sized transposition, the shape `transpose_tuple`
already uses, has no such problem, and that is what the adapter demonstrates.

*An operand must have exactly one value completion.* `when_all` requires it,
so `just_error(...)` and `just_stopped()` cannot be operands. Error
propagation is therefore shown with an operand that can complete with a value
and fails at run time. A claim that "error and stopped completions compose"
would be broader than what holds.

*`when_all` does not sequence its children.* It completes when all of them
have. The Remarks that say contexts "are composed in that same order" can
therefore only be about the order results are assembled into the structure,
not the order in which effects run. A synchronous context makes the two
coincide; a concurrent one cannot, and the wording should not be read as
promising it does.
**Log:**
- 2026-09-11 — Decided and built. Pinned at
  `d24898d7264e74fb723b50d6275a5d05f65ddb20`; the project has no tags.
  Verified with GCC 16 against a local checkout via
  `-DFETCHCONTENT_SOURCE_DIR_EXECUTION=...`; five cases green.
  Two follow-ups are open rather than done. The evidence is not in CI, so it
  can rot: enabling it in one workflow job is the obvious next step. And the
  vcpkg dependency path does not resolve `beman.execution` -- when vcpkg is
  present the Makefile makes the vcpkg toolchain the top-level include, so
  the lockfile provider is not active and the evidence build needs the
  FetchContent path.
- 2026-09-13 — CONTRADICTED IN PART, by stage
  [execution-baseline](transpose-execution-plan.md#execution-baseline), which
  is the first stage of a plan drafted without this entry in view.
  [transpose-execution-plan.md §1](transpose-execution-plan.md#context) states
  that "a survey of every steve-downey repository on 2026-09-11 found no
  implementation over real `std::execution` senders anywhere". That is false
  of this repository on that date: `examples/transpose/p2300_adapter.hpp` and
  `tests/beman/transpose/p2300.test.cpp` are this entry, and they were built
  and ruled on the same day. The survey sentence is a Context claim, not a
  Why, and the plan's load-bearing argument survives it — but three of the
  plan's stage premises do not, and they are recorded here rather than in the
  plan, which is not self-updating (divergence protocol rule 5).
  * STAGE 1'S BASIS ALREADY EXISTS. `P2300ApplicativeImpl` supplies
    `pure(x) = ex::just(x)` and
    `invoke(f, s...) = when_all(s...) | then(f)`, with operands forwarded
    rather than taken by `const&` — which is
    [transpose-execution-plan.md §3](transpose-execution-plan.md#sender-registration)
    stage sender-registration's deliverable 1 second bullet, written and
    green. What that stage genuinely adds is the part this entry deliberately
    did NOT do: the `applicative_typeclass` registration and the
    `applicative_value` reading. The adapter's own header comment says so in
    as many words.
  * THIS ENTRY'S CONSEQUENCES ARE NOW CONTESTED, DELIBERATELY. The paragraph
    above reading "Transposing a runtime-sized structure of senders needs a
    type-erased sender, which `bemanproject/execution` does not ship" is
    exactly what
    [runtime-arity-composition](#runtime-arity-composition) and
    [erasure-boundary](#erasure-boundary) propose to refute, by giving the
    applicative object a native n-ary `collect` whose operation state owns
    *n* children in one allocation. Both readings cannot stand. The
    disagreement is not settled here and must not be settled by argument: it
    is Stage 2's allocation-count tripwire that settles it, and if that
    tripwire fires, this paragraph was right and the plan was wrong. Until
    then the log carries both, flagged, rather than one silently.
  * THE VCPKG TRIPWIRE HAS ALREADY FIRED, AND WAS ALREADY ANSWERED. Stage 0's
    tripwire says "package not found under vcpkg → propose FetchContent,
    wait". Confirmed independently: `vcpkg.json` lists only `catch2`, and the
    lockfile FetchContent path pinned at
    `d24898d7264e74fb723b50d6275a5d05f65ddb20` is what resolves the
    dependency. That is this entry's existing answer, so there is nothing to
    propose and nothing to wait for.
  * THE EVIDENCE STILL IS NOT IN CI. The follow-up this entry left open on
    2026-09-11 is still open on 2026-09-13; nothing in Stage 0 closed it.
- 2026-09-13 — THIS ENTRY STANDS, ruled by Steve the same day, resolving the
  divergence above. **Nothing execution-dependent enters `include/`.** The
  execution plan's stages 1–3 build on `examples/transpose/p2300_adapter.hpp` where it
  lives; `all_of` lands as `examples/transpose/all_of.hpp` under this entry's existing
  `BEMAN_TRANSPOSE_BUILD_P2300_EVIDENCE`, pinned at this entry's existing
  `d24898d`; and the Stage 3 `collect` hook in `sequence.hpp` is the only
  `include/` change the plan makes, staying sender-free. Two addendum entries
  drafted without this one in view are withdrawn as superseded —
  [execution-dependency-shape](#execution-dependency-shape) and
  [demo-sender-fate](#demo-sender-fate) — and the plan's Stage 0
  dependency-wiring deliverable is struck rather than performed, the
  dependency having been wired since 2026-09-11.
  **What remains genuinely contested, and how it gets settled.** This entry's
  Consequences paragraph reading "transposing a runtime-sized structure of
  senders needs a type-erased sender" is NOT ratified by this ruling;
  [runtime-arity-composition](#runtime-arity-composition) and
  [erasure-boundary](#erasure-boundary) are kept, and they say the opposite.
  The standing instruction, from the same ruling: **when Stage 2's
  allocation-count test passes, add a dated Log entry here recording that the
  "needs a type-erased sender" consequence is refuted by a non-erased n-ary
  operation state.** Until that entry exists the paragraph stands as written,
  and a later reader should treat it as the live claim rather than assume the
  plan won by being newer.
- 2026-09-14 — **REFUTED, BY MEASUREMENT.** Stage
  [all-of-algorithm](transpose-execution-plan.md#all-of-algorithm) discharged
  the standing instruction above. This entry's Consequences paragraph reads
  "Transposing a runtime-sized structure of senders needs a type-erased
  sender, which `bemanproject/execution` does not ship." **It does not.** It
  needs a native n-ary composition, and `examples/transpose/all_of.hpp` is one:
  `all_of(std::vector<S>) -> all_of_sender<S>`, an operation state owning
  *n* child operation states constructed in place and never moved.
  The numbers, from `tests/beman/transpose/all_of_allocation.test.cpp` at
  n = 1000: **one** allocation during `connect`, of **32,000 bytes =
  n x sizeof(holder)** with `sizeof(holder) == 32`; **one** further
  allocation during `start`, the result `vector<T>`; **two** in total, the
  second being exactly the one the boundary decision permits.
  `holder` is `{optional<T> value; connect_result_t<S, element_receiver> op;}`
  -- the child's result slot colocated with the child's operation state,
  which is what keeps the budget at one block rather than two. Also
  asserted: `decltype(all_of(v))` is `all_of_sender<S>`, so the type is
  spelled from `S` and nothing is erased; and neither the sender, the
  operation state nor the holder is polymorphic. The header stores no
  callable and includes no `<functional>`.
  Behaviour, green on gcc-debug and llvm-debug and **TSan clean** on the
  concurrent case: results in input order while sixteen children complete on
  their own threads in deliberately reversed order; laziness; the empty and
  one-child cases; a child's error propagating with siblings observing the
  stop request; an external stop reaching the children; a move-only payload.

  **What this does NOT yet show, stated so the refutation is not read wider
  than it is.** `transpose(std::vector<S>)` over a real sender still does not
  work -- the vector Traversable still folds, and teaching it to prefer a
  native `collect` is stage
  [collect-hook](transpose-execution-plan.md#collect-hook)'s deliverable. So
  the second half of this entry's finding, that the vector front door cannot
  take real senders, remains true TODAY, and is now true for a reason that
  has a fix rather than for the reason this entry gave. The first half --
  that the fix must be type erasure -- is what the measurement refutes.
  [runtime-arity-composition](#runtime-arity-composition) and
  [erasure-boundary](#erasure-boundary) are no longer contested; this
  paragraph is.
- 2026-09-19 — **The paragraph above is now answered too, and the whole
  Consequences finding is spent.** Stage
  [collect-hook](transpose-execution-plan.md#collect-hook) taught the vector
  Traversable to prefer a native `collect`, and `transpose(std::vector<S>)`
  over a real P2300 sender works: it returns `all_of_sender<S>`, for a plain
  `just` sender and for an adapted one alike, and a vector of those transposes
  again. Nothing execution-dependent entered `include/`; the one header that
  changed, `sequence.hpp`, names no sender. So the front door reaches real
  senders, by preference rather than by erasure, and neither half of this
  entry's "needs a type-erased sender" consequence survives. What the entry
  got right, and what this does not touch, is everything about WHERE the
  dependency may live: that part of it is untouched and still binding.
  One thing is not fixed and is logged rather than buried: the free
  `traverse`'s policy concept still admits exactly one sender shape. See
  [collect-hook](#collect-hook) part 2, OPEN.

---

## execution-dependency-shape

**Question:** How does `beman.execution` enter the build, and is it required?
**Status:** WITHDRAWN 2026-09-13. Superseded by
[p2300-front-door-shape](#p2300-front-door-shape), which answered this
question on 2026-09-11 and stands.
**Decided by:** Steve Downey, 2026-09-13, ruling on the Stage 0 divergence.
**Decision:** There is no separate answer here. The dependency enters exactly
as [p2300-front-door-shape](#p2300-front-door-shape) says it does: optional,
behind `BEMAN_TRANSPOSE_BUILD_P2300_EVIDENCE`, **OFF by default
unconditionally**, resolved through `lockfile.json` FetchContent pinned at
`d24898d7264e74fb723b50d6275a5d05f65ddb20`, with everything
execution-dependent under `examples/`. **Nothing execution-dependent enters
`include/`.** The slug is kept rather than deleted so that the links the
execution plan and its addendum already carry resolve to this redirection
instead of to nothing.
**Why the drafted answer was not taken:** it was drafted without the deciding
entry in view, and was weaker on the axis that matters. Default-ON-when-found
means that on any machine where `beman.execution` happens to be installed,
`#include <beman/transpose.hpp>` acquires an execution dependency
the installer never asked for. That is the outcome
[p2300-front-door-shape](#p2300-front-door-shape) names and forbids, and the
two entries' Whys never disagreed about it — both want the front door light.
Only the What differed, and the decided one is stricter.
**Consequence for the execution plan:** stages 1–3 build on
`examples/transpose/p2300_adapter.hpp` where it lives. `all_of` lands as
`examples/transpose/all_of.hpp` under the same option. The Stage 3 `collect` hook in
`sequence.hpp` is the only `include/` change the plan makes, and it stays
sender-free — which is what
[runtime-arity-composition](#runtime-arity-composition) already required of
it for independent reasons.
**Log:**
- 2026-09-11 — Drafted PROPOSED in the execution plan's addendum.
- 2026-09-13 — Merged at Stage 0
  [execution-baseline](transpose-execution-plan.md#execution-baseline) as
  OPEN rather than default-as-drafted, because taking the default would have
  reversed a DECIDED entry by inaction (divergence protocol rule 2).
  Facts recorded for the ruling, all measured in that stage rather than
  assumed: the dependency resolves through `lockfile.json` FetchContent at
  `d24898d7264e74fb723b50d6275a5d05f65ddb20`, not through vcpkg
  (`vcpkg.json` lists only `catch2`); the exported namespace is
  `beman::execution`, with a legacy `beman::execution26` tree still shipped
  alongside in `include/beman/execution26/` (two headers), which is what
  `compile-time-scheme` was using; and the dependency requires C++23 or
  greater, declaring `cxx_std_${CMAKE_CXX_STANDARD}` rather than a floor of
  its own, so it inherits this repository's C++23.
- 2026-09-13 — WITHDRAWN by Steve's ruling, same day. The existing entry
  stands; no new option, no new pin, no `include/` dependency. Stage 0's
  dependency-wiring deliverable is struck from the plan rather than
  performed, the dependency having been wired since 2026-09-11.

---

## sender-instance-keying

**Question:** How is the Applicative object found for a P2300 sender, given
there is no single context template `M` — each adaptor is its own type?
**Status:** DECIDED 2026-09-11
**Decided by:** Steve Downey, 2026-09-11 (planning discussion).
**Decision:** A constrained partial specialization of the
`applicative_typeclass` variable template:
`template <class S> requires single_value_sender<S> inline constexpr auto
applicative_typeclass<S> = ExecutionApplicativeMap{};` where
`single_value_sender` is `ex::sender<S>` plus "exactly one value completion,
exactly one argument" under the empty environment. The object itself is not
templated on `S`; `pure` and `invoke` are member templates.
**Why:** Every other instance is keyed on a concrete carrier
(`optional<T>`, `vector<T>`) because there *is* a template to key on. Senders
have none, and the demo's `sender<T>` hid that by being one. Keying by
concept is the honest spelling: the object is chosen because the type
*behaves* as a sender, which is the duck-typing posture the library already
takes at use sites. The single-value restriction is the arity `when_all`
imposes on its children and the arity an Applicative element needs; senders
outside it are simply not registered, so the framework's existing
"no applicative_typeclass<T>" diagnostic fires. One object for all sender
types (rather than one per `S`) is what lets `pure(x)` return `just(x)` — a
different sender type — without the object having to know it.
**Sentinel:** any `applicative_typeclass<some_specific_adaptor_type>`
specialization is a regression to per-type keying.
**Log:**
- 2026-09-11 — Drafted.
- 2026-09-11 — Ratified by Steve: one concept-keyed object for all sender
  types. Tripwire for Stage 1: ambiguity between this and
  any future concept-keyed registration must be resolved by subsumption,
  never by adding a tie-breaker tag.
- 2026-09-13 — Merged into this log at Stage 0
  [execution-baseline](transpose-execution-plan.md#execution-baseline).
  Unchanged from the ratified text except that "under `empty_env`" now reads
  "under the empty environment": the pinned dependency spells that type
  `beman::execution::env<>` and exports no `empty_env` at all. See
  [sender-value-type-reading](#sender-value-type-reading).
- 2026-09-13 — THIS SLUG IS NOW STAGE 1'S LOGBOOK, by Steve's ruling of the
  same day. Stage 1 is no longer "write a registration"; it is **audit
  `examples/transpose/p2300_adapter.hpp` against this entry and
  [sender-value-type-reading](#sender-value-type-reading), and bring it up to
  them** — concept-keyed rather than per-type, one object for all sender
  types, element type read from completion signatures — plus the law harness
  and move-only coverage the adapter does not yet have. The adapter today
  supplies the `pure`/`invoke` basis and deliberately performs NO
  `applicative_typeclass` registration and NO `applicative_value` reading, so
  the audit has real work to do and a known starting gap.
  **Every gap the audit finds is logged here**, under this slug, rather than
  under a new one — that is what the ruling directs, and it keeps the keying
  question and the evidence for it in one place. Two constraints inherited
  from the same ruling: the work stays in `examples/`, nothing
  execution-dependent enters `include/`, and the concept-keyed registration
  must therefore be reachable from the adapter's own header rather than from
  `transpose.hpp`.
- 2026-09-13 — STAGE 1 AUDIT COMPLETE. The adapter is now concept-keyed and
  reads its element type from completion signatures; `p2300.test.cpp` pins
  each claim below. Five findings, in the order they cost time.
  * THE KEYING WORKS AS DECIDED, AND THE SENTINEL HOLDS. One object
    (`P2300ApplicativeMap`) is reached from every registered sender type —
    `just(1)`, a `then`-adapted sender and `just(std::string{})` all resolve
    to the same object type, asserted directly rather than assumed. `pure(1)`
    returns `decltype(just(1))`, which is NOT the `S` the object was found
    under, and that is pinned too: it is the concrete reason the object
    cannot be templated on `S`, since a per-`S` object would have to promise
    `pure` returns `S` and no sender applicative can keep that.
  * THE DEMONSTRATION SENDER IS NOT AN `ex::sender`, checked rather than
    assumed, so the feared ambiguity between this concept-keyed registration
    and `sender.hpp`'s per-type one does not arise. Pinned as a
    `static_assert` in `p2300.test.cpp`: if it ever fails, the keying
    decision's tripwire applies — resolve by subsumption, never by adding a
    tie-breaker tag.
  * A RAW `when_all` IS NOT AN APPLICATIVE ELEMENT, which surprised this
    stage and is correct. `when_all(just(1), just(2))` completes with TWO
    value arguments, so it fails `single_value_sender` and is unregistered;
    the adapter's own `invoke` is `when_all(...) | then(f)`, and the `then`
    is what collapses the pack back to one value. So the RESULT of `invoke`
    is an element even though its middle term is not. Both directions pinned,
    because an agent "fixing" the negative would break the arity contract
    that [all-of-failure-semantics](#all-of-failure-semantics) and `when_all`
    both depend on.
  * THE DISJOINTNESS ASSUMPTION HOLDS, VACUOUSLY, AND IS NOW MEASURED. No
    sender in the pinned beman.execution has a nested `value_type`, so this
    adapter's `applicative_value` specialization and the framework's
    `void_t<typename T::value_type>` path never both match. The exclusion the
    decision requires is therefore currently doing no work, which is exactly
    why it is worth keeping: it is the tripwire, not the mechanism.
  * **THE REGISTRATION MAKES `transpose(vector<S>)` FAIL WORSE, and this is
    the finding worth carrying to Stage 3.** Before registration, a vector of
    real senders reached the framework's clean "no matching function for call
    to `transpose`" — a constraint failure at the call site, measured against
    an unregistered sender to confirm. After registration the call is viable
    far enough to instantiate `VectorTraversableImpl::traverse`, and it dies
    inside `sequence.hpp` at `accumulated = applicative.invoke(...)` with
    *"no viable overloaded `=`"* and a three-frame template backtrace. The
    diagnostic is honest — that assignment IS the invariance the fold needs
    and a real sender does not have — but it is a regression in message
    quality that registration bought.
    Not fixed here, deliberately: the fix is the `collect` hook, which is
    stage [collect-hook](transpose-execution-plan.md#collect-hook)'s
    deliverable, and Stage 1's acceptance forbids making the vector front
    door work early. The stage's acceptance is still met — `transpose` over a
    vector of senders does not work — and no negative `static_assert` could
    be written for it, since probing it is itself the hard error. Stage 3
    should treat "this message becomes clean, or becomes a success" as one of
    its own acceptance signals.
  * THE POLICY CONCEPT ADMITS EXACTLY ONE SENDER SHAPE, which is finding one
    above arriving as a bill. `applicative_object` does not constrain what
    `pure` returns; `applicative_object_for`, the `traverse` policy concept,
    adds `pure(element) -> same_as<CONTEXT>` per
    [typeclass-conformance-depth](#typeclass-conformance-depth). Measured
    across three sender shapes: the deep object concept holds for all three,
    and the policy concept holds only for `decltype(just(1))` — failing for a
    `then`-adapted sender and for `when_all(...) | then(...)`. `pure(x)` is
    always `just(x)`, so the refinement is met only when `CONTEXT` happens to
    BE the type `pure` produces, and a caller's sender almost never is.
    One object for all sender types is exactly what makes `pure` free to
    return a type of its own choosing, and this concept asks for the
    opposite; the decision is not thereby wrong, but its cost has a name now.
    Consequence for stage [collect-hook](transpose-execution-plan.md#collect-hook):
    the vector front door cannot be reached by satisfying the existing policy
    concept, so `collect` must be probed before that refinement applies, or
    the refinement must relax for objects supplying `collect`. All three rows
    are pinned in `p2300.test.cpp` so that choice is made against
    measurements. Not decided here — it is Stage 3's to raise, under its own
    slug, with this as the evidence.

---

## sender-value-type-reading

**Question:** How is `applicative_value_t<S>` read for a sender?
**Status:** PROPOSED 2026-09-11, still PROPOSED after the 2026-09-13 ruling,
which kept it as written rather than graduating it. Stage 1 audits the
adapter against it; a gap found there is logged under
[sender-instance-keying](#sender-instance-keying).
**Proposed decision:** A specialization of `applicative_value` for
`single_value_sender` types reading
`value_types_of_t<S, env<>, type_identity_t, type_identity_t>`, decayed.
The `void_t<typename T::value_type>` path is not used for senders even if
an adaptor happens to expose a `value_type`; the sender specialization is
constrained to types *without* a `value_type` member so the two partial
specializations stay disjoint (tripwire if this exclusion is ever the
reason a real sender fails to register).
**Why:** A sender's element type is what it *sends*, and the only
authoritative statement of that is its completion signatures. Reading a
`value_type` member would be reading a coincidence.
**Log:**
- 2026-09-11 — Drafted.
- 2026-09-13 — CORRECTION to the Stage 0 entry below, made by Stage 1
  [sender-registration](transpose-execution-plan.md#sender-registration) on
  the same day. That entry inferred from "the alias is ill-formed for a
  two-argument sender" that "a `requires` clause naming the alias is a hard
  error, not a graceful constraint failure", and called it the same
  non-SFINAE-friendly hazard
  [functor-monad-grounding](#functor-monad-grounding) records for
  `OptionalMonadImpl::bind`. **That inference was wrong**, and the test
  written to support it already disproved it: ill-formed INSIDE a
  requires-expression is a constraint failure, which is the whole point of a
  requires-expression. `execution_probe.test.cpp`'s own
  `static_assert(!reads_as_single_value<decltype(just(1, 2))>)` is a
  `requires` clause naming the alias, evaluating to false, compiling.
  The measurement was right and the conclusion drawn from it was not; the
  sentence is struck rather than amended, and the corrected fact is that
  `single_value_sender` can be spelled directly in terms of the alias with
  no pre-check. Stage 1 pins `just(1, 2)`, `just()`, `just_error(...)`,
  `just_stopped()` and a raw `when_all` as constraint failures in
  `p2300.test.cpp`. Worth the space because the wrong version would have
  cost Stage 1 an afternoon building a pre-check that nothing needs.
- 2026-09-13 — Merged at Stage 0 as PROPOSED, with ONE What
  corrected against the pinned dependency and verified by compiling it.
  *Plan and draft said:* `value_types_of_t<S, empty_env, type_identity_t,
  type_identity_t>`. *Reality:* `beman::execution` at
  `d24898d` exports no `empty_env`; the empty environment is the
  zero-argument case of the `env<...>` template, `beman::execution::env<>`,
  which is also the default for that alias's second parameter. This is the
  P2300 spelling change LWG made when it replaced the dedicated `empty_env`
  type; the draft was written against the older name. A What, not a Why —
  the reading is the same reading — so per the Stage 0 tripwire for the
  namespace case, logged and proceeded with the real one.
  *Confirmed by measurement, not by reading:* with `Tuple` and `Variant`
  both `std::type_identity_t`, `value_types_of_t<decltype(just(1)), env<>>`
  is exactly `int`, and the same alias over `decltype(just(1, 2))` is
  ILL-FORMED rather than merely different, because `type_identity_t` is not
  variadic. Both are pinned in
  `tests/beman/transpose/execution_probe.test.cpp`.

---

## runtime-arity-composition

**Question:** How does a runtime-sized Traversable compose contexts whose
n-ary combination is a new type at every step?
**Status:** DECIDED 2026-09-13
**Decided by:** Default-as-drafted at Stage 0
[execution-baseline](transpose-execution-plan.md#execution-baseline), per
transpose-execution-plan.md §3 deliverable 1. Not individually ruled by Steve.
**Was contested, now settled (2026-09-14):** this entry contradicted a
Consequences paragraph of
[p2300-front-door-shape](#p2300-front-door-shape). The contradiction was
resolved by measurement at stage all-of-algorithm, in this entry's favour;
the refutation is logged under that entry. See the Log there and below.
**Decision:** The Applicative object may offer a native range composition
`collect(std::vector<S>) -> S'` with `applicative_value_t<S'> =
vector<applicative_value_t<S>>`. The vector Traversable's `traverse` prefers
`collect` when the object offers it and otherwise takes the existing
`pure`/`invoke` left fold. For P2300 senders `collect` is `all_of`, a
sender algorithm whose operation state owns *n* child operation states and
joins them. `collect` is optional in `applicative_object`.
**Why:** The fold is correct for every instance whose combination is
type-stable. It is not *wrong* for senders; it is unspellable, because a
loop cannot hold a value whose type changes. The alternatives are
sequencing (loses the independence the structure states) or erasing (pays
allocation and indirection per element, and hides the type the caller
wants to keep composing). `collect` moves the n-ary knowledge to the one
place that has it — the applicative object — and leaves the Traversable
generic. This is
[derived-op-native-preference](#derived-op-native-preference)
applied on the Traversable side. The name is deliberately not `when_all_range`
or `sequence`: it is the range twin of `invoke`, and other applicatives
could offer it for performance (a single-pass `expected` collect avoids
`n` vector moves) without any sender vocabulary.
**Sentinel:** the vector Traversable naming any sender type, or any
`if constexpr` on "is a sender", violates this decision.
**Log:**
- 2026-09-11 — Drafted.
- 2026-09-13 — Merged at Stage 0, default-as-drafted, and flagged
  CONTESTED. [p2300-front-door-shape](#p2300-front-door-shape) records, from
  having written the adapter, that "transposing a runtime-sized structure of
  senders needs a type-erased sender". This entry says it needs a native
  n-ary composition instead. Adopting this one by default does not overrule
  that one — nothing at Stage 0 has tested either — and the two are left
  standing together on purpose, each pointing at the other. What decides
  between them is Stage 2's allocation-count tripwire, which is a
  measurement; an argument either way before that measurement exists should
  be treated as unsupported by both entries.
- 2026-09-14 — **SETTLED IN THIS ENTRY'S FAVOUR; the CONTESTED flag is
  removed.** Stage [all-of-algorithm](transpose-execution-plan.md#all-of-algorithm)
  built the native n-ary composition and measured it, and the refutation is
  written where the contested claim lives, under
  [p2300-front-door-shape](#p2300-front-door-shape), per the standing
  instruction. `collect` exists on the adapter's object as
  `collect(std::vector<S>) = all_of(std::move(v))`, so the n-ary knowledge
  sits in the applicative object exactly as this entry said it should. The
  Traversable side -- preferring `collect` over the fold -- is untouched and
  remains stage [collect-hook](transpose-execution-plan.md#collect-hook)'s.
  The Sentinel still holds: nothing in `sequence.hpp` names a sender, and
  nothing execution-dependent has entered `include/`.
- 2026-09-19 — **The Traversable side is built; this entry is fully
  implemented.** `VectorTraversableImpl::traverse` prefers
  `applicative.collect(...)` in both overloads and takes the existing
  `pure`/`invoke` fold otherwise, so the n-ary knowledge stays in the
  applicative object and the Traversable stays generic — this entry's
  Decision, end to end. The Sentinel survives the implementation that was
  most likely to break it: `sequence.hpp` gained no execution include, no
  sender name, no mention of `all_of`, and no `if constexpr` on "is a
  sender". What it gained is a probe for a member, `collect_hook`'s part 1.
  Whether `collect` is optional in `applicative_object` — this entry said it
  is — is now decided and logged at [collect-hook](#collect-hook).
- 2026-09-13 — Location and division of labour fixed by Steve's ruling.
  `all_of` lands as **`examples/transpose/all_of.hpp`** under
  `BEMAN_TRANSPOSE_BUILD_P2300_EVIDENCE`. The Stage 3 `collect` hook in
  `sequence.hpp` is **the only `include/` change this plan makes, and it
  stays sender-free** — which this entry's own Sentinel already demanded for
  independent reasons ("the vector Traversable naming any sender type, or any
  `if constexpr` on 'is a sender', violates this decision"). The ruling and
  the sentinel agree from different directions: the hook probes for a
  `collect` member and knows nothing about what supplies it, so the generic
  half can live in `include/` precisely because it is generic, and the sender
  half must live in `examples/` because it is not.
  **Standing instruction for Stage 2:** when the allocation-count test
  passes, add a dated Log entry under
  [p2300-front-door-shape](#p2300-front-door-shape) recording that its
  "needs a type-erased sender" consequence is refuted by a non-erased n-ary
  operation state. That entry is the one this decision contests, and the
  refutation is not complete until it is written where the contested claim
  lives.

---

## erasure-boundary

**Question:** What counts as the erasure the design forbids?
**Status:** DECIDED 2026-09-11
**Decided by:** Steve Downey, 2026-09-11 (planning discussion).
**Decision:** Forbidden in the execution-dependent headers: `std::function`/
`move_only_function`, `any_sender`/`task`-style wrappers, virtual dispatch,
and per-element heap allocation of operation states. Permitted: the single
allocation holding the *n* child operation states and result slots (its size
is a function of `n` and `sizeof(connect_result_t<S, R>)`, known at
`connect`), and the result `vector<T>` allocation. The composed sender's type
is spelled from `S`.
**Why:** The claim under test is "no wrapper materialized". The
measurable form of that claim is *one* allocation whose size is
`n × (a compile-time constant)`, and a result type that carries `S` so
the caller keeps composing on the real thing. Anything else is the
demo sender in a different coat.
**Sentinel:** the Stage-2 allocation-count test.
**Log:**
- 2026-09-11 — Drafted.
- 2026-09-11 — Ratified by Steve: the boundary is measured (allocation
  count + result type spelled from `S`), not described.
- 2026-09-13 — Merged at Stage 0. The decision text said "in `execution.hpp`
  and `all_of.hpp`"; those paths are the drafted ones and are exactly what
  [execution-dependency-shape](#execution-dependency-shape) leaves open, so
  the text now names the headers by role rather than by path. No change of
  substance — the boundary is about what the code may contain, not where it
  lives.
- 2026-09-13 — Location fixed by Steve's ruling: the header this boundary
  governs is **`examples/transpose/all_of.hpp`**, under
  `BEMAN_TRANSPOSE_BUILD_P2300_EVIDENCE`, not `include/beman/transpose/`.
  Nothing about the boundary itself changes — it is a rule about what the
  code may contain, and one allocation is one allocation wherever the file
  sits. Worth stating because the measurement gets easier: a header under
  `examples/` that no installation pulls in can carry the allocation-counting
  test's hooks without any of it becoming library surface.
  The complementary pin landed this stage:
  `tests/beman/transpose/demo_sender_golden.test.cpp` asserts that the
  DEMONSTRATION sender is invariant under composition and copyable, which is
  the erasure this boundary permits there and forbids in the real instance.
  Pinning both directions is what keeps "no wrapper materialized" a claim
  about the real instance rather than about the library as a whole.
- 2026-09-13 — THE BUDGET IS ACHIEVABLE, AND THE PLAN'S LAYOUT DOES NOT MEET
  IT. Found by the Stage 0 prior-art survey
  ([prior-art-when-all-range.md](review/prior-art-when-all-range.md)), and
  recorded here because this entry's sentinel is the allocation count.
  *Achievable:* libunifex's `when_all_range` lands on exactly the budget this
  entry permits — one array allocation for all children, plus the result
  vector — so the Stage 2 tripwire asks for something that has been done
  rather than something hoped for.
  *Not met as drafted:*
  [transpose-execution-plan.md §3](transpose-execution-plan.md#all-of-algorithm)
  deliverable 2 asks for the *n* child operation states in one allocation AND
  the result slots as a separate `vector<optional<T>>`. That is two blocks
  before the result vector, and the same stage's tripwire stops on "more than
  one allocation and the extra is not the `vector<T>` result". The plan's
  deliverable and the plan's tripwire are therefore in tension with each
  other, independently of anything this log says. libunifex resolves it by
  colocating each child's value slot WITH its operation state in a single
  holder element:
  `struct holder { optional<value_type> value; connect_result_t<S, R> connection; };`
  over one `allocator.allocate(n)`. Recorded as the shape that satisfies the
  boundary, not as the shape Stage 2 must adopt — per the plan's own "record
  only; do not copy". What Stage 2 may not do is relax the tripwire to fit
  the drafted layout (divergence protocol rule 4).
- 2026-09-14 — SENTINEL FIRED, AND PASSED. Stage
  [all-of-algorithm](transpose-execution-plan.md#all-of-algorithm) built
  `examples/transpose/all_of.hpp` and measured it at n = 1000: one allocation at
  `connect` of n x sizeof(holder) = 32,000 bytes, plus the result vector at
  completion, and nothing else. This entry's own words -- "its size is a
  function of `n` and `sizeof(connect_result_t<S, R>)`, known at `connect`"
  -- are now a passing assertion rather than a design intention. The
  refutation that follows from it is logged under
  [p2300-front-door-shape](#p2300-front-door-shape).
  Two things worth carrying forward.
  *The layout that meets the budget is the colocated one*, as the 2026-09-13
  entry above predicted from libunifex. The drafted layout -- child
  operation states in one block, result slots in a separate
  `vector<optional<T>>` -- is two blocks before the result vector and would
  have tripped this sentinel. Each child's slot now sits INSIDE its holder,
  beside its operation state.
  *The measurement cannot share a translation unit with ThreadSanitizer.*
  Counting allocations means replacing global `operator new`/`operator
  delete`, and the TSan runtime defines those symbols itself, so the TU does
  not link. The measurement is therefore its own executable
  (`all_of_allocation.test.cpp`), which leaves the behaviour tests --
  including the concurrent one this algorithm most needs checked -- buildable
  under TSan. Not a workaround for a defect in either tool: it is the shape
  the two requirements force, and a later stage adding allocation
  measurement should expect to pay it.

---

## all-of-failure-semantics

**Question:** When a child of `all_of` errors or stops, what does the whole
do, and what does result order mean?
**Status:** DECIDED 2026-09-13
**Decided by:** Default-as-drafted at Stage 0
[execution-baseline](transpose-execution-plan.md#execution-baseline), per
transpose-execution-plan.md §3 deliverable 1. Not individually ruled by Steve.
**Decision:** Follow `when_all`: the first error or stop to arrive requests
stop on all siblings and is reported once all children have completed;
error wins over stopped; among errors the first to arrive wins. Result
*order* is input order, never completion order. Traversal order
([applicative-objects](#applicative-objects), left-to-right)
governs `connect`/`start` order and result order; completion order is the
scheduler's business.
**Why:** `transpose` promises shape preservation; for a vector that is
positional. Matching `when_all` on failure means `transpose` over a
vector behaves exactly as the hand-written variadic form would for the
same children, which is the property the paper wants to state: `all_of`
*is* `when_all` at runtime arity, not a different algorithm.
**Log:**
- 2026-09-11 — Drafted. Stage 0 prior-art note to record where libunifex's
  `when_all_range` differs, if it does.
- 2026-09-13 — Merged at Stage 0, default-as-drafted. The prior-art survey
  this entry asked for is at
  [docs/transpose/review/prior-art-when-all-range.md](review/prior-art-when-all-range.md);
  where it bears on the choices above, it is cited there rather than
  restated here. Two results belong in the log rather than only the note.
  * THIS ENTRY PICKED THE STANDARD OVER THE ONLY IMPLEMENTATION, CORRECTLY.
    libunifex's `when_all_range` — the sole prior range-of-senders join that
    exists anywhere — shares ONE atomic flag between `set_error` and
    `set_done`, so a stopped child arriving first masks a later error and the
    whole completes stopped. P2300's `when_all` does the opposite on purpose:
    error uses `exchange` and out-ranks a recorded `stopped`, while stopped
    uses a compare-exchange and only wins from `started`. This entry's
    "error wins over stopped" is the standard's rule, not libunifex's. The
    Why ("`all_of` *is* `when_all` at runtime arity") is what made the
    difference, and it made it the right way round.
  * THE PLAN'S COMPLETION SIGNATURES ARE ONE REVISION BEHIND THE STANDARD.
    [transpose-execution-plan.md §3](transpose-execution-plan.md#all-of-algorithm)
    deliverable 1 lists `set_stopped_t()` unconditionally. P3887R1 — "Make
    `when_all` a Ronseal Algorithm", LWG-approved 2025-11 — says `when_all`
    advertises `set_stopped` only if a child does; P4269R0 pursues the same
    at the implementation level. Because this entry defines `all_of` by
    reference to `when_all`, following the `when_all` that was actually
    approved means making that signature CONDITIONAL on the children. A What,
    and one whose Why argues for the change: an `all_of` that hallucinates a
    stopped completion is not `when_all` at runtime arity. Stage 2 should
    treat the plan's unconditional list as superseded and say so in its own
    review note; this is not a licence to change anything else in the
    signature set.
- 2026-09-13 — Kept by Steve's ruling, unchanged. The algorithm these
  semantics govern lands as `examples/transpose/all_of.hpp` under
  `BEMAN_TRANSPOSE_BUILD_P2300_EVIDENCE`; the failure and ordering rules are
  unaffected by where the header sits.
- 2026-09-14 — IMPLEMENTED, with the P3887R1 correction applied and checked.
  `examples/transpose/all_of.hpp` follows `when_all` as this entry directs: the first
  error or stop to ARRIVE requests stop on all siblings and is reported once
  every child has completed; error outranks stopped, spelled the way P2300's
  own `when_all` spells it -- `set_error` uses `exchange` and so claims the
  slot even from a recorded `stopped`, while `set_stopped` uses a
  compare-exchange and only claims it from `started`. That asymmetry is the
  reason a stopped child cannot mask a later error, and it is exactly where
  libunifex's `when_all_range` differs, sharing one flag between the two;
  the prior-art note records the difference and this entry's Why is what
  chose against it.
  `set_stopped_t()` is advertised ONLY if a child sends it, per P3887R1
  (LWG-approved 2025-11), pinned both ways in `all_of.test.cpp`: a vector of
  `just` senders does not advertise it, a vector of stoppable senders does.
  Result order is input order, checked against sixteen children completing on
  their own threads in deliberately reversed order, TSan clean. `n == 0`
  completes immediately with an empty vector; `n == 1` is not special-cased.

---

## collect-hook

**Question:** Is `collect` optional for `applicative_object`, and what must
the policy concept do about an object whose `pure` cannot return the context?
**Status:** Both parts DECIDED 2026-09-19.
**Decided by:** Part 1 default-as-drafted at stage
[collect-hook](transpose-execution-plan.md#collect-hook), per
transpose-execution-plan.md §3 deliverable 3, which states the answer and
asks for it to be logged. **Part 2 ruled by Steve Downey, 2026-09-19**, on the
measurements below: option 1, disjoin the refinement on `collect`.

**Decision, part 1 — `collect` is OPTIONAL.** `applicative_object` does not
require it and must not. The four registered instances (`optional`,
`expected`, `zip_list`, the demonstration `sender<T>`) supply no `collect`
and conform exactly as before; the vector traversal asks for it and derives
against `pure`/`invoke` when the answer is no. The probe is spelled as the
expression the preferring branch evaluates —
`applicative.collect(<a vector<Effect> rvalue>)` — and names no context, no
carrier and no concept beyond the member itself, which is what keeps
[runtime-arity-composition](#runtime-arity-composition)'s Sentinel.

**Why:** Requiring `collect` would make every existing instance
non-conforming to buy nothing: their composition is type-stable, so the fold
is already the right shape for them, and a `collect` they were obliged to
write would be a slower spelling of it. Optionality is also what
[derived-op-native-preference](#derived-op-native-preference) already means
by "prefer a native operation": the derivation is the contract and the
native operation is an optimisation over it, not a second contract.

**Decision, part 2 — the policy concept asks for whichever composition the
traversal will perform.** `applicative_object_for<POLICY, CONTEXT>` is
`applicative_object<POLICY, CONTEXT>` and *either* `pure(element) ->
same_as<CONTEXT>` *or* `collect(vector<CONTEXT>)`. An object that supplies
`collect` is not required to also satisfy a requirement of the composition it
will not perform.

**Why:** the refinement describes the pairwise fold — it assigns each partial
result back into a variable of one type, starting from `pure`, so `pure` must
produce that type. A policy offering `collect` composes the whole structure in
one operation and never performs that assignment, so the requirement is not
weaker for it; it is *inapplicable* to it. Two other resolutions were on the
table: dropping the exact-return requirement outright, which would have given
up the shape-preservation argument that is load-bearing for the fold path, and
leaving the two entry points permanently unlike each other. The disjunction is
the only one of the three that states the reason. It also restores the
property a caller would assume: `traverse` with an explicit function now
reaches exactly the sender shapes `transpose` does.

**The measurement the ruling was made on**, before it, and still true of the
first alternative alone:

| | `just(1)` | `just(1) \| then(f)` |
|---|---|---|
| `applicative_object` (what `transpose` asks) | yes | **yes** |
| `pure(element) -> same_as<CONTEXT>` (first alternative) | yes | **no** |
| `collect(vector<CONTEXT>)` (second alternative) | yes | yes |
| `applicative_object_for` **before** the ruling | yes | **no** |
| `applicative_object_for` **after** it | yes | yes |

`applicative_object_for` adds `pure(element) -> same_as<CONTEXT>` to the deep
object concept, per [typeclass-conformance-depth](#typeclass-conformance-depth).
The sender object's `pure` is always `just`, by
[sender-instance-keying](#sender-instance-keying)'s "one object for all
sender types" — which is the decision that makes `pure` free to return a type
of its own choosing. So the refinement holds exactly where the caller's
sender happens to BE `just`'s own type, and fails for every adapted sender.
Both rows are pinned in `transpose_senders.test.cpp`, and the three
object-concept rows behind them in `p2300.test.cpp`, so a later reading of
this entry is reading measurements.

The underlying fact is unchanged by the ruling and is the thing to watch: one
object serves every sender type, so `pure` returns a type of its own choosing
and the first alternative is satisfiable only by coincidence. What the ruling
changed is the consequence, not the fact. Both are pinned apart — in
`p2300.test.cpp` for the three sender shapes, and generically in
`collect_hook.test.cpp` with an object whose `pure` returns one carrier and
whose composition returns another. The generic rows matter because the concept
lives in `include/` and the sender tests are behind an off-by-default option:
without them the ruling would be checked by nothing an ordinary build runs.

**One spelling of the probe, in one place.** `detail::collecting_applicative`
is defined in `traverse.hpp`, beside the concept, and `sequence.hpp`'s
traversals use it. Two spellings of the same question are two things that can
disagree, and here the disagreement would show up as an operation that is
constrained in and then does not compile.

**Sentinel:** if this is ever resolved by giving the sender object a `pure`
that returns its argument's own type, [sender-instance-keying](#sender-instance-keying)
has been reversed and that entry is what needs revisiting, not this one.

**Log:**
- 2026-09-19 — Part 1 decided and implemented. `VectorTraversableImpl::traverse`
  probes `applicative.collect(...)` in both overloads and takes the fold
  otherwise. `sequence.hpp` is the only `include/` change, as the
  2026-09-13 ruling requires, and it names no sender, no execution header
  and no `all_of`. `transpose(vector<S>)` over a real P2300 sender returns
  `all_of_sender<S>` — plain and adapted alike — and
  `transpose` of a vector of `all_of_sender<S>` composes again, which is
  what makes `collect` an applicative operation rather than a terminal one.
  Goldens byte-for-byte unchanged and the fold still taken for every
  registered instance, asserted with a counting object that has no `collect`
  (`collect_hook.test.cpp`) as well as by the goldens themselves.
  Suites: 246 → 251 with the option OFF, 266 → 279 with it ON, green on
  gcc-debug and llvm-debug.
- 2026-09-19 — Part 2 raised with the table above. Stage 1 predicted this and
  stage 2's review called it "the only thing between here and a working front
  door"; the measurement says that reading was half right. `transpose` needed
  nothing — it carries the weaker constraint already, and began working the
  moment the hook existed. Only the free `traverse` was blocked, and only for
  sender shapes other than `just`'s own.
- 2026-09-19 — **Part 2 RULED by Steve: option 1.** `applicative_object_for`
  disjoined on `collect`. `detail::collecting_applicative` moved from
  `sequence.hpp` to `traverse.hpp` so the concept and the traversals ask the
  one question in the one spelling. `traverse(f, vector<T>)` now reaches every
  sender shape `transpose` does, and the two entry points return the same
  type for the same elements, asserted. Three rows in `p2300.test.cpp` were
  inverted by the ruling and are now stated as two facts rather than one: the
  first alternative still fails for every adapted sender, and the concept
  holds anyway. Suites 251 → 252 option OFF, 279 → 281 option ON.
- 2026-09-19 — **Wording drift, recorded rather than fixed.** Two fragments
  are now older than the headers they are generated from:
  `papers/wording/transpose.range.traverse.md`, because `sequence.hpp`'s
  `//!` prose for both `traverse` overloads states the `collect` path (the
  Complexity clause in particular — the native path is one composition
  operation, not `values.size()` of them), and
  `papers/wording/transpose.traversable.syn.md`, because
  `applicative_object_for`'s definition and Remarks changed with the ruling.
  Neither was regenerated: `make wording` does not currently succeed
  (docs/transpose/wording-pipeline.md, tracked at steve-downey/specgen#109) and
  `specgen` is not installed in this environment, and hand-editing a
  generated fragment would make the checked-in file agree with its header by
  a route the pipeline cannot reproduce. This adds two files to the five
  already recorded as drifted, and they are the first whose drift this
  project's own work caused.

---

## demo-sender-fate

**Question:** Does the `std::function` demonstration `sender<T>` stay?
**Status:** WITHDRAWN 2026-09-13. Superseded by
[p2300-front-door-shape](#p2300-front-door-shape), which ruled on this on
2026-09-11.
**Decided by:** Steve Downey, 2026-09-11, under the superseding entry;
withdrawal 2026-09-13.
**Decision:** There is no separate answer here.
[p2300-front-door-shape](#p2300-front-door-shape) already says it: "the
demonstration `sender<T>` in `include/beman/transpose/sender.hpp` stays, and
its header comment now says what it does and does not show." Both halves were
already done when this was drafted — the type is untouched and the header
comment carries its WHAT IT SHOWS and AND WHAT IT HIDES paragraphs. The slug
is kept so existing links redirect rather than dangle.
**What the draft would have added, and where it went instead:** one word,
"unconditional" — that the demonstration sender is reachable with no
dependency on an execution implementation at all. That claim is now pinned,
by `tests/beman/transpose/demo_sender_golden.test.cpp`, a translation unit
whose only library include is `sender.hpp` and which is built in every
configuration. Under the 2026-09-13 ruling the claim is not at risk from this
plan anyway — nothing execution-dependent enters `include/`, so
`transpose.hpp` cannot acquire the dependency — but the golden is the sensor
that keeps it true rather than merely intended.
**Log:**
- 2026-09-11 — Drafted PROPOSED in the execution plan's addendum, without the
  same-day ruling in view.
- 2026-09-13 — Pinned at Stage 0
  [execution-baseline](transpose-execution-plan.md#execution-baseline) by
  `demo_sender_golden.test.cpp`. The front-door DEDUCTIONS were already
  golden in `baseline_deduction.test.cpp`, which is likewise built in every
  configuration, so they are deliberately not repeated there.
- 2026-09-13 — WITHDRAWN by Steve's ruling: already ruled, nothing left to
  decide. The golden stays.

---

## execution-runloop-signatures

**Question:** Why did the original receipts example not use the schedulers the
plan named?
**Status:** RESOLVED UPSTREAM 2026-09-22 — retained as the history of the
original receipts workaround.
**Decided by:** Measurement at stage
[transpose-receipts](transpose-execution-plan.md#transpose-receipts). Nothing
here is a choice about this library's design; it is a note so the next agent
does not spend the afternoon rediscovering it.

**The finding.** Neither scheduler
[transpose-receipts](transpose-execution-plan.md#transpose-receipts)
deliverable 1 names is usable against the pinned `beman.execution`
(`d24898d`), for two unrelated reasons:

1. **`get_parallel_scheduler()` does not link.** Its backend symbol
   (`parallel_scheduler_replacement::query_parallel_scheduler_backend`) is not
   among what the dependency exports to a consumer here. Found at stage
   [all-of-algorithm](transpose-execution-plan.md#all-of-algorithm) and
   recorded in that stage's review; unchanged.
2. **`run_loop::sender` cannot report its completion signatures for the
   zero-environment case.** `run_loop::sender::get_completion_signatures` is
   `template <typename, typename... Env>` and its body evaluates
   `get_stop_token(std::declval<Env>()...)`. For an empty `Env` pack that is
   `get_stop_token()` with no arguments, which is ill-formed — and ill-formed
   in the return-type deduction of a `consteval` function, so it is a hard
   error rather than a constraint failure.

**This is not something `transpose` or `all_of` does.** Measured directly:
`ex::when_all(schedule(sch) | then(f), schedule(sch) | then(g))` over two
`run_loop` senders fails with the same four diagnostics, with no part of this
library in the translation unit. A `run_loop` sender used *on its own* is
fine — `sync_wait(schedule(sch) | then(f))` runs, and
`single_value_sender<decltype(schedule(sch) | then(f))>` is `true` — so the
defect is reached only by an algorithm that asks a child for its signatures
with no environment, which is what both `when_all` and `all_of` do.

**Why it is recorded rather than worked around.** The workaround would be for
`all_of` to invent an environment to ask under, which would make this
library's algorithm differ from the standard one it is modelled on in order to
paper over a bug in a pinned dependency. `all_of` follows `when_all`; where
`when_all` cannot, neither can it, and that agreement is worth more than the
scene.

**What the example did instead at that revision.** A deferred queue, written
in the example itself: children that enqueued their completion when started,
drained on the main thread. It served the deliverable's Why exactly — the
single-threaded, still-lazy case, with laziness observable at three points
rather than one — and needed no scheduler at all.

**Resolution.** `beman.execution` PR #321 fixed the zero-environment query in
`ad788f5ff003260b66f5fef6273c9e5a4facb878`; the same revision also includes
the default parallel-scheduler backend from PR #316. The dependency is now
pinned there. The receipts example consequently uses
`get_parallel_scheduler()` for scene 1 and a real `run_loop` for scene 2; both
local scheduler substitutes have been removed. Because the new inline default
backend uses `std::thread` without propagating a CMake threads dependency, the
opt-in execution targets link `Threads::Threads` explicitly.

**Log:**
- 2026-09-20 — Found and measured at stage transpose-receipts. Worth
  reporting upstream: the fix is one `if constexpr` on `sizeof...(Env) == 0`,
  or a defaulted environment, in `run_loop::sender`. Not filed from here.
- 2026-09-20 — Consequence for
  [execution-toolchain-floor](#execution-toolchain-floor), which is still
  OPEN: whatever floor is set, it is now known that the pinned revision
  cannot compose `run_loop` senders under *any* compiler, because the defect
  is in the dependency's own header rather than in a compiler's treatment of
  it.
- 2026-09-22 — Resolved by `beman.execution` PR #321; bumped the pin to its
  merge commit and replaced both scheduler substitutes in the receipts
  example with the dependency's schedulers.

---

## execution-toolchain-floor

**Question:** Which compilers must the execution-dependent build work under,
given that the dependency's supported set and this repository's verified set
barely overlap?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** The execution-dependent build tracks the intersection of
beman.execution's supported compilers and this repository's, and must also
build on GCC 16: a failure on GCC 16 is a problem to fix, here or upstream,
not a target to skip. Outside that set the execution-dependent targets are
skipped, visibly in the CMake output, and the rest of the build runs.
**Why:** GCC 16 is where this repository is verified; Steve: "if 16 is a
problem, we have a problem."
**Note:** Raised by stage
[execution-baseline](transpose-execution-plan.md#execution-baseline) as a
question no slug covered. This repository's log records verification on GCC
15.2, GCC 16 and Clang 23 ([lean-model-sync](#lean-model-sync),
[operand-value-category](#operand-value-category)). `beman.execution` at the
pinned commit documents GCC 15–14 and Clang 22–19, C++23 or greater. The
intersection is therefore GCC 14–15 and Clang 19–22 — Clang 23 and GCC 16,
the two this repository most recently verified on, are both OUTSIDE the
dependency's stated support, and the evidence build's real floor is
narrower than either project's alone.
Measured at Stage 0, and the reason this is a question rather than a note:
GCC 13.3 cannot build this library at all (no deducing-this, which every
typeclass base uses), and Clang 18.1.3 crashes the frontend on
`error_set.hpp` — so the floor is not merely a documentation preference, it
is a hard cliff one version below what the dependency's own matrix starts
at. A CI job proving the real instance (the follow-up
[p2300-front-door-shape](#p2300-front-door-shape) left open on 2026-09-11,
still open) has to pick from that narrow intersection, and the choice will
date faster than the rest of the build.
What would answer this: a decision on whether the execution-dependent build
tracks the dependency's matrix, this repository's, or the intersection, and
whether a compiler outside it is a build failure or a silently skipped
target.
**Log:**
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above. Direction from the same answer, not yet a ruling: start
  looking at GCC 17 (trunk), and add Clang 23 and Clang 24 (trunk) to CI.

---

## sender-error-grade

**Question:** Are a sender's error completion signatures a grade, and is
`when_all`'s error union the join?
**Status:** OPEN 2026-09-11
**Note:** `completion_signatures` records the set of `set_error_t(E)` a
sender may raise; `when_all` unions them; `let_value` unions them; a sender
that cannot error is at ∅. That is `error_set` with the join, computed by
the execution framework itself. If so, the grading machinery could read a
sender's grade from its signatures with no error_set materialized, and
subsumption would be the signature-widening senders already do. Recording
because it is a paper-worthy observation and because it is a temptation:
not in scope for the execution plan; [grading-footprint](#grading-footprint)
applies.
**Log:**
- 2026-12-06 — Kept open and deferred (Steve), with
  [sender-monad-instance](#sender-monad-instance): reading the error channel
  as a grade is the same choice of focus as
  [instance-focus-selection](#instance-focus-selection).

---

## sender-monad-instance

**Question:** Should P2300 senders get a Monad object (`bind = let_value`)?
**Status:** OPEN 2026-09-11
**Note:** Deferred, per the 2026-09-07 worklist: "same context, nested" is
a normalization problem for senders, not a trait fix. Revisit after
`collect` lands and after the monad-basis work has its sender-shaped
(demo) carrier tests.
**Log:**
- 2026-12-01 — [instance-focus-selection](#instance-focus-selection) asks
  whether the channel is choosable: `let_error` and `let_stopped` are the
  same question on the other two channels.
- 2026-12-06 — Kept open and deferred (Steve). When flipped instances
  ([instance-focus-selection](#instance-focus-selection)) are taken up, the
  channel a sender's monadic operations run over is part of that work.

---

## static-arity-array

**Question:** Should `std::array<S, N>` compose senders with a variadic
`when_all` directly, bypassing `all_of`?
**Status:** OPEN 2026-09-11
**Note:** Static arity makes the fold spellable as a pack expansion, so no
allocation at all is needed. Worth doing for the contrast (static shape →
zero allocations; runtime shape → one), possibly as `collect` on
`array<S, N>` rather than `vector<S>`. Not required by the plan.
**Log:**
- 2026-12-06 — Kept open and deferred (Steve), with the other sender
  questions, under [instance-focus-selection](#instance-focus-selection).

---

## explicit-parameter-tier-sufficiency

**Question:** Does the explicit-parameter tier carry real work on its own, or
does a consumer that adopts the design end up needing the typeclass-lookup
tier?
**Status:** OPEN — one field data point recorded below; the question is not
settled by it.
**Recorded by:** Steve, from a usage report filed as issue #34.
**Observation:** [specgen](https://github.com/steve-downey/specgen), a
Clang-based generator for C++ standard-library specification wording, adopted
the `traverse`-shaped validation and monoidal-diagnostics ideas from this
repository and took **only** the explicit-parameter tier: every verb receives
its operations as ordinary arguments. No CRTP typeclass base, no
`*_typeclass` lookup, no `Foldable`/`Traversable` specialization.

It took the ideas in its own spellings, not this library's API. `mconcat(range,
monoid{combine, identity})` and `fold_with` are specgen's names; neither
exists here. The local analogue is the `*_with` family — `traverse_with` and
`transpose_with` (`include/beman/transpose/traverse.hpp`), `invoke_with`
(`include/beman/transpose/apply.hpp`) — together with the monoid objects.

It was sufficient, and reportedly not by a narrow margin.
**Why it may matter:** The reason given is scale. The tool has on the order of
four functor-shaped types and ten call sites over them. At that size an
explicit `{combine, identity}` pair passed by hand costs less than a lookup
framework and reads at the call site with one less level of indirection. The
diagnostics monoid is a production consumer — a validator folding over an IR
tree — so this is not a toy measurement.

The load-bearing part is the threshold, not the preference. Promoting an
explicit call site to a lookup later is mechanical, which is what made
deferring free. That is evidence *for* the two-tier shape: the tiers are
orderable, and a consumer can start at the cheap one and stay there as long as
it fits. It is not evidence that the lookup tier is unnecessary — specgen
never reached the scale that motivates it.
**Consequences:** One consumer's adoption path cost it nothing to skip the
lookup tier, so if that tier is a maintenance burden, this is not a consumer
who would notice it being deferred. A single data point at one scale does not
generalize; what would move the question is a consumer at ten or more
functor-shaped types reporting either way.
**Log:**
- 2026-09-13 — Recorded from issue #34. Upstream provenance: OBS-2 in
  specgen's `foundation/DIVERGENCES.md`, and decision D16 in its refactoring
  plan. No change to this library follows from it.
- 2026-12-06 — Kept open (Steve): gather data. A consumer with ten or more
  functor-shaped types reporting either way is what would move it.

---

## monoid-selection

**Question:** When a type carries more than one monoid — addition, product,
max and min on a number; conjunction and disjunction on `bool` — how does a
caller say which one a fold uses?
**Status:** DECIDED 2026-10-07; implemented in beman.transpose 2026-10-08,
beman.fingertree to follow.
**Decided by:** Steve Downey, 2026-10-07, in the design discussion that
reopened the named-carrier half of
[monoid-carrier-canonicity](#monoid-carrier-canonicity).
**Decision:** The caller passes a **monoid instance object** over the bare
type. The value type is not wrapped. `Sum<T>`, `Product<T>`, `Max<T>`,
`Min<T>`, `Any` and `All` give way to instances, provisionally
`sum_monoid<T>`, `product_monoid<T>`, `max_monoid<T>`, `min_monoid<T>`, and
`any_monoid` and `all_monoid` over `bool`. Combinators such as
`dual_monoid<M>` and `tuple_monoid<M...>` take instances and return an
instance, so a value of type `std::pair<int, int>` can be folded under sum
and max together without wrapping anything.

1. **The registry stays.** `Monoid<T>` and `monoid_v<T>` remain the source
   of the canonical instance where one exists: string and vector
   concatenation, as [monoid-carrier-canonicity](#monoid-carrier-canonicity)
   decided. What is registered is an *instance*, a value, and it is what a
   fold uses when the caller passes nothing.
2. **The call surface.** A fold takes the instance as a trailing parameter
   whose default is the registered instance for the result type. This is
   the [traverse-policy-surface](#traverse-policy-surface) shape, and it is
   constrained the same way, by a `monoid_object<M, T>` concept, so a stray
   argument fails loudly. Where the type has no registration, the default
   does not exist and the instance is required. A fold over `int` with no
   instance passed is not a candidate; it is not a hard error from inside
   the body.
3. **The Foldable basis takes the instance.** `Impl::fold_map` receives it.
   The derived operations pass library instances over bare types: `length`
   a sum over `std::size_t`, `any_of` and `all_of` the two `bool`
   monoids, `find_first` a first-engaged instance over `std::optional`.
   `Count`, the public `Any` and `All`, and `detail::First` retire with
   them. `combine_all` and `fold` take an optional instance;
   `detail::has_registered_monoid` becomes the test for whether a default
   exists, rather than whether the operation is available.
4. **Instances may carry state. The library does not go out of its way
   to avoid copying them.** A monoid instance is an object, and nothing in
   the algebra requires it to be empty: addition modulo a runtime value is
   a monoid on `int`, and so is specgen's `monoid{combine, identity}`
   aggregate (see
   [explicit-parameter-tier-sufficiency](#explicit-parameter-tier-sufficiency)).
   The governing constraint is that no use of an instance, stateful or
   not, may be undefined behavior or rest on a precondition that cannot be
   checked. So the library places no requirement on an instance's state or
   on the cost of copying it. Library algorithms may copy an instance and
   pass it by value, as `traverse` does with its policy, and so may user
   code such as a `fold_map` basis. Each copy behaves as that copy defines.
   The result is always defined, though which copy saw which combine is
   not specified. That may well be what the instance's author expects.
   State that has to accumulate across copies, such as an instrumentation
   counter, can sit behind a pointer or reference the instance holds; this
   is a pattern that works, not a requirement.

   The *expectation* is that an instance is shaped like a stateless object,
   and that the calls the typeclass determines are statically resolvable
   and therefore available for inlining. A bundle of non-virtual member
   functions costs nothing extra to copy, even when they are not `static`,
   and its calls are resolved at compile time. The library's own instances
   and combinators meet that expectation, and a combinator holds its
   operands by value as their concrete types, so composing instances does
   not erase what the compiler can see. An instance that does not meet the
   expectation, for example one holding `std::function` members, is still
   correct. It is only slower.

   This is deliberately less than stateful allocators get. They are useful,
   and the standard should keep supporting them, but they have not been an
   unqualified success. The cost of propagating and preserving their state
   is paid by every container, including for the stateless allocators that
   most code uses. Monoid instances do not repeat that bargain.
5. **A registered instance may be stateful, and the library does not try
   to prevent it.** The registry is open, so nothing structural can
   require a registered instance to be stateless. Doing so would also not
   be worth much. A registry does not dispense a resource: `monoid_v<T>` is
   one `inline constexpr` object per type per program, shared by every fold
   that defaults to it. Any state it holds can therefore matter only by
   side effect. Instrumentation is such a side effect, and it is a
   legitimate use. Point 4 applies unchanged: no requirement, and copies
   may be made. See [registered-instance-state](#registered-instance-state).

**Why:** Monoid was the one typeclass in the library looked up by type.
`Functor`, `Applicative`, `Monad`, `Foldable` and `Traversable` are all
objects. The applicative object is passed as a value in `traverse`, and the
`*_with` family passes an instance as an argument. A type-indexed lookup
leaves a caller only one way to pick a different monoid, which is to change
the type, and that is what the named carriers are. Carriers do not compose:

- A pair of monoids is a pair of wrappers, unwrapped twice at the end.
- `LiftedMonoid` gets its element monoid from the element type, so
  `std::optional<int>` has to become `std::optional<Sum<int>>`
  (`induced_monoid.test.cpp`).
- `DualMonoid<M>` wraps the value again, and every operation a caller
  needs on the value has to be forwarded through the wrapper.

beman.fingertree, the largest consumer of monoids in the family, shows the
cost:

- `FingerTree<T, TAG_TYPE, MEASURE_POLICY>` uses its tag type as the measure
  value, the monoid selector, and what split predicates compare, all at once.
- The random-access and rope trees need a bare `Monoid<std::size_t>`, which
  this library deliberately removed. The fingertree's vendored typeclass
  layer still registers it, so the two copies have already diverged.
- Every other measure is a hand-written tag: `Weighted`,
  `IntervalMaxEndTag<PAYLOAD_TYPE>`, `MinTag`, `MaxTag`, `PriorityTag`.
- `FingerTreePriorityQueue::size()` is O(n) because "the PriorityTag measure
  does not cache a count". Caching one would mean a fifth tag type.
  With instances, it is a product of three instances.
- `DualMonoid` forwards `>=` so that `split_at_measure` compiles on a
  reversed tree, and callers spell its threshold through the wrapper
  (`split_at_measure({3U})`).
- `MaxTag<T>` uses an adjoined `std::optional` identity, and this library's
  `Max<T>` uses `numeric_limits::lowest()`. Both are reasonable, and as
  carrier types they cannot coexist on one value type. As instances, they
  are two named objects.

The argument [monoid-carrier-canonicity](#monoid-carrier-canonicity) made
for naming still holds. It was that the library must not pick among
several monoids for the caller, and an instance is named just as
explicitly as a carrier. The difference is that the name goes on the
operation, where the choice is made, and not on every value that flows
through it.
**Consequences:**
- *The value no longer records its monoid.* An `int` from a sum fold looks
  like an `int` from a max fold. Where that record mattered, it moves to
  the type of the structure that caches combined values. A fingertree
  would carry its instance type as a template parameter, and its node type
  should be keyed on the instance, not the value type, because a cached
  measure is valid only under the monoid that computed it. `Elem<T, Tag>`
  is safe today only because each tag type has exactly one monoid.
- *State weakens that record.* Keying on the instance type checks the
  type, not the state. Two trees whose instances are the same type with
  different state, such as sums modulo 5 and modulo 7, would concatenate
  without complaint. This follows from point 4. It is the price of
  allowing state, and keying on the type does not catch it.
- *Every Foldable instance changes signature.* That covers
  `VectorFoldableImpl`, `test_support.hpp`, the test Impls,
  `examples/transpose/binary_tree.hpp`, and the fingertree's Foldable Impls. It also
  covers the `foldable_impl` and `foldable_object` probes, which witness
  with `Count`. `induced_monoid.hpp`'s `LiftedMonoid` and `KleisliEndo`
  become combinators over instances, and the `fold_map` sections of the two
  blog posts need revising.
- *Order of work:* this library first, then re-vendor its typeclass layer
  into beman.fingertree, rather than changing both copies by hand.
**Log:**
- 2026-10-07 — Recorded. A standalone prototype showed several things. A
  trailing parameter whose default comes from the registry, typed
  `M = Monoid<R>`, compiles with both GCC and Clang at `-std=c++23`. Where
  `Monoid<R>` is undefined, the call is removed from the candidate set
  rather than hard-erroring. Instance combinators (`dual_monoid`, and the
  pair case of `tuple_monoid`) fold `std::pair<int, int>` and
  `std::string` with no wrappers. That prototype's combinators named
  `M{}` and so assumed empty instances; under point 4 the real ones store
  their operands.
- 2026-10-07 — Points 4 and 5 revised the same day by Steve Downey. The
  first draft had the library take instances by `const &` and promise not
  to copy them. That is replaced by requiring instances to be cheap to
  copy and permitting copies and pass-by-value everywhere. A bundle of
  non-virtual functions costs nothing to copy, so the promise protected
  nothing an instance without data members needs, and an instance with
  state that must survive copies keeps it behind a reference. Point 5 now
  answers [registered-instance-state](#registered-instance-state) instead
  of leaving it open.
- 2026-10-07 — Point 4 revised a second time by Steve Downey. "Must be
  cheap to copy" was itself a precondition the library could not check, so
  it is now an expectation. What stays forbidden is undefined behavior and
  uncheckable preconditions. The library will not go out of its way to
  avoid copying an instance. It also expects the calls an instance
  determines to be statically resolvable and inlinable, and it says why it
  gives instances less than stateful allocators get.
- 2026-10-08 — Implemented in beman.transpose. Final spellings:
  `sum_monoid<T>`, `product_monoid<T>`, `max_monoid<T>`, `min_monoid<T>`,
  `any_monoid`, `all_monoid`, `first_monoid<T>` (over `std::optional<T>`,
  what `find_first` folds with), and the combinators `dual_monoid<M>` and
  `tuple_monoid<M...>`, all in `monoid.hpp` with the `monoid_object<M, T>`
  concept and `monoid_value_t<M>`. `dual_monoid.hpp` is gone; `Count`,
  `Any`, `All`, `detail::First` and the four `*FoldProgram*` structs with
  it. `fold_left`/`fold_right` derive through
  `detail::left_compose_monoid<S>` / `right_compose_monoid<S>`, two
  instances over the one value type `std::function<S(S)>`. The induced
  monoids are instances too: `kleisli_monoid<MONAD_OBJECT, A>` over the
  erased arrow, and `lifted_monoid<APPLICATIVE_OBJECT, CONTEXT,
  ELEMENT_MONOID = Monoid<applicative_value_t<CONTEXT>>>` over the bare
  `CONTEXT`, holding its element instance by value. Three things the entry
  did not spell out, settled in implementation:
  *The Foldable basis is `fold_map(f, structure, monoid)`*, three
  arguments, the instance always real; the two-argument form is derived in
  the base and is a candidate only where the Impl declares `element_type`
  (so the result type can be named) and that type has a registration.
  `fold.test.cpp` carries the tripwire: `fold_map(identity, vector<int>)`
  is not callable, `fold_map(identity, vector<int>, sum_monoid<int>{})` is.
  *`element_type` also unlocks `to_vector`, `find_first`, and
  `combine_all`/`fold` without an instance*, since each has to name the
  element type to pick its instance (`Monoid<vector<E>>`,
  `first_monoid<E>`, `Monoid<E>`). All three in-tree Impls declare it.
  *The Maps carry no `using Impl::fold_map;`*: the base now owns both
  overloads, and a using-declaration of the Impl's three-argument form
  would hide the derived two-argument one. This finishes what
  [impl-access-through-bases](#impl-access-through-bases) started -- the
  base decides, per instantiation, and the Map says nothing.
- 2026-10-10 — The lookup `monoid_v<T>` is now `monoid<T>`, under
  [lookup-variable-naming](#lookup-variable-naming). `Monoid<T>` is
  unchanged; whether it should be is
  [monoid-registry-spelling](#monoid-registry-spelling).
- 2026-10-19 — steve-downey/typeclass#20: `kleisli_monoid` and
  `lifted_monoid` took their typeclass object as a type and constructed a
  fresh one wherever they needed it, on the stated ground that every
  typeclass object is stateless and empty. Nothing checked that, and a
  caller's object carrying state was silently not consulted, though
  `traverse` consults the policy object it is handed. Both now hold the
  object, `[[no_unique_address]]`, as `lifted_monoid` already held its
  element instance, rather than requiring it to be empty, which would
  have bounded typeclass objects more tightly than
  [registered-instance-state](#registered-instance-state) bounds monoid
  instances. `lifted_monoid` holds it after the element instance, so
  `lifted_monoid<...>{element}` keeps its meaning. `kleisli_monoid`'s
  arrows capture a copy of the object, not `this`, because an arrow
  outlives the monoid that built it. Tests in `induced_monoid.test.cpp`
  pass a logging object to each and fail against the previous header.

---

## registered-instance-state

**Question:** What state may a *registered* monoid instance carry, given
that registration is of an instance, not a type?
**Status:** DECIDED 2026-10-07
**Decided by:** Steve Downey, 2026-10-07, the same day the question was
raised.
**Decision:** No bound. A registered instance may be stateful, and the
library neither forbids it nor tries to detect it. As with every instance
under [monoid-selection](#monoid-selection) point 4, the expectation is that
it is shaped like a stateless object, but that is not a requirement, and a
registered instance may be copied.
**Why:** The registry is open, and there is no structural way to require an
instance to be stateless. A registered instance is also not a useful home
for state that changes results. `monoid_v<T>` is a single
constant-initialized object that every defaulted fold over `T` silently
shares. It does not dispense a resource, so it has nothing to hand out per
fold. Whatever state it holds can matter only by side effect.
Instrumentation, such as counting combines through a pointer to a counter
held elsewhere, is a side effect worth allowing. Forbidding state would
rule it out and would still be unenforceable.
**Consequences:** A result-changing parameter, such as a modulus, belongs on
a passed instance, not a registered one. Nothing enforces that; it is
simply the only place where the parameter can differ between call sites.
**Log:**
- 2026-10-07 — Raised while recording [monoid-selection](#monoid-selection),
  with three candidate answers: empty instances only; any
  constant-initializable state, documented at the registration; or no
  stated bound. Answered the same day: no stated bound, for the reasons
  above.
- 2026-10-07 — The Decision dropped its "must be cheap to copy" clause,
  following the second revision of [monoid-selection](#monoid-selection)
  point 4. Being cheap to copy is now an expectation, not a requirement.

---

## operation-objects

**Question:** Should a caller be able to reach a typeclass operation without
naming the instance it goes through, and if so in what form?
**Status:** DECIDED 2026-08-02; extended to `traverse` and `transpose`
2026-10-10.
**Decided by:** Steve Downey, 2026-08-02, on the `typeclass-operation-cpos`
branch (PR #25); the extension to the two proposed verbs by Steve Downey,
2026-10-10, while merging that branch onto the post-monoid main.
**Decision:** Every typeclass operation, primitive and derived alike, gets an
*operation object*: `fmap(f, v)`, `fold_map(f, v, m)`, `bind(ma, f)`,
`traverse(f, v)`, `transpose(v)` and the rest. Each deduces the type that keys
the lookup from one designated argument, looks the instance up, and calls
through it. This is a fourth lookup mode beside implicit lookup, an explicit
instance argument, and NTTP pinning.

1. **They are not customization points.** Customization stays bundled at
   `functor<T>` and its siblings. There is no per-operation hook, no ADL path
   in, and nothing specializable that makes `fmap` mean other than the
   instance's own `fmap`. The argument for a bundled mechanism in D3200R0
   depends on that difference.
2. **No pinned `_with` objects.** An object takes no explicit template
   arguments, so NTTP pinning is lost on it. Mode 2, the instance called
   directly, already pins and is shorter; a pinned operation object is mode 2
   with more syntax.
3. **`pure` and `kleisli` name their context**, `pure<C>(v)`, because they
   produce a context instead of consuming one and nothing deduces it.
4. **`for_each` gets no object.** It is `traverse` with its arguments in the
   other order, so an object would be a second name for the same call. (The
   2026-08-02 text also gave its collision with `std::for_each`; that reason
   was withdrawn on 2026-10-11, since `invoke` beside `std::invoke` keeps its
   object. See [operation-object-wording](#operation-object-wording).)
5. **`traverse` and `transpose` keep their constraints** as objects, policy
   parameter included, and their wording takes the customization-point-object
   shape, `inline constexpr unspecified traverse;`, with the paragraphs
   restated for a call expression.

**Why:** Two cases are served badly without them. Everything-local code,
where naming a lookup object per typeclass costs a line to save nothing; and
non-template callers, which have no template parameter list to carry mode 3
and so had to open with lookup declarations or become templates for no reason
of their own. An object is also not found by ADL and cannot be overloaded,
which is what makes a lookup-based verb predictable.
**Log:**
- 2026-08-02 — Adopted on the branch, with the reasoning in
  [operation-objects-and-the-lookup-modes.org](operation-objects-and-the-lookup-modes.org)
  and the paper's section of the same name.
- 2026-10-10 — Merged onto main. `fold_map` and `combine_all` take the
  optional trailing instance [monoid-selection](#monoid-selection) gave the
  members, and are not candidates where no instance is registered. `traverse`
  and `transpose` became objects. Wording for the other objects is
  [operation-object-wording](#operation-object-wording).

---

## lookup-variable-naming

**Question:** What are the lookup variables called, and what gives way when
they collide with another name?
**Status:** DECIDED 2026-08-02; extended 2026-10-10.
**Decided by:** Steve Downey, 2026-08-02 (PR #25); the extension to
`accumulating_applicative` and `monoid` by Steve Downey, 2026-10-10.
**Decision:** The lookup variables take the plain names: `functor<T>`,
`applicative<T>`, `foldable<T>`, `traversable<T>`, `monad<T>`, and since
2026-10-10 `accumulating_applicative<T>` and `monoid<T>`. What collides with
them takes the longer, descriptive name: the CRTP bases are
`derive_functor<Impl>` and its siblings. Locals and parameters holding a
looked-up instance are spelled `applicative_map`, `traversable_map`,
`monad_map`, because a local named `applicative` shadows `applicative<T>`.
Every operation and lookup lives in the one library namespace; there is no
nested `typeclass` or `ops` namespace.
**Why:** The lookup variables are the user-facing surface, so a suffix that
dodges a collision is a cost paid in the wrong place. The CRTP bases
`derive_applicative` and `derive_traversable` appear in the wording, so
[proposal-name-case](#proposal-name-case) already required them to be
snake_case; `derive_` also says what they do, and the other three follow them. One namespace for the whole
family is for coherence: a name there means one thing across every typeclass,
which is what lets Applicative provide the Functor names. A nested namespace
was tried on the branch and removed; it lengthened every call site for a
collision that was never going to happen inside a namespace already scoped to
this facility.
**Log:**
- 2026-08-02 — Adopted on the branch, after a nested `ops` and then
  `typeclass` namespace were tried and dropped.
- 2026-10-10 — Applied to everything main had added under the old names,
  and extended to `accumulating_applicative` and to `monoid_v`, now
  `monoid`. The registry struct `Monoid<T>` keeps its name; see
  [monoid-registry-spelling](#monoid-registry-spelling).

---

## empty-predicate-name

**Question:** Does `empty` name Foldable's "holds no elements" predicate, or
is it kept for Alternative's identity?
**Status:** DECIDED 2026-08-02, provisional pending naming review like every
name in D3200R0.
**Decided by:** Steve Downey, 2026-08-02 (PR #25).
**Decision:** Foldable keeps `empty` as the predicate. If Alternative arrives,
its identity is spelled `zero<C>()`, beside `pure<C>(v)` and for the same
reason: both build a context and must name it.
**Why:** The languages with both typeclasses go the other way. Haskell and
PureScript give `empty` to Alternative and call the predicate `null`;
PureScript's `Data.Foldable` re-exports `Control.Plus`'s `empty` beside its
own `null`, which only works because the names differ. Cats gives `empty` to
`MonoidK` and calls the predicate `isEmpty`. But C++ has already assigned the
name: `std::empty`, `std::ranges::empty` and every container's `empty()` are
the predicate, and the language has no nullary-constructor-named-`empty`
convention to protect. Consistency with Haskell would be bought with
inconsistency against the language the code is written in.
**Consequences:** The collision with `std::empty` is real. It is the ordinary
trouble with a short name in a widely used namespace, not something this
design introduced, and the paper calls LEWG's attention to it because a
second claim on the name is cheaper to prevent than to undo.
**Log:**
- 2026-08-02 — Decided on the branch, with the three-language survey.

---

## operation-object-wording

**Question:** Which operation objects get normative wording in D3200R0?
**Status:** DECIDED 2026-10-11
**Decided by:** Steve Downey, 2026-10-11.
**Decision:** Every operation object in a proposed header is specified. That
is `traverse` and `transpose`, and the six Applicative objects: `invoke`, `ap`,
`pure`, `zip_with`, `discard_first` and `discard_second`, in
[transpose.applicative.objects]. Each takes the customization-point-object
shape, `inline constexpr unspecified invoke;`, with `pure` as a variable
template over its context. The Applicative objects are specified as
equivalent to the member call on `applicative<C>`, since the members already
carry the semantics.

1. **Constraints, not Mandates.** Every operation object, in every header and
   not only the proposed ones, is constrained on the call it makes through
   the instance. An unregistered type is a call that does not match, so
   `std::is_invocable` reports it. The `static_assert` naming the missing
   specialization is gone; detectability is worth more than the message, and
   it is what `traverse`, `transpose` and `fold_map` already did.
2. **`invoke` keeps its name** beside `std::invoke`. It is the paper's lead
   verb, and McBride and Paterson's canonical form is that call. The paper
   states the collision for LEWG next to `empty`'s.
3. **`for_each` gets no object because it is redundant**, being `traverse`
   with its arguments swapped. Its collision with `std::for_each` is not the
   reason, since `invoke`'s collision did not cost it its object; see
   [operation-objects](#operation-objects) point 4.

**Why:** The paper already said every proposed operation is an object and
that every operation gets one, while the wording specified two. Each
Applicative object costs one Constraints and one Effects paragraph against a
member that is already specified, so narrowing the paper would have saved
little. The Functor, Foldable and Monad objects are constrained too, but sit
outside the proposed headers and get no wording.
**Log:**
- 2026-10-10 — Recorded OPEN when merging PR #25, with the Applicative
  objects marked `\omit` so the wording generated.
- 2026-10-11 — Decided by Steve Downey: all six specified, constrained rather
  than mandated, `invoke` kept, and the `for_each` rationale reduced to
  redundancy.

---

## monoid-registry-spelling

**Question:** Should the monoid registry struct and its lookup variable be
told apart by more than case?
**Status:** DECIDED 2026-10-11
**Decided by:** Steve Downey, 2026-10-11.
**Decision:** No. `Monoid<T>` and `monoid<T>` both stay. Case is how the
library marks what is proposed: anything that reaches the proposal's text is
snake_case, and implementation names that do not are CapitalCase. `monoid.hpp`
is outside the proposal's headers, and the paper proposes neither Monoid nor
Foldable, so `Monoid<T>` is CapitalCase on purpose. `monoid<T>` is not
proposed either, but it is a lookup variable and is spelled like the ones that
are.
**Why:** The question assumed an initial capital is not a distinction worth
having. Under the naming rule it carries information: it says the name is not
proposed. See [proposal-name-case](#proposal-name-case).
**Log:**
- 2026-10-10 — Recorded OPEN with the `monoid_v` rename.
- 2026-10-11 — Decided by Steve Downey on the naming rule.

---

## proposal-name-case

**Question:** How is a name's case chosen?
**Status:** DECIDED 2026-10-11
**Decided by:** Steve Downey, 2026-10-11.
**Decision:** Anything that reaches the proposal's text is snake_case: proposed
entities, and exposition-only names, which the wording renders in the draft's
kebab-case italic form (`$optional-applicative-impl$`). Implementation names
that do not reach the proposal are CapitalCase, Steve's ordinary style. Case
therefore says whether a name is proposed.
**Why:** The standard library is snake_case, and a proposal's names are read as
the names it would standardize. Keeping implementation detail in a different
case makes it visible at a glance which names a reviewer is being asked to
accept.
**Log:**
- 2026-10-11 — Stated by Steve Downey while settling
  [monoid-registry-spelling](#monoid-registry-spelling) and
  [wording-spec-names](#wording-spec-names).

---

## overloaded-home

**Question:** Is `overloaded` proposed, and if so by which paper and from which
library?
**Status:** DECIDED 2026-10-12
**Decided by:** Steve Downey, 2026-10-12.
**Decision:** P3200 proposes `overloaded`, and it lives here as
`beman::transpose::overloaded`, in `overloaded.hpp`. beman.tree_algorithms and
beman.fingertree use it from here and carry no copies. It keeps its
consteval catch-all, which turns an unhandled alternative into a
`static_assert`. A form without the catch-all, which admits a deliberate
generic fallback, is a separate type with a worse name, proposed only if
required. Candidate names and the remaining points are in
[fallback-overload-set](../coordination/machinery-deduplication.md#fallback-overload-set).
**Why:** It is tiny, but it is just enough code that no one should have to
write it again. It is useful here for writing algebras, and needed even more by
the tree algorithms. This library is the root of the build graph, so putting it
here adds no dependence between the tree algorithms and the finger tree. It is
a recorded exception to proposing only what the three-domain argument forces.
The catch-all is a diagnostic, not a "match anything" case: `overloaded` is
overload resolution (best-match), not case analysis (first-match).
**Log:**
- 2026-10-12 — Decided during the deduplication plan,
  [overloaded-home](../coordination/machinery-deduplication.md#overloaded-home),
  which has the gcc-16 checks of the catch-all's behaviour. Paper text and
  wording are to come; the earlier `overload` proposal (P0051) must be
  addressed.

---

## derived-op-constant-evaluation

**Question:** Are the operations the `derive_*` bases supply usable in a
constant expression?
**Status:** DECIDED 2026-10-12
**Decided by:** Steve Downey, 2026-10-12, in the deduplication plan
([transpose-constexpr-derivations](../coordination/machinery-deduplication.md#transpose-constexpr-derivations)).
**Decision:** Yes. Every operation of `derive_functor`, `derive_foldable`,
`derive_applicative`, `derive_traversable` and `derive_monad` is declared
`constexpr`, as are the standard instances' bases for `std::optional` and
`std::vector`, the registered `Monoid<std::string>` and
`Monoid<std::vector<T>>`, `monoid_identity` and `monoid_combine`. Each
operation is pinned by a `static_assert` in its test.
**Why:** The coding rules already require `constexpr` wherever an API can
meaningfully be constant-evaluated, and the bases' operations could be but
were not declared so. beman.tree_algorithms registers its layer functors
through `derive_functor`, and its rules (DEV-04) require every CRTP-derived
operation to be `constexpr` at declaration with `static_assert` coverage; its
own copy met that, so moving onto transpose's base must not lose it.
**Log:**
- 2026-10-12 — Applied. One known limit: `fold_left` and `fold_right`, when
  derived through `fold_map`, compose `std::function` endomorphisms
  (`left_compose_monoid`, `right_compose_monoid`), which cannot be
  constant-evaluated. They are `constexpr` and forward to a native
  `fold_left`/`fold_right` in a constant expression; the derived path is not.
  Replacing `std::function` there is open.
- 2026-11-01 — Observed by stage
  [instance-laws](transpose-surface-plan.md#instance-laws), which planned
  to run its `consteval` law checkers over every registered instance: the
  bases are `constexpr`, but the basis operations of three instances are
  not. `expected_applicative_impl`, `accumulating_expected_applicative_impl`
  and `ExpectedMonadImpl` (`pure`, `invoke`, `bind`), `array_applicative_impl`
  (`pure`, `invoke`) and `ZipListApplicativeImpl` (`pure`, `invoke`, and
  `zip_list`'s own `repeat` and `operator==`) are declared without it, so
  calling them through a `constexpr` base in a constant expression fails.
  This entry's decision names only `std::optional` and `std::vector`, so
  this is a gap beside it rather than a contradiction of it. Not patched by
  that stage, which is test-only: its laws for those three instances run at
  runtime under `REQUIRE`, through the same `constexpr` per-law checkers,
  and the test records which. Adding `constexpr` to those instances (and the
  test `Identity`, done in that stage) would move them to `static_assert`
  with no other change.

---

## instance-placement

**Question:** Where must an instance be declared, given that a
specialization of a lookup variable has to precede its first use in every
translation unit that uses it, with no diagnostic required?
**Status:** DECIDED 2026-10-19
**Decided by:** Steve Downey, 2026-10-19, on
[steve-downey/typeclass#14](https://github.com/steve-downey/typeclass/issues/14).
**Decision:** Three parts.

1. A program owner who wrote neither the type nor the typeclass must be
   able to opt the type in. That is supported, and its hazard is
   documented rather than designed away. Declaring the instance in the
   program's own namespace does not change the hazard: it is a
   specialization of the library's lookup variable wherever it is written.
2. An instance for a standard library type is declared with the type. The
   `array` instance is available whenever `<array>` is included, the way
   `tuple_size` is ([array.syn]), and the lookup variable it specializes
   comes with it. The typeclass's header does not include the standard
   containers and vocabulary types it has instances for. Only `import std;`
   brings in everything.
3. In the reference implementation, which cannot add to `<array>`, one
   header per standard type stands in for the standard header: `array.hpp`,
   `expected.hpp`, `optional.hpp`, `sequence.hpp` (for `<vector>`),
   `simd.hpp` and `string.hpp`. Including one is the program's obligation.
   The umbrella `beman/transpose.hpp` includes them all.

**Why:** A partial specialization must be declared before the first use
that would cause an implicit instantiation, in every translation unit in
which such a use occurs, and no diagnostic is required
([temp.spec.partial.general]/1; [temp.expl.spec] for explicit
specializations). A translation unit that probes `invoke` on a `std::array`
and only then includes `array.hpp` is ill-formed, as is a program in which
one translation unit sees the instance and another does not. GCC 16
diagnoses the first (`partial specialization ... after instantiation`);
Clang 23 silently keeps the stale answer. A type's author can put the
instance in the type's header, and then any code that can name the type
sees it: `zip_list.hpp`, `sender.hpp` and `simd_lanes.hpp` do. A third
party has no such home. Forbidding third-party instances would remove the
way a program adapts two libraries to each other without either knowing
about the other, which is too much to give up. For the standard's own
types, putting every instance in the typeclass header would make it pull
in the containers it serves; putting it with the type is what the
standard already does for `tuple_size`.
**Consequences:** The guidance for authors is in
[typeclass-object-pattern.md](typeclass-object-pattern.md#where-an-instance-is-declared).
The paper states the header placement for each standard instance in its
wording introduction, by hand until the wording generator can place it.
**Log:**
- 2026-10-19 — Raised as steve-downey/typeclass#14, with two options:
  declare each standard instance in the typeclass's header, or keep the
  split and document the include obligation. Decided the same day: neither
  as stated. Third-party instances are supported and documented; standard
  instances go with the standard type, which the implementation
  approximates with its per-type headers.
- 2026-10-19 — Applied to the implementation, on
  [steve-downey/typeclass#28](https://github.com/steve-downey/typeclass/issues/28).
  The first version of this entry kept the `optional` instance in
  `apply.hpp`, as harmless. It was not the only one: `functor.hpp` declared
  the `optional` and `vector` functors, `monad.hpp` the `optional` monad,
  `monoid.hpp` `Monoid<std::string>` and `Monoid<std::vector<T>>`, and
  `detail/typeclass_base.hpp` included `<array>` and `<optional>` for
  helpers only those instances use. All of them now live in the per-type
  headers above, `optional.hpp` and `string.hpp` being new. `make_array`
  moved to `detail/make_array.hpp`. `to_vector` folds under a monoid of
  `fold.hpp`'s own rather than the registered vector one.
  `traverse.hpp` includes `optional.hpp`, because `traversable_impl`
  probes with the `optional` applicative. The wording for the `optional`
  instance moved from [transpose.applicative.optional] to its own
  [transpose.optional], beside [transpose.array] and [transpose.expected].
  Tests and examples that used these instances through a typeclass header
  alone stopped compiling and now include the instance header, which is
  the obligation working as intended.

---

## umbrella-header-location

**Question:** Where does a package's umbrella (convenience) header live?
**Status:** DECIDED 2026-10-19
**Decided by:** Beman project guidance from a catch-up on 2026-10-19,
relayed by Steve Downey on
[steve-downey/typeclass#29](https://github.com/steve-downey/typeclass/issues/29).
**Decision:** One level up from the package directory, named for the
package: `beman/transpose.hpp`, `beman/tree_algorithms.hpp`,
`beman/fingertree.hpp`. The old paths are gone, with no forwarding headers,
because nothing has been released.
**Why:** A Beman package owns every extension of its name under `beman/`,
not just the bare name and the directory, so `beman/transpose.hpp` cannot
collide with another package. It is also the spelling a user reaches for.
**Consequences:** An umbrella header only includes. `transpose.hpp` used
to define the `transpose` operation object as well, and was the wording
source for [transpose.alg.transpose]; both moved to `traverse.hpp`, after
`traverse`, which is the operation it is defined in terms of. The wording
is unchanged.
**Log:**
- 2026-10-19 — Applied to all three packages.
---

## unit-payload-spelling

**Question:** How does a context with no value participate: `expected<void,
E>` as a context, a `void`-returning function handed to `traverse`, and the
result of traversing with such a function?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed
answer on 2026-11-01.
**Decision:** The unit is `std::monostate`. The element type of
`std::expected<void, E>` is `std::monostate`, registered beside the `expected`
instance, so the `void` context is an applicative and a monad at the same
grade reading as the valued form. A callable returning `void` yields
`std::expected<void, E>` from every `expected` object: `void` stays `void` in
the carrier, and only the element reading is the unit. A `void` operand hands
its callable `std::monostate{}`; `bind` hands its continuation the same. The
object over `std::expected<void, E>` maps `pure(std::monostate)` back to
`std::expected<void, E>`, so that the element reading and `pure` round-trip;
on every other object `pure(std::monostate)` is `expected<monostate, E>`, a
user's own type. `traverse` with `f : T -> expected<void, E>` yields the
structure of units, `expected<vector<monostate>, E>` for a vector, because
every traversal preserves shape. No effect-only form (`traverse_`, `for_`) is
added: it would be the first operation in the library that discards the
structure, and a caller who wants `expected<void, E>` maps the result with a
`void` callable. It is deferred until a caller asks, not refused.
**Why:** `std::monostate` is the unit the standard already has, is regular,
and is what `std::variant` means by the same thing; a second unit type would
be two units that do not convert. Making `void` itself the element would
break every probe that hands an element to a callable, and admitting `void`
into `holdable_value` would make `optional<void>` a context. Keeping `void`
in the carrier and the unit in the reading is libfn's rule ("void stays void
on a plain side") and is what makes `f : T -> expected<void, E>`, the most
common fallible function in real code, traverse without ceremony.
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.1). Today `holdable_value` refuses a
  `void` result and `applicative_value_t<std::expected<void, E>>` is `void`, so
  `pure` cannot be probed and the context is unusable. The validation-pass and
  IO shape, `f : T -> expected<void, E>`, is the most common fallible function
  in real code, and a reviewer will write it in their first example.
  libfn's rules, for reference: `void` stays `void` on a plain side and enters
  a sum or product as the nullary product `pack<>`, which is the unit.
  *Proposed resolution:* name a unit type (own, or `std::monostate`); let the
  element type of a `void`-valued context be that unit; let `traverse` with a
  `void`-returning effect either yield the structure of units, or add the
  `traverse_`/`for_` shape that yields `C<unit>` and drops the structure. The
  second form is the one callers actually want, and it is what makes
  `for_each` with an effectful function meaningful. Which of the two, or both,
  is the open part.
- 2026-11-01 — Shipped by stage
  [unit-and-closure](transpose-surface-plan.md#unit-and-closure): the unit
  traits and the `void`-aware cores in `expected.hpp`, tests in
  `expected.test.cpp` and `traverse.test.cpp`, and golden section 10 of
  `baseline_deduction.test.cpp`. Known edge, not addressed here: `fmap` with
  a `void` callable over an `expected` resolves through the monad's derived
  `fmap`, whose continuation is `pure . f`, and `pure(void)` fails the
  constraint softly; the applicative `map` route handles it. A follow-up if
  anyone meets it.

---

## generic-closure-at-empty-grade

**Question:** Must generic code over graded contexts stay well-formed at the
empty grade, and how, given that ∅ is spelled as the bare value
([empty-grade-spelling](#empty-grade-spelling))?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed
answer on 2026-11-01.
**Decision:** Yes, through the uniform spelling. `fallible` (the answer to
[uniform-form-surface](#uniform-form-surface)) is how generic code reaches
`expected<T, error_set<>>`, and `recover` on that type is vacuous: a separate
overload returns its operand, invokes nothing, places no requirement on the
handler, not even that it be callable, and waives the membership check of
`HANDLED` against the grade, since the grade is empty. `HANDLED` is still
annotated and still required to be non-empty. The general `recover` is
constrained to non-empty grades so that the two overloads are complementary
by constraint and the general one's return type is never substituted at the
empty grade. Later error-side operations follow the same rule. The framework
still never materializes the uniform form; a user writes `fallible`.
**Why:** A recovery step written once for every grade must not become
ill-formed because an upstream stage proved failure impossible; that is
libfn's load-bearing principle and the one place bare `T` as the empty grade
has a cost. Paying it with an explicit spelling keeps the cost where the
decision put it, in the user's hands, and keeps the sentinel of
[empty-grade-spelling](#empty-grade-spelling) intact. Waiving the check only
at the empty grade is recorded as a scoped exception under
[recover-grade-inference](#recover-grade-inference).
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.2). libfn's load-bearing
  principle: `or_else` on `expected<T, copack<>>` is vacuously well-formed and
  asks nothing of its handler, not even that it be callable, so a recovery
  step written generically does not become ill-formed because an upstream
  stage statically proved failure impossible. Bare `T` as ∅ is the right call
  for an open boundary and is not in question here; its cost is that
  `recover<...>` on the ∅ fiber is ill-formed, because there is no `expected`
  to recover. *Proposed resolution:* the uniform spelling
  ([uniform-form-surface](#uniform-form-surface)) is made reachable from
  generic code, and `recover` and any later error-side operation are vacuous
  on it: the handler is neither invoked nor instantiated, and the result is
  the operand. The framework still never materializes the uniform form on a
  user's behalf; the sentinel of empty-grade-spelling is untouched.
- 2026-11-01 — Shipped by stage
  [unit-and-closure](transpose-surface-plan.md#unit-and-closure): the
  vacuous `recover` overload in `error_set.hpp`, the constraint on the
  general one, and the `settle` generic-code test in `error_set.test.cpp`,
  instantiated at a real grade and at the empty grade.

---

## licensed-context-crossings

**Question:** Which moves of a value between contexts of different grade
models, or between a graded context and an ungraded one, are licensed, and by
what rule?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed
answer on 2026-11-01.
**Decision:** A crossing is a deliberate, named move of one value from one
carrier into another; it is not a mixing point, and
[cross-model-mixing](#cross-model-mixing) is untouched by it. A crossing is
licensed in exactly two cases. First, when it loses no information, which is
the case exactly when the source is at its model's bottom: a value that
cannot fail enters any fallible context, and the identity carriers of two
models (`expected<T, error_set<>>` and the Boolean model's `Fallible<T,
never_fails>`) cross in both directions with nothing asked. Second, on the
failure path through a handler: entering a context whose failure state
carries more than the source's needs a handler that **supplies** it (an
error for an empty Boolean value); entering one whose failure state carries
less needs a handler that **consumes** what would be dropped (the error set,
on the way to a Boolean value). Success values pass through every licensed
crossing unchanged, and the handler is never asked on the success path. The
rule is stated against models, not carriers: it reads the source's grade
and the target's, never the carrier names. No operation ships. The rule is
demonstrated test-only in `laws.test.cpp` against the Boolean model's
`Fallible`, and a future `into<C>` must satisfy it.
**Why:** Without a stated rule every future question about `optional` and
`expected` together re-derives it from the lattice, and the lattice is the
wrong instrument: the two models share none, and what decides whether a
move is honest is whether information is lost. libfn's identity cluster is
the evidence that the rule fits on a page. Stating it against models keeps
the tripwire of stage
[context-crossings](transpose-surface-plan.md#context-crossings) intact:
nothing here registers `std::optional` as graded, which remains
[optional-grade-model](#optional-grade-model)'s own question.
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.3).
  [cross-model-mixing](#cross-model-mixing) forbids mixing at a mixing point
  and stands. This asks a different question: a deliberate, named move of one
  value from one carrier to another. libfn's rule is about information, not
  lattices. An infallible context may enter any fallible one on the success
  path, because nothing is lost. Two fallible contexts may bridge only on the
  failure path, through a handler that names the target and supplies what the
  target needs (an error for an `optional`'s empty state, or nothing for an
  `expected`'s error). This is the answer
  [optional-grade-model](#optional-grade-model) is circling: `optional` and
  `expected` do not share a lattice, but a crossing from the two-point model
  into the error-set model is lossless in one direction and needs a witness in
  the other. *Proposed resolution:* a decision stating the rule, a test-only
  demonstration of the `optional` to `expected` lift under it, and no new
  operation until a client needs one.
- 2026-11-01 — Shipped by stage
  [context-crossings](transpose-surface-plan.md#context-crossings): the
  `context_crossing` section of `laws.test.cpp`, with `into_expected` and
  `into_fallible` as the demonstration, a concept pinning that a lossless
  crossing exists without a handler and a lossy one does not in either
  direction, and runtime tests that the handler is asked exactly on the
  failure path. `cross-model-mixing`'s tests are unchanged. The
  demonstration uses `Fallible`, not `std::optional`; the tripwire did not
  fire.

---

## heterogeneous-arm-elimination

**Question:** Does the library provide an overload-set elimination whose
result type is the join of the arms' result types, so that a visitor over a
sum may have heterogeneous arms without the user naming the union?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed
answer on 2026-11-01; the name and the order rule by the stage.
**Decision:** Yes: `eliminate(variant, arms)` in `eliminate.hpp`, beside
`overloaded`. Its result is the join of the arms: the one type every arm
returns when their decayed results agree, otherwise `std::variant` of the
distinct results **in alternative order**, deduplicated by identity and not
sorted, holding the result at the position of its type. `eliminate_indexed`
passes `std::in_place_index_t<I>` to the arm as well, for arms that must tell
two alternatives of one type apart or want the position as a template
argument. An alternative no arm accepts is a compile error naming it, with
`overloaded`'s consteval catch-all counted as a missing arm. The join is a
value: no operation object, `grade_of` or `rebind_grade` reads it, per
[value-side-grading](#value-side-grading). The header is proposed with
`overloaded` ([overloaded-home](#overloaded-home)) and, like it, has no
wording yet.
**Why:** `std::visit` requiring one result type is the pain in both clients:
an algebra over a variant-shaped layer in `tree_algorithms` spells the layer
type on every arm, and a visitor whose arms produce different things names
their union by hand. Alternative order rather than canonical order is forced
by the first client: the join of arms that rebuild a `variant<Zero,
Succ<B>>` must be exactly that type, which a sorted set would not be. That
is a divergence from the plan's "built on the canonical set", logged below;
the Why held and the What did not, so only the deduplication is shared with
the error set.
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.4 and §4). `std::visit` requires
  every arm to return one type, which is the pain point libfn's `apply`,
  `apply_r<copack_for<...>>` and copack `transform` exist to remove. In this
  tree the pressure is a fold algebra over a variant-shaped layer in
  `tree_algorithms`, where the arms return different types and the user
  unifies by hand. The same join-of-arms result type is what a total
  eliminator for `error_set` needs (see the 2026-10-30 entry under
  [multi-witness-elimination](#multi-witness-elimination)). *Proposed
  resolution:* one mechanism beside `overloaded`, not in the grade algebra,
  whose result is the canonical set of the arms' results when they differ and
  the common type when they agree; `apply_type`'s idea of passing the
  injection tag to the arm is taken with it. Whether that canonical set is
  `error_set` or a sum of the same shape with a different name is answered by
  [value-side-grading](#value-side-grading) and
  [canonical-set-home](#canonical-set-home).
- 2026-11-01 — Divergence under the protocol of stage
  [set-elimination](transpose-surface-plan.md#set-elimination): the plan's
  deliverable said the join-of-arms type is "built on the canonical set".
  Canonical means sorted, and a sorted join of `Zero` and `Succ<B>` is not
  `NatF<B>`. The What was false and the Why true, so the join deduplicates in
  alternative order and shares only `list_dedupe` with
  [canonical-set-home](#canonical-set-home)'s header. Shipped: `eliminate.hpp`,
  `eliminate.test.cpp`, and a layer test in
  `tests/beman/tree_algorithms/functors.test.cpp`. The name `eliminate` was
  chosen over `visit_join` and `match`: it is the term the rest of this log
  uses for consuming a sum, and `match` is the pattern-matching proposals'.
- 2026-10-31 — Refined by the expanded challenge under
  [multi-witness-elimination](#multi-witness-elimination): the `error_set`
  eliminators sketched there return an accumulator or a single error type,
  so they do not need the join-of-arms result type after all. This slug is
  the `std::visit` problem alone, over `std::variant` and the variant-shaped
  layer in `tree_algorithms`, and its result type is the deduplicated set of
  the arms' results per the shape note under
  [value-side-grading](#value-side-grading). The two slugs still share stage
  [set-elimination](transpose-surface-plan.md#set-elimination) because they
  share the exhaustiveness check and the `overloaded` diagnostic, not a
  result type.

---

## value-side-grading

**Question:** Is a grade ever carried on the value side of a context, as
libfn carries a canonical sum on its success side? Concretely: does any
operation in the library *read* a sum on the value side as a grade, by
computing it with `grade_of`, re-indexing it with `rebind_grade`, joining it
across `bind` or `invoke`, or lifting `fmap` through it one alternative at a
time? A `std::variant` sitting in the `T` of `std::expected<T, E>` is a value
and raises none of this. The question is whether the algebra ever treats it
as more than a value.
A ruling has to answer four sub-questions, in this order:
1. *Production.* Which operations, if any, produce a value-side sum where no
   input carried one? The candidates are the disjunction of
   [alternative-disjunction-semantics](#alternative-disjunction-semantics)
   over operands with different value types, and the eliminator of
   [heterogeneous-arm-elimination](#heterogeneous-arm-elimination) when its
   arms disagree. `traverse`, `invoke`, `bind` and `fmap` produce one result
   type per structure and are not candidates.
2. *Shape.* When such a sum is produced, is it a canonical set of types,
   deduplicated and in canonical order, or a positional sum that keeps
   repeated types in the order written? And is it spelled `std::variant`,
   `error_set`, or a third type?
3. *Reading.* Having produced it, does any later operation read it as a
   grade? This is the question proper. Grading means the algebra tracks the
   sum through what follows: `bind` taking one continuation per alternative
   and joining their results, `fmap` distributing over the alternatives,
   `invoke` expanding a conjunction into a sum of products. A sum no
   operation reads this way is a `T`.
4. *Identity.* If the value side is graded, what is its identity carrier,
   the analogue of libfn's `just`? [empty-grade-spelling](#empty-grade-spelling)
   spells the empty error grade as bare `T`; a graded value side needs its
   own spelling, and a context infallible on both sides is a bare value.
**Status:** DECIDED 2026-10-31
**Decided by:** Steve Downey.
**Decision:** No, for now. No operation reads a value-side sum as a grade.
Where an operation yields one of several value types, the disjunction of
[alternative-disjunction-semantics](#alternative-disjunction-semantics) and
the eliminator of
[heterogeneous-arm-elimination](#heterogeneous-arm-elimination), the result
is a `std::variant` over the deduplicated types, or the common type when they
agree, and from then on it is an ordinary value: `fmap` receives the whole
variant, `bind` takes one continuation, nothing joins or distributes. A user
who wants a classifier-shaped success writes the sum type by hand.
**Why:** Steve is unconvinced that joining per-alternative continuations
automatically is worth more than a hand-written sum type, and finds combining
unrelated functions into one dispatch under-motivated. The considerations in
the log stand as the fuller argument: the boundary handles errors alike, so a
set fits there and not on the value side; deduplication loses provenance for
values; distribution grows the result type that shape preservation exists to
hold fixed. "For now" is the reopening condition in the log: a client that
writes the variant and its continuations by hand repeatedly along a pipeline.
**Log:**
- 2026-10-30 — Raised in discussion of the libfn comparison
  ([review](review/libfn-comparison.md) §4), with the Tolstoy framing: all
  happy families are alike, each unhappy family is unhappy in its own way. The
  argument for grading the value side is that a classifier's success is one
  of several kinds, each wanting its own continuation. The argument against:
  errors are handled alike at a boundary while values meet continuations that
  differ per kind, so the sum multiplies at every branch; idempotence is right
  for errors and often wrong for values, which carry positional meaning
  (libfn restricts value sums to distinct tag types for this reason, and keeps
  its product positional); and distribution expands a conjunction into a sum
  of products nobody asked for. *Proposed resolution:* no. `traverse` and
  `invoke` produce one result type per structure, which is the right contract
  for a shape-preserving library. The heterogeneous-arms problem is an
  eliminator problem, taken up by
  [heterogeneous-arm-elimination](#heterogeneous-arm-elimination); the
  disjunction case waits for
  [alternative-disjunction-semantics](#alternative-disjunction-semantics),
  where a positional sum of the two operand types is the honest answer.
- 2026-10-31 — Expanded at Steve's request into the four sub-questions above
  and the considerations here, so that stage
  [failure-side](transpose-surface-plan.md#failure-side) rules on a stated
  question rather than a slogan.
  *The case for grading the value side,* as libfn makes it. A classifier's
  success is one of several kinds: a parser or decoder returns a tagged
  result, and dispatch on the tag is the next step. With a graded value side
  the continuation is written per alternative and the result types join
  without the user naming the union; a recovery may move into a different
  type; the carrier is lawful over a sum because the sum is in the algebra.
  These are real conveniences and libfn's tests exercise every one.
  *The case against,* in three parts. First, the asymmetry the Tolstoy line
  names. Errors are handled alike at a boundary: logged, reported, mapped to
  one code, or recovered from. The handler for an error set rarely cares
  which alternative it has beyond selecting an arm, so membership is all the
  boundary asks of the type, and a set is the right abstraction. Values meet
  continuations that differ per kind and whose results feed further
  continuations, so a value sum is not the context of a computation but its
  result, and the type that describes a result is the user's. Second,
  idempotence. A canonical set collapses two alternatives of one type into
  one. For errors that is right: two sources that may each raise `errc`
  give a grade that may raise `errc`. For values it loses provenance when
  two alternatives share a type but mean different things. libfn avoids
  this by requiring distinct tag types in a value copack, which is to say
  the user supplies the distinct types a `std::variant` would have carried
  anyway. The 2026-10-30 entry's "positional meaning" objection applies to
  products, where position is the whole content, and is withdrawn for sums;
  see the note on shape below. Third, distribution. The conjunction of a
  graded value side with anything else is a sum of products, and libfn
  implements the Cartesian expansion. No client of this library wants it,
  and it is exactly the growth in result type that a shape-preserving
  `traverse` exists not to have.
  *On shape,* answering sub-question 2 independently of 3. When the
  eliminator's arms return `int`, `int` and `std::string`, the useful
  result is "an `int` or a `std::string`", not a three-way positional sum
  with two indistinguishable `int` slots. The join of arms therefore
  deduplicates, and arms that all agree collapse to the common type, as
  `std::visit` already demands. The same holds for the disjunction of two
  `optional<int>`. Deduplication is a property of the type computation and
  does not by itself make the value side graded. The stage
  [set-elimination](transpose-surface-plan.md#set-elimination) tripwire,
  which had drawn the line at deduplication, was rewritten on 2026-10-31 to
  draw it at reading.
  *What would move the proposed answer.* A client in this tree, or a user
  pattern documented against the library, whose shape-preserving operation
  naturally yields one-of-several and who today writes the `std::variant`
  and its per-alternative continuation by hand repeatedly along a pipeline,
  not once at an elimination site. The `tree_algorithms` fold layers are
  elimination sites and do not qualify. A parser or decoder client would.
  None exists at the time of writing.
  *What a ruling of no must still state,* so the stages that depend on it
  are not left guessing. The value-side result of a heterogeneous
  disjunction is `std::variant` over the deduplicated operand value types,
  or the common type when they agree. The eliminator's join of arms is the
  same computation. Neither is read by `grade_of`, `rebind_grade`,
  `mixes_with_model` or any operation object, and `fmap` over such a result
  receives the whole `std::variant`. [canonical-set-home](#canonical-set-home)
  then owns one deduplicating type-list computation shared by the error set
  and by these two value-side uses: shared machinery, not shared meaning.
  *Proposed resolution:* unchanged, no.
- 2026-10-31 — Answered by Steve: no, at least for now. Stage
  [failure-side](transpose-surface-plan.md#failure-side) no longer rules on
  this; it assumes it.
- 2026-11-01 — Confirmed in stage
  [set-elimination](transpose-surface-plan.md#set-elimination): `eliminate`'s
  join-of-arms result is a `std::variant` that nothing reads as a grade, and
  the shape sub-question's order is settled as alternative order, not
  canonical, for the reason logged under
  [heterogeneous-arm-elimination](#heterogeneous-arm-elimination). The
  tripwire did not fire.

---

## failure-injection-spelling

**Question:** What generic operation enters the failure state of a graded
context, as the dual of `pure`, and how does it relate to the `zero<C>()`
planned for Alternative?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed
answer on 2026-11-01.
**Decision:** `raise<C>(e)`, an operation object parameterized on the
context for the reason `pure<C>` is: it builds a context rather than
consuming one, so no argument carries it. It dispatches to the applicative
object's own `raise`. For the error-set model, the object over
`expected<T, E>` raises at the join of its grade with the grade `e`'s type
alone would carry, spelled lazily: raising the declared alternative yields
`expected<T, E>` verbatim, a different alternative widens to an error set,
and a raised error set contributes its members; the uniform spelling of the
empty grade acquires its first alternative; the void context raises like any
other; both `expected` objects share one `raise`. `zero<C>()` is the
witness-free failure state and the identity of Alternative's disjunction,
decided under the same rule and spelled alongside: `optional` has one,
dispatching to the object's `zero`; `expected` has none, because its failure
state needs a witness, which is what `raise` supplies. A context that cannot
fail has no `raise`. Both absences are constraints that do not match.
**Why:** `pure` without its dual leaves generic graded code unable to fail
without naming the carrier, which is the one thing generic code cannot do.
The grade reading is the one the cores already use, so `raise` adds no new
rule to the algebra. Deciding `raise` and `zero` together keeps "builds a
context, so names it" in one place, and keeps `zero` from being invented a
second time when Alternative arrives.
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.5). `pure<C>(v)` builds the success
  side generically and `grade_subsume` widens, but nothing generic injects an
  error: a caller writes `std::expected{std::unexpect, error_set<...>{e}}` by
  hand, which names the carrier and so is not generic. libfn spells this as
  `fail` (value to error, within the existing grade) and `unexpected{...}` at
  the carrier. The MonadError name is `throwError`. *Proposed resolution:* a
  `raise<C>(e)` operation object, parameterized on the context for the reason
  `pure` is, with the grade of the result the singleton of `e`'s type joined
  into `C`'s grade; `zero<C>()` for Alternative is the same shape and the two
  are decided together under one rule ("builds a context, so names it").
- 2026-11-01 — Shipped by stage
  [failure-side](transpose-surface-plan.md#failure-side): `raise` on both
  `expected` applicative objects with `raise_result` as the grade rule, `zero`
  on the `optional` object, the `raise<C>` and `zero<C>` operation objects in
  `apply.hpp` beside `pure<C>`, tests in `expected.test.cpp` and
  `operation_objects.test.cpp`, and golden section 11 of
  `baseline_deduction.test.cpp`. The goldens of sections 1 to 10 are
  untouched.

---

## alternative-disjunction-semantics

**Question:** When Alternative arrives, what are the value-side and
error-side semantics of its disjunction, and does an infallible operand make
the disjunction total?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed
answer on 2026-11-01; the typeclass itself deferred by the stage, then
shipped as evidence the same day on Steve's ruling ("Do Alternative").
**Decision:** The semantics, decided before the typeclass so that it had
nothing left to decide when written. `alt(a, b, ...)` yields the
leftmost operand that holds a value. *Value side:* when the operands' value
types agree, that type; when they differ, `std::variant` of the distinct
value types in operand order, deduplicated by identity, the same join
`eliminate` computes, and not read as a grade
([value-side-grading](#value-side-grading)). *Error side:* the disjunction
fails only when every operand fails, and its error is then every operand's
evidence combined, at the join of the operands' grades, exactly as the
accumulating applicative combines; for `error_set` that is the witnessed
union. *Annihilation:* an operand that cannot fail, a bare value or the
uniform spelling of the empty grade, makes the disjunction total: the result
is the bare value type, or the variant join of value types with no failure
alternative. *Identity:* `zero<C>()` where `C` has one. *Laws:* `zero` is a
two-sided identity of `alt`; `alt` is associative; left catch,
`alt(pure(a), x) == pure(a)`; and the annihilation rule. The operator
spelling is left to libfn; this library's verbs are named. The typeclass,
`derive_alternative<Impl>` in `alternative.hpp` with the n-ary `alt` as
basis and `zero` as a basis operation where the context has one, ships as
**evidence**, on the same footing as Monad: decided, implemented, unproposed,
and never framed as rejected. It stays unproposed until a client calls `alt`.
**Why:** libfn's `|` is a complete algebra and the duality with `&` is what
a typeclass needs to state the laws; writing them down now costs a
paragraph and spares the typeclass a second design pass. The error side as
the accumulating union rather than a product type keeps every failure's
evidence in the one carrier `error_set` already is, instead of inventing a
product carrier for one verb. Deferring the typeclass follows the
coordination rule that nothing ships silent: `alt` has no caller in the
tree today, and a shipped-but-unproposed Alternative would need the
evidence label Monad carries without Monad's proof-of-mechanism reason.
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.6). `first_monoid` in `monoid.hpp`
  is the Alternative monoid for `optional`, already present without the
  typeclass. libfn's `|` is a complete algebra: values sum into a canonical
  set, errors multiply into a product reached only when every operand failed,
  the leftmost success wins, and an infallible operand annihilates the error
  channel so the whole disjunction folds into the identity cluster. Its
  duality with `&` (values multiply, errors sum) is what a typeclass needs to
  state the laws. *Proposed resolution:* take the algebra and leave the
  operator spelling; for the value side, follow
  [value-side-grading](#value-side-grading): a positional sum of the operand
  value types where they differ, the common type where they agree. The
  `empty`/`zero` naming note in `functor.hpp` is the standing decision on the
  identity's name.
- 2026-11-01 — Decided by stage
  [failure-side](transpose-surface-plan.md#failure-side) as above. The
  "positional sum" of the 2026-10-30 entry is refined to the variant join in
  operand order, deduplicated, matching
  [heterogeneous-arm-elimination](#heterogeneous-arm-elimination). `zero`
  shipped; `alt` did not. The stage's tripwire did not fire: nothing here
  reads a value-side sum as a grade.
- 2026-11-01 — Steve ruled the typeclass in: "it's better to continue to
  make sure anything I might want is still working and not blocked by other
  decisions." Shipped as evidence on branch `alternative`:
  `include/beman/transpose/alternative.hpp` (`derive_alternative<Impl>`,
  the `alternative<T>` lookup, `alternative_impl` and `alternative_object`,
  the `alt` operation object), instances for `optional` and `expected` in
  their headers, the five laws as `check_alternative_laws` in the harness
  (compile-time for `optional`, runtime for `expected`), golden section 12
  of `baseline_deduction.test.cpp`, and `alternative.test.cpp`. Four
  divergences from the Decision's sketch of the typeclass, each a
  consequence of writing it down:
  1. **The basis is `alt`; `zero` is a basis operation where the context
     has one**, not a required half of the basis. `expected` has a
     disjunction and no identity, and it is the one instance on which the
     error-side rule has any content; requiring `zero` would have excluded
     it. An instance without `zero` is a semigroup, and the two identity laws
     are vacuous for it rather than false. `alternative_impl` therefore
     requires only `alt`.
  2. **`alt` is n-ary at the basis**, not a binary basis folded by the base.
     Folding nests the value join -- `variant<variant<A, B>, C>` where
     `variant<A, B, C>` is meant -- and only the instance sees all of its
     operands at once. The base derives nothing today; it exists so that the
     lookup, the concepts and the operation object have the family's shape.
  3. **`first_monoid` is not re-expressed through the instance.** Doing so
     makes `monoid.hpp` include `optional.hpp` and so `apply.hpp`, which
     fingertree, a consumer of `monoid.hpp` alone, has no use for. The
     equivalence is pinned instead: `first_monoid<T>::combine` equals `alt`
     over `optional<T>` and its `identity` equals `zero`, in
     `alternative.test.cpp`, with the applicative's `zero` documented as the
     identity `first_monoid` folds with.
  4. **The shape of a disjunction is fixed**: at least two operands; every
     operand but the last is a carrier of the one context; the last is a
     carrier or an operand that cannot fail -- a bare value, or for
     `expected` the uniform spelling at the empty grade, which holds a value
     by construction and whose holding one is the operation's precondition.
     An operand after one that cannot fail would never be consulted while
     its type still entered the join, so it is a constraint that does not
     match. A carrier of another context is never read as a bare value, so a
     mistaken mixture is a constraint failure and not a silent annihilation
     of the error channel.
  Two readings the Decision left implicit are now fixed by the
  implementation: on `expected`, when every operand fails and the
  alternative has one slot, the leftmost witness is kept, which is what
  `error_set_combine` does per type and what makes the fold associative; and
  the void context takes part with the unit, `void` staying `void` when every
  operand is a `void` expected, as the cores keep it. The tripwire did not
  fire: the laws type-check without reading a value-side sum as a grade. The
  goldens of sections 1 to 11 are untouched; the wording is regenerated for
  the two instance headers and is unchanged in content, the instances being
  `\omit`ted as Monad's are.

---

## canonical-set-home

**Question:** Where does the canonical type-set machinery live: inside the
`error_set` model, or beside the grade framework where a second model or a
value-side sum can reuse it?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed answer
on 2026-11-01.
**Decision:** A header of its own beside `grade.hpp`:
`include/beman/transpose/detail/canonical_set.hpp`, holding `type_list` and
its operations, `canonical_t`, the interim name order with its collision
check, set difference and concatenation. It is `detail` for now and becomes
public when stage
[set-elimination](transpose-surface-plan.md#set-elimination) gives it a
second client. It carries no error vocabulary. `error_set.hpp` includes it
and keeps only what names `error_set`: `error_set_from_list`,
`error_set_of_list_t`, and the two traits the class's Mandates name.
`grade.hpp` does not include it, and the law harness still includes
`grade.hpp` alone. The order's ABI key lands here too; see
[type-order-abi](#type-order-abi).
**Why:** [grade-generality](#grade-generality) says the framework is free of
error vocabulary, and the set is the half with none in it; kept under the
model, the one reusable datum was the model's private property. libfn's
single `copack` serving error grades, value-side joins and its identity
carrier is the evidence that the set is what gets reused. `detail` rather
than public because a public header with one client is a promise made before
the second client has said what it needs.
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.7). `canonical_t`, `type_list`,
  the sort, the dedupe and the name-based order are `detail` in
  `error_set.hpp`. [grade-generality](#grade-generality) wants the framework
  free of error vocabulary, and the set is the half with no error vocabulary
  in it. libfn uses one `copack` for error grades, value-side joins and its
  identity carrier, which is the evidence that the set is the reusable datum.
  *Proposed resolution:* move the set machinery to a header of its own beside
  `grade.hpp` (`detail/canonical_set.hpp` or a public `type_set.hpp`, the
  publicity being the open part), with `error_set` as its first client, and
  [heterogeneous-arm-elimination](#heterogeneous-arm-elimination) its second.
  This is also where [type-order-abi](#type-order-abi) lands, since the order
  is the set's.
- 2026-11-01 — Shipped by stage
  [set-home-and-abi](transpose-surface-plan.md#set-home-and-abi). Moved:
  `type_name`, `type_precedes_v`, `names_are_distinct`, `type_list`,
  `list_contains_v`, `list_prepend`, `list_remove`, `list_dedupe`,
  `list_insert_sorted`, `list_sort`, `canonical_t`, `list_subtract`,
  `list_concat_all`. The pack parameters were renamed `ERRORS` to `TYPES` on
  the way, which is the only edit to a moved declaration. Two consequences
  for the wording, both under
  [wording-visible-internals](#wording-visible-internals): the moved entities
  the wording names (`type_list`, `canonical_t`, `list_subtract_t`,
  `list_concat_all_t`) are `\expos` where they are now defined, and render
  as their exposition spellings; and `names_are_distinct_v` was added beside
  `names_are_distinct` because specgen's cross-header `\expos` reaches alias
  and variable templates but did not take on the function template, so
  `error_set_names_distinct_v` names the trait. The `list_subtract` and
  `list_concat_all` specializations that had leaked unmarked into
  `transpose.errset.lattice.md` leave it with the move. The goldens are
  byte-identical; no deduced `error_set` spelling changed.

---

## operation-noexcept

**Question:** Do the typeclass operations carry a computed `noexcept`
specification, and is a result that must not be dropped marked
`[[nodiscard]]`?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed answer
on 2026-11-01.
**Decision:** Yes to both, under one rule: every exception specification is
computed and propagated, never promised.

1. **A basis operation** of a registered instance computes its specification
   from the callable's invocation and the carrier's constructors, and from
   nothing else: `detail::invokes_nothrow_into<RETURNED, F, ARGS...>` is
   the spelling, with the failure path's constructors added where the
   carrier has one (`expected-failure-nothrow`,
   `expected-accumulate-nothrow`, `raise-nothrow`). An operation promises
   nothing the callable and the carrier did not promise first.
2. **A derived operation** of a CRTP base carries the specification of the
   route its body takes, Impl's own operation where Impl has one that
   accepts the arguments and the derivation otherwise, computed from the
   same requires-expression the body selects the route by. In `apply.hpp`
   each is a named exposition-only trait (`applicative-map-nothrow` and its
   siblings) probing Impl through `impl_ref_t<Impl, decltype(self)>`, the
   reference the body addresses Impl by; in the evidence headers (`functor`,
   `monad`, `fold`) the same conditional is spelled inline on the member.
   The derived route is asked through the probe type the constraint already
   names, and every probe carries the specification of the continuation it
   stands in for, so asking whether `bind` with the probe is `noexcept`
   answers for the body's own closure.
3. **An operation object** propagates the member it dispatches to:
   `noexcept(noexcept(TC.op(args...)))`. The wording states this as "the
   exception specification is equivalent to `noexcept(applicative<C>.op(
   ...))`", since the object types are omitted from the synopsis.
4. **An operation that allocates carries no specification.** The absence
   is the specification, as it is for the standard containers' own
   allocating operations; `noexcept(false)` is not written. These are the
   vector `traverse` and `fmap`, `Monoid<vector>::combine`,
   `Monoid<string>::combine`, `zip_list`'s `invoke`, both operations of the
   demonstration `sender`, and the derived routes of `fold_left`,
   `fold_right` (spelled `false`: they compose `std::function`) and
   `to_vector`.
5. **`[[nodiscard]]`** is on every operation object's call operator, every
   derived member that returns a value, every instance basis operation
   (`pure`, `raise`, `zero`, `invoke`, `fmap`, `bind`, `traverse`,
   `fold_map`, `length`), and the free operations `eliminate`,
   `eliminate_indexed`, `fold_witnesses`, `collapse`, `recover`, `fallible`,
   `error_set_combine`, `grade_subsume`, `combined_with` and `mbind`. It is
   deliberately not on `for_each`, which is `traverse` with its arguments
   the other way round and the spelling for a traversal made for its
   effects; not on `visit`, whose result may be `void`; and not on the
   monoid instances, which are not operations of a typeclass object.
6. A `std::variant` that is valueless by exception is a precondition
   violation for `eliminate` and `eliminate_indexed`, stated as an
   *Expects*; the indexed form already dispatched through a jump table that
   has no entry for it. Both are `noexcept` exactly when their arms and the
   join's construction are.

**Why:** LEWG asks on every proposal, and the honest answer is the one the
types already know. libfn's test, that the pipeline propagates the verb's
own answer rather than promising `noexcept` and terminating when a callback
throws, is the shape copied here: a specification that is computed from the
callable and the carrier can only be wrong where the body does something the
computation did not read, and a specification that mirrors the body's route
cannot name a route the body did not take. The SFINAE-friendly basis that
`apply.hpp`'s invariants already require is what makes the derived
specifications computable without instantiating a deduced body; had one
needed that, it would have been a basis defect upstream of this stage.
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.9). No header under
  `include/beman/transpose/` carries a `noexcept` outside `error_set.hpp`'s
  observers. libfn computes it on every verb and tests that the pipeline
  propagates the verb's own answer rather than promising `noexcept` and
  terminating when a callback throws. Low conceptual weight; LEWG asks for it
  on every proposal. *Proposed resolution:* conditional `noexcept` on the
  basis operations of every registered instance and on the derived operations
  of the CRTP bases, computed from the callable and the carrier's own
  constructors, with the deduced-return members using the probe type the
  constraint already names; `[[nodiscard]]` on every operation object and
  derived member that returns a context. The wording generator must carry
  both through.
- 2026-11-01 — Decided by Steve Downey's acceptance of the surface plan, and
  shipped by stage
  [noexcept-sweep](transpose-surface-plan.md#noexcept-sweep) on branch
  `noexcept-sweep`. Swept: `apply`, `functor`, `monad`, `traverse`, `fold`,
  `optional`, `expected`, `sequence`, `array`, `zip_list`, `sender`,
  `simd_lanes`, `simd`, `string`, `monoid`, `grade`, `error_set`,
  `eliminate`, and `detail/typeclass_base` and
  `detail/applicative_derivation`. `impl_ref_t` and `combine_grade_evidence`
  became exposition-only so the traits could name them; `join`'s identity
  continuation became the named `detail::identity_continuation`, so that the
  constraint, the body and the specification name one callable; the derived
  monad `ap` gained two continuation probes for its specification alone,
  since its constraint names none; `probe_witness` and its siblings are
  `noexcept`, as the closures they stand in for are; and every base's
  private `impl_of` is `noexcept`, without which each specification spelled
  through it read as potentially throwing, the one surprise of the sweep.
  The tripwire did not fire: no operation's specification needed a deduced
  body instantiated.
  The operations left without a specification are exactly those point 4
  names, by rule, and `simd.hpp`'s two were written against its existing
  constraint tokens but not compiled here, where `<simd>` is unavailable.
  The `[[nodiscard]]` audit was done by hand with `-Werror=unused-result`
  over a scratch unit dropping each operation's result: eighteen diagnosed,
  `for_each` silent. `noexcept.test.cpp` pins propagation: a throwing
  callable's `noexcept(false)` through `traverse` over `vector<int>` into
  `optional`, and `invoke`, `fmap`, `bind`, `pure` and `zero` on `optional`
  answering what the carrier's constructors answer. The standard leaves
  `optional`'s converting constructor without a specification and libstdc++
  gives it a conditional one, so the tests state the equalities with the
  trait the computation reads and assert the bare `noexcept(true)` form
  only under `__GLIBCXX__`; for the same reason `pure<optional<string>>`
  from an rvalue is `noexcept` there (a move) while from an lvalue it is not
  (a copy that may allocate), which is the case the stage's test describes.

---

## type-order-abi

**Question:** How does the reference implementation guard against the
canonical order changing under it, when the interim name-based order gives
way to P2830 reflection-based ordering?
**Status:** DECIDED 2026-11-01
**Decided by:** Steve Downey, by accepting the surface plan's proposed answer
on 2026-11-01.
**Decision:** An inline namespace keyed on the order in use. The key today is
`ordered_by_type_name`. It wraps the order itself -- `type_name`,
`type_precedes_v`, `names_are_distinct`, `names_are_distinct_v` -- in
`beman::transpose::detail`, and the order-dependent type `error_set_of` --
forward declaration, definition, out-of-line members, and the empty
specialization -- in `beman::transpose`. `error_set`, the lattice operations,
`recover` and the model registration are ordinary members of
`beman::transpose`, so every `error_set<...>` and `error_set_of<...>`
spelling in user code, tests and wording is unchanged. A P2830
`std::type_order` key is a second inline namespace beside this one, never a
change to this one's contents.
**Why:** libfn found that its interim name order and `std::type_order`
disagree, so a `copack`'s layout differs by mode; `error_set_of` lays its
witness tuple out in canonical order and inherits the hazard the day the
order changes. With the key in place, two translation units built against
different orders fail to link instead of violating the ODR silently, and
adopting it while there is one order makes that day a non-event. The key
goes on the type whose layout follows the order and on the order itself, and
nowhere else: `type_list` and `canonical_t` carry no layout, so a second
order gives them distinct instantiations rather than conflicting
definitions. The standard has one order, so the paper is unaffected.
**Log:**
- 2026-10-30 — Raised by the libfn comparison
  ([review](review/libfn-comparison.md) §3.10). libfn found that its interim
  name ordering and `std::type_order` disagree, so a `copack`'s layout differs
  by mode, and placed each mode in its own inline ABI namespace so that two
  translation units in different modes fail to link instead of violating ODR
  silently. `error_set_of` stores its witnesses as a tuple in canonical order,
  so the same hazard arrives the day the order changes. The standard has one
  order, so the paper is unaffected; this is a reference-implementation
  concern and a rationale sentence. *Proposed resolution:* an inline namespace
  on the order-dependent types, keyed on which order is in use, adopted before
  a P2830 path exists so the day it does is a non-event.
- 2026-11-01 — Shipped by stage
  [set-home-and-abi](transpose-surface-plan.md#set-home-and-abi).
  SUBSTITUTION for one acceptance item: the stage asks for a compile-fail
  test that two translation units cannot mix order keys, and with one key in
  existence that test cannot be written. The substitute, in
  `tests/beman/transpose/error_set.test.cpp`, pins that the key is part of
  the type's identity: `error_set<A>` is the same type as
  `ordered_by_type_name::error_set_of<A>`, and the key appears in
  `type_name<error_set<A, B>>()`. The second half is GCC-only: Clang
  suppresses inline namespaces in `__PRETTY_FUNCTION__`, so there the key is
  in the mangled name but not the rendered one. The compile-fail test is due
  the day a second key exists. Two observations: because GCC renders the key,
  an `error_set` that were itself an element of a canonical set would now
  sort by a different name on GCC than before -- nothing nests one, and the
  goldens are byte-identical; and specgen renders the synopsis without the
  inline namespace, so the wording does not see it.

---

## context-family-keying

**Question:** How does one implementation of an instance serve two families
of the same shape -- `std::optional` and `beman::optional::optional`,
`std::expected` and `beman::expected::expected` -- and what happens when an
operation is handed operands from both?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** An extension point, not a family parameter. Each wrapper family
is adapted by a typeclass object keyed on the wrapper, in the library's lookup
pattern, that says how to read one (`has_value`, the value, and for an
expected-like the error) and how to make one. The library supplies the
adaptations for `std` and beman, and a ready-made one for any wrapper with
`std`'s interface; the programmer supplies one for any other wrapper. Operands
are read in place through their adaptation and never converted. *Result
family:* when every operand is of one family, the result is of that family,
made by its adaptation; when the operands are of more than one family, the
result is the library's own, beman. *Making* is part of the adaptation: where
an adaptation cannot make the result, an allocator-aware wrapper with no
allocator story above all, the result is the library's own family, and the
library never guesses a construction. Where a ruling calls for a reference
context and the family has none, as `std::expected<T&, E>` does not exist, the
result is the library's own family. *Lending:* an instance has one focus, the
parameter it is an instance over, and only that read is handed to a callable
or let out as a reference; the other side is carried whole or copied into an
owning join. Each adaptation carries one lending fact, for its focus,
defaulting to "owns". The fact mirrors P4270's `enable_borrowed_nullable`,
taking its value where that variable is available, and neither depends on it
nor declares an unrelated one. For a wrapper the library can name, a reference
`error_type`, as in `expected<T, E&>`, also declares that the error side
lends.
**Why:** It meets the 2026-11-21 ruling, that there are no conversions between
the families and that a wrapper the library has never heard of comes in by an
adaptation: `std` and beman are the first two of an open set, and the
extension point is the same thing a third family writes. Answering a mixed
call in the library's own family makes the result independent of operand
order, and falling back to it where a family cannot make the result removes
the one place the library would have to guess. Mirroring P4270's variable
keeps one lending mechanism in the standard library without making P3200
depend on P4270.
**Note:** Raised by stage
[beman-instances](../coordination/reference-semantics-plan.md#beman-instances).
The instances are keyed on the std templates by pattern, and so is everything
they are built from: `detail::is_optional_v`, `is_expected_v`,
`detail::is_failure_carrier`, `carrier_value`, `grade_of`, and every
`rebind_grade` specialization, which all *produce* `std::expected`. The beman
types therefore have no instance of anything
(`tests/beman/transpose/reference_current_state.test.cpp`), and
`beman::expected::expected` is not a graded context. Both families are wanted:
the std instances are what P3200 proposes, and the beman types are the only
place `expected<T&, E>` exists.
Three things have to be said. *The key:* a template template parameter on the
implementation, a concept that both families satisfy, or two copies. *The
wording:* the instance headers are specgen inputs
([wording-generation](#wording-generation)), and the paper shows `optional`
and `expected` and no family. *Mixing:* which family a result is in when the
operands disagree, or when the library has to make one from a bare value at a
mixing point, where `rebind_grade` today makes a `std::expected`.
**Log:**
- 2026-11-20 — Raised while vendoring beman.optional and beman.expected
  (`docs/vendoring.md`). *Proposed resolution:* parameterize each
  implementation on the family, as a template template parameter together with
  the tags that go with it (`nullopt`, `in_place`, `unexpect`, `unexpected`),
  and register it once per family. The object's own family is the family of
  everything it produces, including what it makes from a bare operand.
  Operands from two families in one call are ill-formed; converting is the
  caller's, with the wrapper's own converting constructor. The wording keeps
  naming `optional` and `expected`, which is what it means. Not a ruling.
- 2026-11-20 — Direction (Steve), on reading the first entry; not yet a
  ruling. In the proposal there is one `optional` and one `expected`, the
  ones the library makes, and beman's stand for them until they are the
  standard's. The case that outlives the two families is extension: an API
  that returns some other expected-like. The answer wanted is how such an
  operand is pulled into ours, not how the caller is made to convert it.
  *Measured the same day:* there is no conversion between
  `std::optional<int>` and `beman::optional::optional<int>`, or between the
  two `expected<int, int>`, in either direction, implicit or explicit. So
  "converting is the caller's", in the entry above, means writing the three
  cases by hand at each call, and that proposal is withdrawn.
  *What the question becomes:* the family of a result when the operands are
  of more than one; whether the answer may depend on operand order, which
  today keys the lookup on the first; what a foreign expected-like has to
  supply to be read, a shape, a declared opt-in, or a whole instance; and
  that it is read in place, through `has_value`, `*` and `error`, with only
  the result constructed, so that mixing costs no copy of an operand.
- 2026-11-21 — Ruling (Steve), on one part: there will be no converting
  constructors between the beman wrappers and the std ones, in
  beman.optional or in beman.expected. The beman types exist to be exactly
  the interface of the std types, in another namespace, and a conversion to
  a second family is not in that interface. With it, the principle the rest
  has to meet: this library works in terms of `beman::optional` and
  `beman::expected`, and under open for extension it has to work with a
  wrapper it has never heard of, the example given being a `bsl::optional`
  in the interface of a `bsl` container, by an adaptation and not by an
  implicit conversion.
  *Reading, mine, to be confirmed:* the adaptation is supplied by the
  programmer for a wrapper the library cannot name, and may be supplied by
  the library for one it can, which is `std`.
  *What it does to the question:* `std` and beman were never the two
  families. They are the first two of an open set, and the parameter that
  lets one implementation serve both is the same thing a programmer with a
  third has to be able to write. The template template parameter proposed
  in the first entry was an internal device; it is replaced by an extension
  point.
  *Proposed resolution, revised:* the adaptation is a typeclass object in
  the library's own pattern, a lookup variable keyed on the wrapper, that
  says how to read one (`has_value`, the value, and for an expected-like
  the error) and how to make one (the wrapper over another type, empty,
  holding a value, holding an error). The library supplies it for the beman
  types and for `std`, and supplies a ready-made one for any wrapper with
  `std`'s interface, so that the programmer with a `bsl::optional` writes
  one declaration and the programmer with something stranger writes a small
  struct. Registering the adaptation is what gives a wrapper every instance.
  Operands are read in place through it and never converted. When every
  operand of a call is of one family the result is of that family, made by
  its adaptation; when they are of more than one, the result is ours. A
  sketch outside the tree, with a `std`-shaped foreign optional and one
  that is nothing like `std`, gives those result types in either operand
  order, with no copy or move of an operand's value. Not a ruling.
  *Still open under it:* whether a call all of one foreign family should
  answer in that family at all, or always in ours, which needs only the
  reading half of the adaptation; what the library does when it must make a
  wrapper in a family whose construction it does not understand, an
  allocator-aware one above all, where "the default allocator" is a wrong
  answer nobody chose; and what the result is when a ruling calls for a
  reference context and the family has none, as `std::expected` has not.
- 2026-12-01 — Observation from the move-stealing audit (stage
  [shallow-move](../coordination/reference-semantics-plan.md#shallow-move)).
  The reading half of the adaptation is where a referent would be stolen.
  The library never moves from an owning operand by `std::move(*operand)`;
  it forwards the operand and reads it, `*std::forward<OPERAND>(operand)`,
  so the wrapper's rvalue accessor decides whether the value expires with
  the wrapper. An adaptation that is handed the operand has to keep that
  property, and one written as "read the value, then cast it to the
  operand's category" (`std::forward_like`, or `std::move` of an lvalue
  read) is the `boost::optional<T&>` defect, supplied by the user. Two
  things follow for the shape of the extension point. The read takes the
  operand with its value category and returns what the wrapper returns; the
  library does not add an rvalue cast to what comes back. And the property
  can be checked where the adaptation is registered: for a wrapper whose
  element is declared a reference, the read of an rvalue wrapper is an
  lvalue reference. `reference_model.test.cpp` asserts exactly that of the
  beman types; the same assertion, as a requirement on the adaptation,
  turns a foreign wrapper with a deep rvalue accessor into a registration
  that does not compile. Not a ruling.
- 2026-12-01 — Overlap with P4270R1, *Free Value Or Else* (the `free_value_or` repository, `value_or.hpp`), pointed
  out by Steve. That paper marks the same property of the same wrappers.
  `enable_borrowed_nullable<W>` is `false` by default and `true` for `T*`,
  `optional<T&>` and `expected<T&, E>`; `borrowed_nullable<T>` is a nullable
  that is an lvalue or has opted in, on the pattern of `borrowed_range`; and
  the reading protocol, `nullable`, is `bool(t)` and `*t`, which is the
  reading half of the adaptation for the optional shape.
  It separates two facts about a wrapper that the entry above ran together.
  *What an rvalue read yields* decides whether the value may be moved from,
  and is read off the wrapper: `value_or` there is
  `static_cast<R>(*std::forward<T>(m))`, the same spelling as
  `forward_contained` and stage
  [shallow-move](../coordination/reference-semantics-plan.md#shallow-move).
  *Whether the referent outlives the wrapper* decides whether a reference
  may leave the call, and cannot be read off anything: `unique_ptr<T>` reads
  as `T&` from an rvalue and destroys the referent with the wrapper. So it
  has to be declared, and the default has to be "owns".
  The check proposed in the entry above is therefore right in one direction
  only. A wrapper that declares it lends must read as an lvalue reference
  from an rvalue. A wrapper that reads so has declared nothing.
  *What it does to the adaptation:* it needs the lending fact as well as
  the read, for every ruling that lets a reference out
  ([reference-result-wrapping](#reference-result-wrapping),
  [reference-disjunction-join](#reference-disjunction-join),
  [reference-traversal-result](#reference-traversal-result)). And if both
  papers are to describe one standard library, there should be one opt-in
  for it and not one per paper: P3200 would name P4270's, or the two would
  have to say why not. This repository does not depend on `free_value_or`
  and nothing here proposes that it should; whether the adaptation reads
  that variable, mirrors it, or carries its own is open. Not a ruling.
- 2026-12-01 — What "lends" warrants, and how many such facts a wrapper
  has (Steve, same day, in conversation; "lend" is his word for the
  wrapper's side of a borrow).
  *The warrant,* as worked out there. For every value of the type: the
  referent's lifetime is not the wrapper's, so destroying, moving from or
  assigning to the wrapper invalidates no reference already read from it; a
  reference read from a copy of the wrapper is as good as one read from the
  original; and an rvalue wrapper reads as an lvalue, since a type that
  does not own an object cannot give leave to move from it. It does not
  warrant that the referent is alive, only that the wrapper does not
  shorten what it was given; nor exclusivity; nor constness. A consumer
  gains one permission, that a reference read from an rvalue wrapper may
  outlive the call, and loses one, to move.
  *It is a property of a read, not of a type.* `expected<T&, E>` lends its
  value and owns its error, and `expected<T, E&>` the reverse.
  *Steve:* that is the same one-sidedness as the default monad instance for
  `expected`, or for `Either`, which looks at one side only. The number of
  such reads is two at most in practice and one for generic code; `Either`
  is too special to generalize from, and so is `pair`.
  *Reading, mine, to be confirmed:* an instance has one focus, the
  parameter it is an instance over, and that is the only read whose result
  it hands to a callable or lets out as a reference. The other side it
  carries: whole, by moving the holder, which needs the rule of stage
  [shallow-move](../coordination/reference-semantics-plan.md#shallow-move)
  and no lending fact, or by copying it into an owning join, which needs
  neither ([reference-error-grade](#reference-error-grade)). An operation
  that does read the other side as its element is the instance over the
  flipped context, with one focus again. So the adaptation carries one
  lending fact, for its focus, which is also all that P4270's
  `enable_borrowed_nullable` says of `expected<T&, E>`, and not one per
  alternative. Not a ruling.
- 2026-12-01 — Steve's leaning, not yet a ruling: one lending property per
  type, for its main read, and for an `expected` the error side taken as
  not lent by default. *Why (Steve):* as C++ stands there is nothing to hang
  a per-read property on, because no type distinguishes one read of a
  wrapper from another; an attribute would not do it either, being
  ignorable and needing a good deal of reflection machinery to consult.
  *What follows, mine, to be confirmed.*
  "Not lent" has to keep meaning only "a reference from this read may not
  outlive an rvalue wrapper". It must not come to mean "owned, so an rvalue
  may be moved from". Those are the two facts separated in the entry above,
  and the default is safe only because they stay separate: an undeclared
  error side lets no reference out, and
  `std::move(w).error()` still yields `E&` for a reference error, so
  nothing is stolen either. The cost of the default is a copy where a
  reference would have been sound.
  For the wrappers the library can name, the second read does have a type
  to look at: the wrapper's own argument. `expected<T, E&>::error_type` is
  a reference type, and a wrapper that spells an alternative as a reference
  has said that it lends it. That recovers the error side of the beman
  types with no second property, and leaves a foreign wrapper that says
  nothing at the default.
  And inside this library the adaptation object is per focus already. If a
  flipped instance exists
  ([instance-focus-selection](#instance-focus-selection)) it has its own
  adaptation, which can carry its own fact. So the one-property rule is the
  one for the vocabulary a standard trait can express, P4270's included,
  and does not stop the library knowing more where it has somewhere to
  keep it.
- 2026-12-01 — Scope (Steve): owning, lending and giving are questions
  about wrappers and types with reference semantics only. For a type with
  value semantics the same properties are already part of the value
  category in the type system: `struct { int val; }` can have simple and
  correct `val()` overloads, and needs none of the three words.
  *Notes, mine.* The language already gives both answers for a data member,
  checked on GCC 16: a member of object type takes the value category and
  the constness of the object it is read from, and a member of reference
  type is an lvalue whatever it is read from, with the constness of its
  own type. That holds for a `T&&` member too, so the language has an
  answer for owning and for lending and none for giving. A wrapper over a
  reference stores a pointer and presents it through a function, and so
  has to restate by hand, in its ref-qualified overloads, what a reference
  member would have had for nothing; the `boost::optional<T&>` defect was
  that restatement done wrongly. What is left for a declaration is the one
  case neither rule covers, a handle that owns through an indirection and
  reads as an lvalue, which is why the default is "does not lend".
  So nothing is asked of the owning contexts, and the instances need no
  case for them: reading the wrapper whole
  ([shallow-move](../coordination/reference-semantics-plan.md#shallow-move))
  is the value-category rule.
  *Steve, restating the scope:* "The question of own, lend, give, is
  interesting for rebinding reference semantic types." The terms, as
  settled in the same conversation: a *literal reference* is a real `T&`,
  as in `tuple<T&>` or a reference member, where the language supplies the
  read and assignment assigns through; a *rebinding reference* binds like a
  reference, assigns like a pointer, and refuses what would dangle, and a
  `T&` template argument to such a type asks for that and not for a `T&`
  inside. It is limited in that it is no drop-in for a pointer: some uses
  a pointer allows are errors, usually because they would dangle.
  *Note, mine:* the sentence holds for the whole class and not only the
  types spelled with `T&`: pointers, the smart pointers, `span`,
  `reference_wrapper`. Rebinding is what rules out a literal reference
  inside, a pointer inside is what puts the read in a function the author
  wrote, and an authored read is what has to say whether it owns, lends or
  gives. A proxy that assigns through and still stores a pointer has an
  authored read too, so rebinding is the usual cause and not the
  definition.
- 2026-12-01 — Steve: a type can lend what it does not own because it was
  granted that capability. (Said with Lisa Lippincott's work on grants and
  privileges in mind; no source for her terms had been found when this
  was written, so it uses the words in their plain sense. The source is in
  the next entry.)
  *Notes, mine.* Binding is the grant: constructing an `optional<T&>` from
  an lvalue hands the wrapper leave to refer to it, from whoever had that
  leave. What the wrapper warrants is then not "I own" but "I pass on only
  what I was given, and no more". Each part of the warrant is that:
  the referent lives as long as it would have without the wrapper, and no
  longer; a wrapper over `const T&` passes on reading and not writing, and
  converts from one over `T&` and never to it; a copy passes on the same
  leave, which is why copying is sound by induction.
  The defect this started from is then an escalation. An owner may move
  from its object, and may give that leave away once, by `std::move`. A
  wrapper bound to an lvalue was never given it, and
  `boost::optional<T&>`'s assignment used it anyway. Reading the wrapper
  whole is how the instances avoid using a privilege they cannot tell they
  hold. And the deleted dangling overloads are the other end: refusing a
  grant from a temporary, which has nothing to back it with.
- 2026-12-01 — The source, found at Steve's direction: Lisa Lippincott,
  *Balancing the Books*, C++Now 2025 keynote
  (<https://schedule.cppnow.org/session/2025/balancing-the-books/>, slides
  linked there). Read from the slides only, 76 of them, with no recording;
  what a slide does not show is not claimed here. The words "grant" and
  "privilege" are not on them. Her terms are Hohfeld's (1913), and the
  system is double-entry bookkeeping over tokens.
  *What the slides have.* Contract assertions inspect values; rules "beyond
  the values of objects" need runtime data hidden from the code being
  checked, and she asks whether a later contracts facility could provide
  borrow and freeze correctness, which C++26's does not. An object has
  three tokens, for its value, its lifetime and its storage. A token is one
  of two kinds. A *right* prevents change, cannot be duplicated, can be
  transferred, is handed back intact to request a change, and may issue
  immunities by taking on disabilities. An *immunity* prevents change,
  cannot be duplicated, goes back only to its issuer, is not valid for
  requesting a change, and may issue further immunities the same way. A
  function interface says what crosses the call: `transfer a, b;` before
  and after `implementation;`, `transfer a(maybe_uninitialized), const b;`
  for assignment, `transfer_reference result = a;` for a returned
  reference, a pointer said to point into the ledger column of what it
  refers to, and `span_ref` as a bulk reference type whose referents move
  as bulk tokens. Each function keeps a ledger of credits and debits, and
  a path where it does not balance is an error path.
  *Correspondence, mine, to be confirmed.*
  The two facts kept apart above are two of her three columns. Whether a
  value may be moved from is who holds the value token; whether a
  reference may outlive a wrapper is the lifetime token. That they are
  separate tokens is the same observation.
  Owning is holding the right. Lending is issuing an immunity, and a
  lender that does not own is her last bullet: the holder of an immunity
  may issue further ones. That is Steve's sentence of the entry above,
  from her side.
  Giving is a transfer of the value token that is not matched by one back,
  or comes back `maybe_uninitialized`, while lifetime and storage stay
  with the owner, who still destroys the object. The defect this began
  with is a debit with no credit: a value token spent by something that
  held only an immunity.
  `transfer_reference result = a` is the lending fact, stated per function
  and per call, where `enable_borrowed_nullable` states it per type; and
  "bulk reference type" is her name for part of what was called a
  rebinding reference here.
  *Where it does not fit, and it matters.* An immunity is not valid for
  requesting change, so it is the read-only loan: `optional<const T&>`.
  A mutable loan is the right itself, transferred and returned, and a
  right cannot be duplicated. `optional<T&>` is copyable, and "a copy is
  as good as the original" was listed as part of what a lender warrants.
  For a mutable referent that is exactly what her books would not
  balance. So the warrant as written describes what C++ lenders do, and
  the read-only half of it is the half with an accounting behind it.
- 2026-12-01 — Steve: destructive move would have made this more
  coherent, though it had its own problems being retrofitted into the
  language.
  *Notes, mine.* The move C++ has is why her ledger needs three tokens for
  one object. It transfers the value and leaves lifetime and storage with
  the source, which is still destroyed later, and nothing records whether
  the value was taken: "valid but unspecified" is `maybe_uninitialized`
  under another name. A destructive move would carry value and lifetime
  together, so giving would be the whole right changing hands. A wrapper
  over `T&&` would then have a meaning, a right that must be used exactly
  once, and would be move-only. And moving out through a lender would not
  compile, since nothing can be relocated out of what its holder does not
  own, where today it is a convention the instances keep.
  The retrofit problems are the cases this work is about. A destructive
  move is sound only on something owned by name: through a reference or a
  pointer, the owner's scope still expects to destroy the referent, and
  every rebinding reference is on that side. Beyond that, a move on one
  path and not another needs the source's liveness tracked, and a move
  from one member or element leaves a whole that is partly destroyed.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above. The two readings marked "to be confirmed" are confirmed: who
  supplies an adaptation (2026-11-21), and one focus per instance
  (2026-12-01), with the addition that a reference `error_type` declares a
  lent error side for the wrappers the library can name. The three questions
  "still open under it" are answered in the Decision: the family of an
  all-foreign call, construction the library does not understand, and a family
  with no reference context.

---

## reference-operand-constness

**Question:** What does an instance hand a callable for an operand that holds
a reference: the referent as the wrapper yields it, or a `const` view of it?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** A callable receives what the wrapper yields: for an operand over
`T&`, `T&`, in every value category and from every operation. The rule of
[operand-value-category](#operand-value-category) is kept for operands that
own their value, and restated as what it was for: an owning operand presents
its value `const` unless the operand is an rvalue. Whether an operand owns its
value is read from the wrapper, not from a list of types: it does when
`*std::as_const(operand)` and `*operand` differ in type, or
`*std::move(operand)` is an rvalue. No operation hands a reference operand's
referent on as an rvalue.
**Why:** The model's `const` is shallow, and deep `const` is spelled
`optional<const T&>`. The rule protected the caller's owned value, which a
reference operand does not hold, and applying it there gave three answers for
one referent.
**Note:** Raised by stage
[reference-rulings](../coordination/reference-semantics-plan.md#reference-rulings).
[operand-value-category](#operand-value-category) decided that an lvalue
operand's value reaches the callable as a `const` lvalue, whether or not the
operand is `const`, because anything else "hands `function` a mutable
reference into the caller's operand". `detail::contained_ref_t` implements
that by adding `const` to whatever `*operand` is. For an operand that owns its
value that is the right reading. For `optional<T&>` the referent is not in the
operand, and the model's `const` is shallow: `*o` is `T&` on a `const`
wrapper, and deep `const` is spelled `optional<const T&>`.
Measured on `std::optional<int&>`, libstdc++ 16 at C++26, and pinned in
`tests/beman/transpose/reference_current_state.test.cpp`. One referent, three
answers:

| operation | operand | callable receives |
| --------- | ------- | ----------------- |
| `invoke` | lvalue | `const int&` |
| `invoke` | rvalue | `int&` |
| `fmap`, `bind` | `const` lvalue | `int&` |

The first row is the rule applied. The second is the model's shallow value
category arriving through `decltype(*std::declval<OPERAND>())`. The third is
`const VALUE_TYPE&` with `VALUE_TYPE = int&`, which collapses.
**Log:**
- 2026-11-20 — Raised by the probes behind the plan. *Proposed resolution:*
  the callable receives what the wrapper yields, `T&`, in every category and
  from every operation. The existing rule is kept and restated as what it was
  for: an operand that owns its value presents it `const` unless the operand
  is an rvalue. Whether an operand owns its value is read from the wrapper,
  not from a list of types: it does when `*std::as_const(operand)` and
  `*operand` differ in type, or `*std::move(operand)` is an rvalue. Not a
  ruling.
- 2026-11-20 — Measured for the cases that would be worst, on
  `std::optional<std::string&>`, GCC 16. An rvalue operand does not give up
  its referent: `invoke` with a by-value callable, `invoke` with a
  forwarding one, and `bind` with a forwarding one each leave the referent
  intact, and the same forwarding callable on an rvalue
  `std::optional<std::string>` moves from the value, as it should. So no
  operation hands a reference operand's referent on as an rvalue today, and
  whatever is decided has to keep that. `fmap` on a `const
  std::optional<int&>` with a callable taking `int&` compiles and writes
  through; that is the model's shallow `const` and not this library's to
  change.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## reference-result-wrapping

**Question:** When a callable returns an lvalue reference, is the result a
context over the value or over the reference?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** `invoke`, `fmap` and `pure` decay what the callable returns, as
now, and the paper says that `invoke` is not `transform`: it produces values.
A reference result is available only where the caller names a reference
context as the target. A caller who wants a reference otherwise returns
`reference_wrapper` or uses the member `transform`. `sequence` and `array`
decay whatever the context, and `eliminate`'s join of arms decays with the
rest.
**Why:** It keeps every instance uniform and every golden as it is, and
changes no deduced type for code that compiles today, which
[grading-footprint](#grading-footprint) treats as the thing never to do. The
three costs measured on 2026-11-20 are real, and are stated in the paper
rather than paid for in the type.
**Note:** Raised by stage
[reference-rulings](../coordination/reference-semantics-plan.md#reference-rulings).
Every instance decays: `invoke`, `fmap` and `pure` build
`optional<remove_cvref_t<R>>`, `detail::expected_result` and `bind_result_t`
do the same, and `detail::holdable_value` is defined on the decayed type. The
model does not: `transform` wraps what the callable returns, so a callable
returning `U&` yields `optional<U&>` or `expected<U&, E>`, and on libstdc++ 16
`std::optional<int>::transform` already does. So the typeclass verb and the
member disagree today on one standard type, with one callable
(`tests/beman/transpose/reference_current_state.test.cpp`).
Keeping the reference has a cost the decay does not. A callable that returns
a reference into its argument, applied to an rvalue operand, yields a context
bound into a temporary. The member has the same hazard and accepts it. It
also changes a deduced type for code that compiles today, which
[grading-footprint](#grading-footprint) treated as the thing never to do, and
it cannot be a property of one instance: `vector<U&>` and `array<U&, N>` do
not exist, so `sequence` and `array` have to decay whatever is decided here.
**Log:**
- 2026-11-20 — Raised by the probes behind the plan. *Proposed resolution:*
  none offered as settled. The two coherent answers are (a) decay everywhere,
  as now, and say in the paper that `invoke` is not `transform`: it produces
  values, and a caller who wants a reference result returns
  `reference_wrapper` or uses the member; (b) wrap what the callable returns
  wherever the context can hold a reference, which matches the member and
  makes the result depend on the context. (a) keeps every golden and every
  instance uniform. (b) is what the model's own principles say. The
  recommendation, weakly held, is (a) for `invoke`, `fmap` and `pure`, with
  the reference-preserving reading available only where the caller names a
  reference context as the target. Steve's call; it is a paper-surface
  decision for P3200.
- 2026-11-20 — The same decay is in `eliminate`: arms that all return
  `int&` join to `int`, where `std::visit` over the same arms returns `int&`.
  Pinned beside the rest. Whatever is decided here is decided for the join of
  arms too.
- 2026-11-20 — Three costs of the decay, measured on GCC 16, none of them
  visible at the call. `fmap(&employee::name, e)` on an lvalue
  `std::optional<employee>` is `std::optional<std::string>`, a copy of the
  string, where `e.transform(&employee::name)` is
  `std::optional<std::string&>`. A write through the result of `fmap` with a
  callable returning `std::string&` on `std::optional<employee&>` changes
  the copy and leaves the referent as it was; the same write through the
  result of `transform` changes the referent. A callable returning a
  reference to a type that cannot be copied (`std::mutex&`) is a hard error
  from inside `optional.hpp`, not a call that does not match, because
  `holdable_value` asks about the decayed type and not about constructing it
  from the reference. That last is a soft-failure defect whichever way the
  question goes. And the cost of keeping, measured the same way: an rvalue
  `std::optional<employee>` with a callable `const employee&` to
  `const std::string&` gives `std::optional<const std::string&>` from
  `transform`, bound into the temporary, and compiles without a diagnostic.
  A third answer is therefore on the table beside (a) and (b): (c) keep the
  reference, and make a reference result ill-formed when an operand is an
  rvalue that owns its value, as the model deletes its own dangling
  overloads. It rejects some code that is safe, a callable returning a
  reference to something outside its argument. Not a ruling.
- 2026-12-01 — Overlap with P4270R1, *Free Value Or Else* (the `free_value_or` repository, `value_or.hpp`), pointed
  out by Steve. Two things there bear on this.
  The predicate (c) needs exists. "An rvalue that owns its value" is not
  something an instance can work out: the dereference type does not say it,
  since an rvalue `unique_ptr<T>` yields `T&`. P4270 has it as a declared
  property, `borrowed_nullable`, an lvalue or a wrapper that has opted in,
  and (c) is "a reference result requires every operand to be one". The
  cost recorded for (c) stands, and is the one that paper accepts in its
  own words: `reference_or(lookup(key), fallback)` is ill-formed even where
  the reference would be consumed at once.
  And that paper answers the (a) or (b) question for its own verbs by name
  and not by deduction. `value_or` always produces a value. `reference_or`
  produces a reference, and it is a Mandate that the result is a reference,
  that the nullable is borrowed, and that nothing binds to a temporary. A
  caller says which they want. That is the shape of the recommendation in
  the first entry, "the reference-preserving reading available only where
  the caller names a reference context as the target", arrived at
  separately, and it is evidence for it: the decay stays the default for
  `invoke` and `fmap`, and a reference result is a second, named, mandated
  form. Not a ruling.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.
- 2026-12-23 — Ruling (Steve), in an interview: `fmap` and `bind` do not refuse a result that lends from an rvalue operand that does not.
  The decay above is unchanged, so this is about a value result that is itself a lender, a `string_view` or an `optional<T&>` returned by the function.
  Both verbs had refused it since 9 December, as a `static_assert` on the type of the result and the value category of the operand.
  The ground for withdrawing it is that value category is not lifetime: what the function returns need not refer into its argument, and the type of the result does not say which it does, so the test refused sound calls with the ones that dangle.
  The obligation is stated at the verbs in `functor.hpp` in place of the refusal: a result that refers into the function's argument is used before the operand is destroyed, and is not kept.
  The same ruling was made the same day for the member operations of `beman::expected`.
  `kleisli` still refuses, and was not ruled on.
  Its operand is the result of its first function, a temporary that ends inside the composition, so a result that refers into it is dead before the caller has it, and the caller has no expression in which to use it.
  Tests: `reference_rules.test.cpp`, "a result that lends from an rvalue owner is the caller's to keep"; the compile-fail tests for `fmap` and `bind` are removed and the one for `kleisli` stays.
- 2026-12-25 — Ruling (Steve), in an interview: `kleisli` keeps its refusal.
  Its operand is a temporary the composition makes and destroys, so no caller can use a result that refers into it.
- 2026-12-25 — Ruling (Steve), in an interview: the library declares `std::optional<T&>` a lender itself, as `beman::expected` does, and does not leave it to `ranges::enable_borrowed_range`.
  A standard library may have `optional<T&>` without its range support; libc++ 23 does, and there `kleisli` let the handle through.
  `detail::lends_v` in `functor.hpp` now reads a class template `detail::lends_impl`, specialized for `optional<V&>`.
  The configure check that guards the compile-fail test `kleisli_handle_rvalue` now asks only that `optional<T&>` exists, so the test is built under libc++ 23 as well.

---

## reference-context-pure

**Question:** What does `pure` yield on the object over a reference context?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** `pure` always yields an owning context, by copy, and the paper
says so: `pure` makes a value, and a reference context is entered by
constructing one. The round trip the framework relies on is stated between the
reference context and its owning counterpart.
**Why:** Nothing constructs a value through a reference wrapper,
`make_optional` rejects reference types, and binding `pure`'s argument would
dangle for every rvalue. It follows the decay ruled in
[reference-result-wrapping](#reference-result-wrapping).
**Note:** Raised by stage
[reference-rulings](../coordination/reference-semantics-plan.md#reference-rulings).
`applicative<optional<T&>>.pure(lvalue)` yields `optional<T>`: not the
object's own context. `zero()` on the same object yields `optional<T&>`. The
conformance concepts ask an object for `pure(declval<element>)` and compose
the result with operands of the object's context, so an object whose `pure`
leaves its context is conforming only by the accident that the instances
ignore which object they were reached through. The model has an opinion on
the other reading too: nothing constructs a value through a reference
wrapper, `make_optional` rejects reference types, and binding `pure`'s
argument would dangle for every rvalue.
**Log:**
- 2026-11-20 — Raised by the probes behind the plan. *Proposed resolution:*
  `pure` always yields an owning context, by copy, and the paper says so:
  `pure` makes a value, and a reference context is entered by constructing
  one. The round trip the framework relies on is then stated between the
  reference context and its owning counterpart, which is the model's
  conversion to an owning wrapper. Depends on
  [reference-result-wrapping](#reference-result-wrapping). Not a ruling.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## reference-element-reading

**Question:** What is the element type of a context that holds a reference,
and where is it read from?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** The element of a context that holds a reference is `value_type`,
`T`, read from the member. `carrier_value` is changed to give the same answer.
**Why:** After the pull of beman.expected `eb4a636`, `value_type` is `T` in
both families and can be trusted, so there is one reading, and the conformance
probes ask about an object type.
**Note:** Raised by stage
[reference-rulings](../coordination/reference-semantics-plan.md#reference-rulings).
`applicative_value` reads `value_type`, which in the model is `T` for a
wrapper over `T&` (`tests/beman/transpose/reference_model.test.cpp`). So the
element of `optional<int&>` reads as `int`, and the conformance probes, the
traversal's context inference, and `monad`'s `element_type` all start from
that reading. `carrier_value` in `expected.hpp` is a second reading, by
pattern, and gives the template argument, which for a reference context is
`T&`. The vendored beman.expected gives `expected<T&, E>::value_type` as
`T&`. That is an error in beman.expected and not a second model; see the Log.
**Log:**
- 2026-11-20 — Raised by the probes behind the plan. *Proposed resolution:*
  the element is the decayed type in both, `T`, with `applicative_value`
  specialized for the reference forms instead of trusting `value_type`. What
  an operation hands a callable is a separate fact, answered by
  [reference-operand-constness](#reference-operand-constness). The
  disagreement between the two models goes back to beman.expected as a
  finding, whichever way this is decided. Not a ruling.
- 2026-11-20 — Correction (Steve): `expected<T&, E>::value_type` being `T&`
  is an error in beman.expected, and is being fixed there ("Make
  `expected<T&, E>::value_type` `T`, as `optional<T&>`'s is", not yet merged
  upstream). The entry above raised it as a disagreement between two models
  and proposed working around it; it is neither a disagreement nor this
  library's to work around, and the Note is restated accordingly. This is a
  statement about the model, not a ruling on the question here.
  *What it changes:* `value_type` is `T` in both families, so it can be
  trusted, and the reason given above for specializing `applicative_value`
  is gone. What is left of the question is the second reading:
  `carrier_value` gives the template argument, `T&`, where `value_type`
  gives `T`, and the two have to agree.
  *Until the pull:* the vendored tree still has `T&`.
  [`reference_current_state.test.cpp`](../../tests/beman/transpose/reference_current_state.test.cpp)
  records it as a vendored defect, with what it does to a reader of
  `value_type`: `applicative_value_t` is `int&`, not an object type, and
  `declval` of it, which is how the conformance probes in `apply.hpp` and
  `alternative.hpp` ask an instance about a value of the element type, is an
  lvalue for `expected` and an rvalue for `optional`. That is evidence for
  why `T&` is wrong, kept for the report upstream, and the pull that brings
  the fix fails that block.
  *Proposed resolution, revised:* the element is `value_type`, `T`, read
  from the member; `carrier_value` is made to give the same answer. Not a
  ruling.
- 2026-12-01 — The pull landed (beman.expected `eb4a636`).
  `expected<T&, E>::value_type` is `T` in the vendored tree, the
  vendored-defect block is gone from the current-state file, and
  `reference_model.test.cpp` asserts the member for both libraries. The
  question is now only the one the revised resolution names: `value_type`
  and `carrier_value` disagree for a reference context.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## reference-disjunction-join

**Question:** What is the join of a disjunction whose operands contribute
references?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** Follow P4270's `reference_or`. Where operands contribute
references, the join is `common_reference_t` of what they contribute, when
that is a reference: `T&` with `T&` is `T&`, `T&` with `const T&` is `const
T&`, and a derived with a base is the base. A reference join also needs the
lifetime rule: every operand that contributes a reference is an lvalue or
lends, so `alt(std::move(owning), fallback)` is never `T&`. *Mine, from "when
that is a reference":* where the common reference is not a reference, or the
lifetime rule fails, the value rule of
[alternative-disjunction-semantics](#alternative-disjunction-semantics)
applies to the decayed types.
**Why:** One answer for the same operation in both papers. It agrees with the
earlier proposal where the references agree, goes further where they differ
only in `const` or by derivation, and brings the lifetime half that proposal
lacked. Whether `alt` with a bare last operand is specified as P4270's two
functions, or beside them, is still a question for the two papers together.
**Note:** Raised by stage
[reference-rulings](../coordination/reference-semantics-plan.md#reference-rulings).
[alternative-disjunction-semantics](#alternative-disjunction-semantics)
defines the join over value types: the one type when the operands agree,
`std::variant` of the distinct types otherwise. With reference operands,
`alt(optional<int&>&, optional<int&>&)` has no viable overload, and
`alt(optional<int&>&, int&)` is a hard error from inside `std::variant`, which
has no reference alternatives. The second is a defect whatever is decided: a
call that cannot be made has to be a call that does not match.
**Log:**
- 2026-11-20 — Raised by the probes behind the plan. *Proposed resolution:*
  references that agree join to the reference, so `alt` of two `optional<T&>`
  is an `optional<T&>` and `alt(optional<T&>, T&)` is a `T&`. A reference and
  a value of the same type join to the value, by copy. References to
  different types follow the value rule on the decayed types, by copy, until
  `variant` has reference alternatives. The hard error is repaired first, by
  stage [soft-failure](../coordination/reference-semantics-plan.md#soft-failure),
  without waiting for this. Not a ruling.
- 2026-11-20 — Repaired by stage
  [soft-failure](../coordination/reference-semantics-plan.md#soft-failure).
  `detail::joins_into` asks first whether the join can be formed
  (`detail::join_formable_v`), so a join that would be a `variant` with a
  reference alternative is an unsatisfied constraint. The disjunction over
  `expected` uses the same concept. The question itself is still open.
- 2026-12-01 — Overlap with P4270R1, *Free Value Or Else* (the `free_value_or` repository, `value_or.hpp`), pointed
  out by Steve. A disjunction whose last operand cannot fail is that
  paper's operation: `alt(m, v)` is `value_or(m, v)` or
  `reference_or(m, v)`. The two libraries do not give it the same result
  type, and for references that is the open question here.
  For values they differ already, on purpose on this side: `value_or`
  converts, to `common_type_t<deref_t<T>, U&&>`, and `alt` never does,
  joining to `variant` when the types differ
  ([alternative-disjunction-semantics](#alternative-disjunction-semantics)).
  For references, `reference_or` joins at
  `common_reference_t<deref_t<T>, U&&>` and mandates that it is a reference
  and binds to no temporary. That agrees with the proposed resolution
  where the references agree, `alt(optional<T&>, T&)` is `T&`, and it goes
  further where they do not: `T&` with `const T&` is `const T&`, and a
  derived with a base is the base, where the rule proposed here would copy.
  Where the proposed resolution copies a reference and a value of one type,
  P4270 has no `reference_or` at all and sends the caller to `value_or`.
  What P4270 adds that the proposed resolution lacks is the lifetime half.
  A join that is a reference is sound only when every operand contributing
  one is an lvalue or lends
  ([context-family-keying](#context-family-keying), same date):
  `alt(std::move(owning), fallback)` must not be `T&`, whatever the types
  say. Not a ruling; and whether `alt` with a bare last operand should be
  specified as those two functions, or beside them, is a question for the
  two papers together.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## reference-traversal-result

**Question:** What does a traversal produce when the context it traverses
into holds references?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** A traversal into a context that holds references collects by
copy into an owning structure: `transpose(vector<optional<T&>>)` is
`optional<vector<T>>`. It copies the referent and never moves from it, even
from an rvalue. A caller who wants the references writes the function to
return `optional<reference_wrapper<T>>`.
**Why:** Collecting into a structure that owns its elements is the model's
conversion to an owning wrapper, and the ordinary case, a lookup of every key,
becomes callable.
**Note:** Raised by stage
[reference-rulings](../coordination/reference-semantics-plan.md#reference-rulings).
`transpose(vector<optional<T&>>)` would be an `optional<vector<T&>>`, and
there is no such type. Today neither it nor `traverse` with a function into
`optional<T&>` is callable. The failure is soft, which is right, but the case
is the ordinary one for a lookup that returns `optional<T&>`: look up every
key, succeed if all are present.
**Log:**
- 2026-11-20 — Raised by the probes behind the plan. *Proposed resolution:*
  the traversal collects by copy into `optional<vector<T>>`. Collecting into a
  structure that owns its elements is the model's conversion to an owning
  wrapper, which copies the referent and never moves from it, even from an
  rvalue. A caller who wants the references writes the function to return
  `optional<reference_wrapper<T>>`. Not a ruling.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## reference-error-grade

**Question:** What grade does a context with a reference error alternative
declare, and may an `error_set` have a reference member?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** The grade of `expected<T, E&>` is `error_set<E>`. An `error_set`
has no reference members, and a mixing point copies the referent into the
joined carrier. The same-alternative cores still carry `E&` verbatim.
**Why:** A grade is the set of types an operation can fail with, and `E&`
fails with an `E`. The 2026-12-01 audit reached the same place from the other
side: a reference error cannot be accumulated in place, so the accumulator has
to own.
**Note:** Raised by stage
[reference-rulings](../coordination/reference-semantics-plan.md#reference-rulings).
`expected<T, E&>` exists only in beman.expected, where `error()` on it yields
`E&` at every value category. `grade_of` on it would be the singleton
`error_set<E&>`. `error_set_of` stores a `std::tuple<std::optional<E>...>` of
witnesses, widens by constructing one alternative from another, and is
ordered by type name, so `E` and `E&` would be two members.
**Log:**
- 2026-11-20 — Raised while writing the plan; no probe yet, since the
  instances do not exist for the type. *Proposed resolution:* a grade is a set
  of types an operation can fail with, and `E&` fails with an `E`: the grade
  of `expected<T, E&>` is `error_set<E>`, an `error_set` has no reference
  members, and a mixing point copies the referent into the joined carrier.
  The same-alternative cores still carry `E&` verbatim, as the lazy carrier
  spelling carries any alternative. Not a ruling.
- 2026-12-01 — Observation from the move-stealing audit (stage
  [shallow-move](../coordination/reference-semantics-plan.md#shallow-move)).
  The cores keep the failure they will return in a `std::optional<ERROR_TYPE>`
  and returned it as `std::move(*failure)`. With `ERROR_TYPE = E&` that
  optional refers to the operand's error object, an lvalue operand's
  included, so the return was a move from the caller's error wherever the
  result's error alternative owns: the mixing point of the proposed
  resolution, exactly. The returns are now `*std::move(failure)`, which
  copies there and binds where the result carries `E&`. The accumulating
  core has a second problem the rewrite does not touch:
  `accumulated = combine_grade_evidence(*accumulated, *this_one)` assigns a
  temporary, which an `optional<E&>` cannot be rebound to. A reference error
  cannot be accumulated in place; the accumulator has to own, which is the
  proposed resolution's `error_set<E>` reached from another side. Not a
  ruling.
- 2026-12-01 — `error_type` is the template argument, and `value_type` is
  not. Steve: `expected<T, E&>::error_type` being a reference sounds like
  the problem `optional<T&>::value_type` being one would have caused, but
  it is not. Measured in the vendored tree at `eb4a636`:
  `expected<T&, E>::value_type` is `T`; `error_type` is `E` on every
  specialization, so `E&` for a reference error; and the type that owns an
  error, `error_value_type`, is private and exposition-only, used for
  `error_or`'s result and `bad_expected_access`.
  *Reading, mine, to be confirmed,* of why it is not the same problem. A
  member type can answer one of two questions: what would I hold, or what
  would I rebind with. For the side an instance is over, generic code asks
  the first, and `value_type` answers it. The other side is carried, and
  what carries it is the rebind: `expected<U, error_type>`, and the
  same-error test on `and_then`. Answering the first question there would
  make `transform` on an `expected<T, E&>` return an owning
  `expected<U, E>`, a copy nobody asked for. So each member gives the
  reading its side needs under the default focus
  ([instance-focus-selection](#instance-focus-selection)), and a flipped
  instance would want the other reading of each, which exists for neither
  under a public name.
  *What it means here.* This library reads `error_type` for the first
  question in several places: the `std::optional<ERROR_TYPE>` accumulators,
  `Joined`, the witnesses of `error_set_of`. Those are the sites the
  entries above found, and what they want is the held type,
  `remove_cvref_t<error_type>`, since `error_value_type` cannot be named
  from outside. The same-alternative cores want the argument, to rebind
  with. Both readings are needed, at different sites, and the proposed
  resolution already divides them that way.
  It is also what the note under
  [context-family-keying](#context-family-keying) leans on when it says a
  wrapper's reference argument declares that it lends that side: true only
  because `error_type` kept the argument reading. On the value side the
  same fact has to come from `decltype(*e)`.
  *Reminder (Steve):* there is still no coherent account of
  `optional<T&&>`, should it ever exist. Noted here because it would be a
  wrapper that does not own its referent and yet reads as an rvalue, which
  is the one thing a lending type was said to rule out.
  *Steve, further:* it would not lend, it would give away: a pointer to an
  expiring value, as `optional<T&>` is a non-owning ordinary pointer. If it
  exists.
  *Notes, mine.* That makes three kinds and not two: a wrapper owns, lends,
  or gives. Giving differs from lending in the two places the warrant was
  specific. Leave to move is granted, not withheld. And it is granted once,
  so a copy of the wrapper is not as good as the original: lending can be
  shared and giving cannot, which the language has no way to say and which
  shows up as the question of whether such a wrapper may be copied at all.
  The standard has two precedents for the read and they disagree.
  `move_iterator` yields `T&&` whatever its own value category. A
  `tuple<T&&>` yields `T&` from an lvalue tuple and `T&&` from an rvalue
  one, as a named `T&&` is itself an lvalue.
  Nothing here has to decide between them. The instances read the wrapper
  whole and take what it yields
  ([shallow-move](../coordination/reference-semantics-plan.md#shallow-move)),
  so either read would be honoured as the wrapper defined it; and such a
  wrapper would not declare that it lends, so no reference read from it
  would be let out.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## library-made-context

**Question:** Where the library itself has to produce an `optional` or an
`expected` that no operand supplied, which family does it produce?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** Internal uses take the beman types without ceremony. A public
signature moves to a beman type only when it gains something from the
reference model: `error_set_of::witness()` and `find_first` do, and
`fallible`, `collapse` and `recover` do not and stay on `std::expected`. Each
such move is listed in the plan and reflected in the paper that owns the
signature.
**Why:** With no conversion between the families, a public signature that
moves breaks every caller that declares a `std` type to receive it, as
measured on 2026-11-20. That cost is paid only where the reference model buys
something for the caller.
**Note:** Raised by stage
[internal-family](../coordination/reference-semantics-plan.md#internal-family).
The direction is given: internally the library uses the beman types, so that
it is always exercising the reference model (Steve, 2026-11-20). What is open
is how far "internally" reaches, because several of these are signatures.
Internal only, and uncontroversial: the accumulators in `expected.hpp`,
`error_set.hpp` and `typeclass_tree_adapters`, the witness slots of
`error_set_of`, `zip_list`'s length helpers. Public, and each a change a user
can see: `first_monoid<T>::value_type` and `find_first`'s return type;
`error_set_of::witness()`, which returns `const std::optional<E>&` and could
return `optional<const E&>`; `fallible`, `collapse` and `recover`, which take
and return `std::expected`; `zip_list<T>::repeated`; and the probe context in
`traversable_impl`, `applicative<std::optional<...>>`, which decides what a
conforming Traversable must be able to traverse into.
**Log:**
- 2026-11-20 — Raised by the audit behind the plan. *Proposed resolution:*
  internal uses move without ceremony. A public signature moves when it gains
  something from the reference model, which `witness()` and `find_first` do
  and `fallible` does not, and each such move is listed in the plan and
  reflected in the paper that owns the signature. Not a ruling.
- 2026-11-20 — Measured: with no conversion between the families
  ([context-family-keying](#context-family-keying)), a public signature that
  moves to a beman type stops compiling at every caller that declares a
  `std::optional` or `std::expected` to receive it, and moves back when the
  beman type becomes the standard one. `find_first` on a `std::vector<int>`
  is `std::optional<int>` today, and `fallible(42)` is
  `std::expected<int, error_set<>>`.
- 2026-11-21 — The conversion that would have softened this is ruled out
  ([context-family-keying](#context-family-keying)), so the cost above
  stands as measured: a caller holding a `std::optional` cannot receive a
  beman one without writing the cases out. The same ruling says the library
  works in terms of the beman types. Whether that reaches the signatures
  listed in the Note, or stops at what the library does inside them, is
  still the question here.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## instance-focus-selection

**Question:** May a context with more than one parameter have instances over
a parameter other than the default one, and how does a caller choose?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** Yes. A context with more than one parameter may have instances
over a parameter other than the default one. A flipped instance is a separate
lookup variable or object keyed on the same type, as
`accumulating_applicative` is, and a caller chooses it by naming it, as the
`*_with` verbs take any object. There is no `Flip<>` wrapper, so operands are
still read in place. Each focus has its own adaptation and its own lending
fact. Not scheduled: it is outside the reference-semantics plan, and
[grading-footprint](#grading-footprint) applies.
**Why:** The precedent exists and fits the rule that operands are never
converted. It also gives the sender questions a home: the channel a sender's
monadic operations run over is a choice of focus.
**Note:** Raised by Steve, from the observation that lending is a property of
one read ([context-family-keying](#context-family-keying), 2026-12-01), the
way the default monad instance for `expected` looks at one side. Every
instance here has one focus: the value of `optional` and `expected`, the
element of `vector`. `expected` has a second parameter and nothing is an
instance over it. There is no instance of anything for `std::pair`. The
sender instance has one channel, because the demonstration type has only one.
*Suggested (Steve):* a flipped set of instances for the either-shaped
contexts and for `pair`, and something for senders that makes the channel
the monadic operations run over choosable. The types are special enough,
`Either` and `pair` both, that two is the most a context will want and
generic code sees one.
**Log:**
- 2026-12-01 — Raised. What the library already has that bears on it, as
  observation and not design.
  *There is a precedent for a second instance on one carrier, and it is not a
  wrapper type.* `accumulating_applicative<std::expected<T, E>>` is a second
  lookup variable keyed on the same type as `applicative`, and the
  `*_with` verbs take any object. A flipped instance in that shape is another
  variable or another object, with no `Flip<expected<T, E>>` to convert to
  and from, which fits the rule that operands are read in place and never
  converted.
  *Part of the flipped set for `expected` exists under other names.* The
  monad over the error is `or_else` for `bind`, `transform_error` for
  `fmap`, `unexpected` for `pure`. Its short-circuit is the value. That is
  the disjunction: `alt(a, b)` yields the leftmost value and otherwise
  carries every operand's evidence at the join of their grades, which is
  the accumulating applicative over the error with the join fixed as the
  function. So one question a flipped set raises is whether `alternative`
  for `expected` is its own basis or the flipped instance seen from the
  value side.
  *Senders already have the families.* `let_value`, `let_error` and
  `let_stopped` are three binds, and `then`, `upon_error` and `upon_stopped`
  three maps, over three channels of one context; the third channel carries
  no value, so its focus is the unit. A channel-indexed instance names
  something P2300 has spelled three times. It meets
  [sender-monad-instance](#sender-monad-instance), still open, whose
  normalization problem is the same on every channel, and
  [sender-error-grade](#sender-error-grade), since choosing the error
  channel as the focus and reading it as a grade are two uses of one
  parameter.
  *`pair` needs the other side to be a monoid.* The applicative over one
  member of a `pair` has to combine the other, which is the writer; the
  monoid objects are here, and a `pair` instance would take one explicitly.
  Flipped, it takes one for the other member.
  *Each focus has its own lending fact,* which is where this started: the
  flipped instance over `expected<T, E&>` reads a lent error, and the
  default one over the same type does not read it at all.
  Not in the scope of the reference-semantics plan, and
  [grading-footprint](#grading-footprint) applies as it does to
  sender-error-grade. Not a ruling.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

---

## rebinding-reference-rules

**Question:** What are the rules for a rebinding reference type, stated
apart from any one implementation of one?
**Status:** OPEN 2026-12-01
**Note:** Raised by Steve. Refining these rules is, in his words, one of
the more important things he could be doing: there is a coherent theory, he
thinks, but it is not properly written down, and seeing it in code obscures
the essence with the accidents surrounding it. Doing it deliberately should
not be as hard as it is, since so many of the decisions end up having been
made for you (meant as the benefit to an author who follows the rules; see
the Log). He wants it pulled out of this log soon, to be discussed more
broadly, as a pattern.
The pieces were worked out on 2026-12-01 across the logs of two other
questions, where they arose, and are scattered there. This entry is the
index to them, so that pulling them out is a matter of following it. Where,
and in what form, is Steve's to decide and is not decided here.
- **What one is.** It binds like a reference, assigns like a pointer, and
  refuses what would dangle. A `T&` template argument asks for that and not
  for a `T&` inside. Against it, a literal reference, where the language
  supplies the read and assignment assigns through. The properties the
  beman types have are listed under "The model" in the
  [plan](../coordination/reference-semantics-plan.md) and asserted in
  `tests/beman/transpose/reference_model.test.cpp`.
  ([context-family-keying](#context-family-keying), the scope entries.)
- **Why the question arises for these types and no others.** Rebinding
  rules out a reference inside; a pointer inside makes the read a function
  the author wrote; an authored read has to say what the language says for
  a member. A type with value semantics needs none of it.
  ([context-family-keying](#context-family-keying), the scope entries.)
- **Own, lend, give.** Three relations of a wrapper to what its read
  produces, and what a type that lends warrants and does not.
  ([context-family-keying](#context-family-keying).)
- **Two facts, kept apart.** Whether the value may be moved from is read
  off the wrapper, by reading it whole. Whether a reference may outlive the
  wrapper cannot be observed and is declared; "not lent" never means
  "movable". (Stage
  [shallow-move](../coordination/reference-semantics-plan.md#shallow-move);
  [context-family-keying](#context-family-keying), the P4270 entry.)
- **A lender passes on only what it was granted.** Lifetime inherited and
  not extended, constness narrowing only, and the `boost::optional<T&>`
  defect as an escalation.
  ([context-family-keying](#context-family-keying).)
- **One property per type, for the main read.** Why there is nowhere to
  hang a second, what the other side defaults to, and the two things a
  member type can mean, what is held and what is rebound with.
  ([context-family-keying](#context-family-keying);
  [reference-error-grade](#reference-error-grade);
  [instance-focus-selection](#instance-focus-selection).)
- **The accounting.** Lippincott's tokens for value, lifetime and storage,
  rights and immunities, and what destructive move would have changed.
  ([context-family-keying](#context-family-keying), the last entries.)
**Known not to be settled:**
- A mutable lender that can be copied. It is what `optional<T&>` is, and
  the one part of the warrant with no accounting behind it.
- A wrapper over `T&&`, which would give and not lend, and for which the
  standard's two precedents disagree
  ([reference-error-grade](#reference-error-grade)).
- Which decisions the rules make for an author and which they leave.
  Nobody has gone through `optional<T&>` and `expected<T&, E>` sorting
  them. The plan's
  [model-disagreement](../coordination/reference-semantics-plan.md#model-disagreement)
  lists where the two differ, and each difference is either a decision the
  rules leave open or one of the two not following them.
**Log:**
- 2026-12-01 — Raised, with the index above. Nothing extracted yet.
- 2026-12-01 — Correction (Steve) to how the Note was first read. "So many
  decisions end up having been made for you" is the benefit and not the
  complaint: the audience is the author of a new rebinding reference type,
  who, following the rules, finds there are far fewer decisions of their
  own left to make. What is to be written down is a Pattern, or an Idiom,
  in the pattern-language sense.
  *What that changes, mine.* The shape is a pattern's and the index above
  fills it. The name is the term. The context is a type that must refer
  and be reseated. The problem is that the read is authored, with the
  `boost::optional<T&>` defect as what going wrong looks like. The forces
  are owning, lending and giving, and the two facts that pull apart. The
  solution is the rules. The consequences include the limits, that it is
  no drop-in for a pointer. The known uses are `optional<T&>`,
  `expected<T&, E>`, `unexpected<E&>`, and by degrees `reference_wrapper`,
  `span` and `function_ref`; `tuple<T&>` is the neighbouring pattern it is
  not.
  And the test of it is the one Steve names: hand the rules to someone
  writing such a type and count what is left for them to decide. From the
  model as the plan lists it, the rules settle storage, what construction
  binds to and refuses, copying, assignment, constness, the value category
  of the read, conversion to an owner, what the value-returning observers
  return, what comparison compares, `value_type`, and the lending
  declaration. Left to the author, as far as can be seen from here:
  whether there is an empty state, what the other side of the type is, and
  whatever the unsettled item above turns out to hold. That count has not
  been checked against a type written from the rules; it is read off two
  that were written before them.
- 2026-12-01 — Steve: assume for now that a difference between
  `optional<T&>` and `expected<T&, E>` is an accident; he knows of no
  deliberate one and has found many accidental. For the pattern that means
  the rules leave no decision of that kind open until one is shown to, and
  the third unsettled item above becomes a list of errors to find. The one
  found by probe the same day is in the plan's
  [model-disagreement](../coordination/reference-semantics-plan.md#model-disagreement).
- 2026-12-06 — Venue (Steve): a standalone pattern document in this repository
  first, built from the index above in the pattern form (name, context,
  forces, solution, consequences), then shaped into a WG21 paper. The rules
  themselves are what remains open.
- 2026-12-06 — Started: [the pattern document](../rebinding-reference-pattern.md),
  a first draft built from the index above. Readings still marked "to be
  confirmed" are kept apart in its last sections and are not part of the
  pattern until they are.
