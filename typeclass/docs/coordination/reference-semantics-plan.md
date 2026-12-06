# Reference semantics in the typeclass libraries

<!-- SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception -->

Plan, 2026-11-20. Branch `reference-semantics`, from `d22b799`. Long-running:
it is expected to take pulls from beman.expected while that library is still
changing.

The aim is that every library here is correct for a context that holds a
reference, `optional<T&>` and `expected<T&, E>`, and says in its paper what it
does with one. The instances exist for both the `std` types and the beman
types. Inside the libraries the beman types are the ones used, so that the
reference model is exercised by the code itself and not only by tests written
for it (Steve, 2026-11-20).

## The model

A `T&` template argument asks for reference semantics. It does not ask the
wrapper to contain a `T&`: the wrapper stores a `T*` and presents it as a
reference. The principles the rest of this plan leans on:

- **Storage** is a pointer. Nothing constructs a `T` through the wrapper.
- **Binding** is as a reference binds, and never to a temporary. The
  dangling overloads are deleted, not constrained away.
- **Assignment** rebinds, in every state.
- **Const and value category are shallow.** `*o` is `T&` for a `const`
  wrapper and for an rvalue one. Deep `const` is `optional<const T&>`.
- **Conversion to an owning wrapper copies** the referent, even from an
  rvalue.
- **Value-returning observers return values**, and `transform` wraps what the
  callable returns, a reference included.
- **Comparison** is of referents.
- **`value_type` is `T`.** It is what generic code names to hold on to a
  value, and what it materializes must own its storage. The reference is
  `decltype(*x)`.

The statement of the model is `docs/reference-semantics.md` in beman.expected.
It is not upstream yet; it will arrive under `vendor/expected/docs/` with a
later pull. `optional<T&>` in beman.optional is the reviewed design and the
default where the two libraries differ. The properties the instances depend
on are asserted in
[`reference_model.test.cpp`](../../tests/beman/transpose/reference_model.test.cpp).

## What was found

Measured on this branch, GCC 16 at C++26 unless a row says otherwise.

**The question is already live for the std types.** libstdc++ 16 and
libc++ 23 ship `std::optional<T&>` at C++26. The instances are keyed on
`std::optional<V>` by pattern and match it with `V = int&`, unconstrained. So
P3200's proposed instance for `optional` already has behavior on
`optional<T&>`, and nobody chose it. All of it is pinned in
[`reference_current_state.test.cpp`](../../tests/beman/transpose/reference_current_state.test.cpp):

| What | Today | Question |
| ---- | ----- | -------- |
| `invoke(f, lvalue optional<int&>)` | `f` gets `const int&` | [reference-operand-constness](../transpose/decisions.md#reference-operand-constness) |
| `invoke(f, rvalue optional<int&>)` | `f` gets `int&` | same |
| `fmap`, `bind` on `optional<int&>` | `f` gets `int&` | same |
| `f` returns `int&` | result is `optional<int>`; member `transform` gives `optional<int&>` | [reference-result-wrapping](../transpose/decisions.md#reference-result-wrapping) |
| `applicative<optional<int&>>.pure(lvalue)` | `optional<int>`, while `zero()` is `optional<int&>` | [reference-context-pure](../transpose/decisions.md#reference-context-pure) |
| element of `optional<int&>` | `int`, from `value_type`; `carrier_value` reads the template argument instead | [reference-element-reading](../transpose/decisions.md#reference-element-reading) |
| `alt(optional<int&>, optional<int&>)` | no viable overload | [reference-disjunction-join](../transpose/decisions.md#reference-disjunction-join) |
| `alt(optional<int&>, int&)` | no viable overload; a hard error before [soft-failure](#soft-failure) | same |
| `eliminate` with arms returning `int&` | `int`; `std::visit` gives `int&` | [reference-result-wrapping](../transpose/decisions.md#reference-result-wrapping) |
| `transpose(vector<optional<int&>>)`, `traverse` into `optional<int&>` | not callable | [reference-traversal-result](../transpose/decisions.md#reference-traversal-result) |

**The beman types have no instances.** Not `applicative`, `functor`, `monad`
or `alternative`, and `beman::expected::expected` is not a graded context.
Every trait the instances are built from names the std template:
[context-family-keying](../transpose/decisions.md#context-family-keying).

**Where the headers depend on the std types.** From an audit of
`include/beman/**`, by kind:

| Kind | Where |
| ---- | ----- |
| Instances and the traits under them | `transpose/optional.hpp`, `transpose/expected.hpp`, `transpose/error_set.hpp` (`is_expected_v`, `grade_of`, every `rebind_grade`), `transpose/alternative.hpp` (`is_failure_carrier`) |
| Public signatures, transpose | `first_monoid`, `find_first`, `error_set_of::witness()`, `recover`, `collapse`, `fallible`, `zip_list::repeated`, the `monad<expected>` `bind` parameter |
| Public signatures, fingertree | `view_l`, `view_r`, `search`, `split`, `at`, `min`, `max`, `pop_min`, `pop_max`, `optional_min_monoid`, `optional_max_monoid` |
| Public signatures, tree_algorithms | `child_slot<A>::type`, which is the type of every layer's child members; `view_l`, `view_r` on the fringe tree |
| Internal only | accumulators in `expected.hpp`, `error_set.hpp`, `tree_typeclasses.hpp` and the adapters; the witness slots of `error_set_of`; `zip_list`'s length helpers |
| Conformance probes | `traversable_impl` and `traversable_object` probe with `applicative<std::optional<...>>`; `find_first_probe_witness` |

The tests carry about 1,200 uses of the std types, 1,091 of them in
`tests/beman/transpose`.

**Assumptions in the instances that a reference breaks or bends.** All of them
are in `optional.hpp` and `expected.hpp`: `remove_cvref_t` on a callable's
result before it is wrapped; `contained_ref_t` adding `const`;
`const std::optional<A>&` parameters with the element spelled `const A&`;
`value_type` and `error_type` read as the held types; default construction of
a result, which `expected<T&, E>` does not have. A sixth, `std::move(*x)` on
an error or an accumulator, is gone: see the next paragraph.

**Nothing moves from a referent, and one spelling that would have is
removed.** An rvalue wrapper over a reference says nothing about the object
it refers to. Code that reads the wrapper and then moves the result,
`std::move(*x)`, moves from an object the wrapper was only lent. That is the
`boost::optional<T&>` defect, where assigning an expiring `optional<T&>` to an
`optional<U>` moved out of the referent, and it is what beman.expected's
review guides call access-then-move. The safe spelling moves the wrapper and
then reads it, `*std::move(x)`, which leaves the value category to the
wrapper's own rvalue accessor: `T&&` where it owns, `T&` where it lends. For
an owning wrapper the two are the same expression in effect, and nobody can
tell them apart by reading. Audited 2026-12-01, by behavior on GCC 16 with
libstdc++ and Clang 23 and 24 with libc++:

| Where | Finding |
| ----- | ------- |
| `std::optional<T&>` in both standard libraries: converting construction and assignment to `optional<T>`, `value`, `value_or`, `transform`, `and_then` from an rvalue | Referent kept. |
| beman.optional and beman.expected: the same, on the value and the error side, from `unexpected<E&>`, and for `expected<void, E&>` | Referent kept. 35 probes, none moved. |
| `invoke`, `fmap`, `bind` on an rvalue `std::optional<T&>` with a callable that takes its argument by value | Referent kept. `forward_contained` was already `*std::forward<OPERAND>(operand)`. |
| `alt`, `transpose`, `traverse` on a reference context | Not callable, so nothing to steal; each is an open question in the table above. |
| `expected.hpp`, eight returns of the form `std::move(*failure)`, `std::move(*accumulated)`, `std::move(*evidence)`, `std::move(*produced)` | Latent. The wrapper is a `std::optional<ERROR_TYPE>` or the continuation's own result, which own their value for every type `std::expected` admits. With `ERROR_TYPE = E&` the accumulator refers to the *operand's* error, an lvalue operand's included, and the return would have moved from it wherever the result's error alternative owns. Rewritten to `*std::move(x)`. |
| `error_set.hpp`, two in `collapse` | Not reachable: the accumulator holds a decayed result. Rewritten anyway, so that a search for the spelling in `include/beman/transpose` finds nothing. |
| `forward_at`, `zip_list`, the `vector` traversal | Access-then-move on a container element, and correct: `std::array` and `std::vector` own their elements and cannot hold a reference, and their `operator[]` is not ref-qualified, so the wrapper-first spelling would silently stop moving. They are safe because no instance is registered for a structure that borrows (`span`, a view). One that was would steal from the underlying range the same way, since a view is nearly always an rvalue. |
| fingertree and tree_algorithms | Every `std::move(*x)` is on an optional the function made or was passed by value, over an owning type. Two of the open questions would change that: see their logs. |

The repair needed no ruling, as [soft-failure](#soft-failure) did not: no
answer to any open question lets an instance move from a referent. It is
stage [shallow-move](#shallow-move).

**Moving and lending are two facts, and a sibling paper already marks the
second.** Whether a value may be moved from is read off the wrapper: it is
what an rvalue read yields. Whether a reference may leave a call is not: an
rvalue `unique_ptr<T>` reads as `T&` and takes the referent with it. P4270R1,
*Free Value Or Else*, declares that second fact with
`enable_borrowed_nullable`, on for `T*`, `optional<T&>` and `expected<T&, E>`,
and uses the same wrapper-first read for the first. Every question here that
lets a reference out of an instance needs the same declaration, and
`alt` with a last operand that cannot fail is that paper's `value_or` and
`reference_or` under another join. Logged 2026-12-01 under
[context-family-keying](../transpose/decisions.md#context-family-keying),
[reference-result-wrapping](../transpose/decisions.md#reference-result-wrapping)
and
[reference-disjunction-join](../transpose/decisions.md#reference-disjunction-join).

**Toolchains.** The vendored headers and both new tests compile on GCC 13 to
17 and Clang 19 to 23, at C++23 and C++26, on libstdc++ and libc++. GCC 12
cannot compile beman.expected. Clang 19 at C++23 reports 28 warnings from
beman.expected for `= delete` with a message. MSVC and AppleClang are not
available here: [vendored-toolchain-floor](#vendored-toolchain-floor).

## Stages

In reading order. The number is not the identity; refer to a stage by its
slug.

### Stage 1 — [vendoring](#vendoring) {#vendoring}

Done. beman.optional and beman.expected are git subtrees under `vendor/`,
built by their own `CMakeLists.txt`, linked into `beman.transpose`, and
installed as their own packages. See [vendoring.md](../vendoring.md).

### Stage 2 — [model-pin](#model-pin) {#model-pin}

Done. `reference_model.test.cpp` asserts the properties of the model the
instances will rely on, against the vendored headers. A pull that changes the
model fails there.

### Stage 3 — [current-state](#current-state) {#current-state}

Done. `reference_current_state.test.cpp` records what the instances do with a
reference today, one block per open question, under the rule in
[golden-vs-scheduled-assertions](../transpose/decisions.md#golden-vs-scheduled-assertions).
It is not golden. A stage that answers a question flips its block first.

### Stage 4 — [soft-failure](#soft-failure) {#soft-failure}

Done; it needed no ruling. `alt(optional<T&>, T&)` was a hard error from
inside `std::variant`, so a probe that asked whether the call could be made
was itself ill-formed. `detail::joins_into` in `alternative.hpp` now asks
first whether the join can be formed, and the call does not match. Both
disjunctions, over `optional` and over `expected`, go through that concept.
The assertion that can now be written is in the current-state file.

`eliminate` was checked for the same shape and does not have it: it decays
its arms before joining them, which is its own entry in the table above.

### Stage 5 — [shallow-move](#shallow-move) {#shallow-move}

Done; it needed no ruling. The access-then-move returns in `expected.hpp`
and `error_set.hpp` are `*std::move(x)`, and
[`reference_shallow_move.test.cpp`](../../tests/beman/transpose/reference_shallow_move.test.cpp)
runs each instance operation that accepts a reference context today on an
rvalue one, with a callable that takes its argument by value, and checks that
the referent was not moved from. A control checks that an owning operand
still is. The model's half, the wrappers' own conversions, assignments and
rvalue observers on both the value and the error side, is in
`reference_model.test.cpp`.

That file is permanent, unlike the current-state file. A stage that makes a
new operation reachable for a reference context adds its case there, with the
referent's identity or moved-from state checked and not only its value.

What the rewritten returns do with a reference error cannot be tested until
an instance exists for a context that has one, which is stage
[beman-instances](#beman-instances). Until then they are covered by the
existing suite, which they do not change, and by the search: `std::move(*`
finds nothing in `include/beman/transpose`.

### Stage 6 — [beman-instances](#beman-instances) {#beman-instances}

**Unblocked 2026-12-06:** every question it needs is decided.

Needs [context-family-keying](../transpose/decisions.md#context-family-keying).
Instances of everything `optional.hpp` and `expected.hpp` register, for the
beman families, over contexts that own their values. No behavior for
references is decided here: where a reference reaches an instance, it does
what the std instance does today, and the current-state file says what that
is.

The two families are the first two of an open set: a wrapper the library
has never heard of comes in the same way, by an adaptation its programmer
supplies, and never by a conversion (Steve, 2026-11-21; there will be none
between the beman and std wrappers either). So what this stage builds is the
extension point, and the beman and std instances are its first two uses.

The instance tests run over both families. They are 1,091 uses of the std
types today; the tests become templates over the family, or typed test cases,
before the second family is added, so that the second family is a list entry
and not a second copy of the suite.

The adaptation reads an operand's value and error from the whole operand,
forwarded, and never from an lvalue it then moves; that is the rule of stage
[shallow-move](#shallow-move), and for a family the library cannot name it is
the adaptation's author who has to keep it. See the log of
[context-family-keying](../transpose/decisions.md#context-family-keying).

Done when: every instance test passes for both families; the goldens are
unchanged for std; the wording regenerates to the same fragments, or the
difference is the one the keying ruling predicted; the beman block of the
current-state file is gone; `reference_shallow_move.test.cpp` has a beman
half, with `expected<T&, E>` and `expected<T, E&>` operands.

### Stage 7 — [reference-rulings](#reference-rulings) {#reference-rulings}

**Unblocked 2026-12-06:** every question it needs is decided.

Needs the six questions in the table above, plus
[reference-error-grade](../transpose/decisions.md#reference-error-grade). Each
is answered separately and lands separately: flip its block in the
current-state file, change the instances, regenerate the wording, and say in
P3200 what the instance does. `expected<T&, E>` and `unexpected<E&>` are
covered through the beman family only, since the standard has neither.

The order that minimizes rework:
[reference-element-reading](../transpose/decisions.md#reference-element-reading)
first, since the conformance concepts start from it; then
[reference-operand-constness](../transpose/decisions.md#reference-operand-constness)
and [reference-result-wrapping](../transpose/decisions.md#reference-result-wrapping),
which between them fix every signature; then
[reference-context-pure](../transpose/decisions.md#reference-context-pure),
which depends on the wrapping answer; then the join, the traversal and the
grade, each of which is local.

Done when: the current-state file is deleted; the law suite runs over
`optional<T&>` and `expected<T&, E>` with referents whose identity is checked,
not only their value, and with a callable that takes its argument by value
on an rvalue context, so that a moved-from referent fails a law and not only
[`reference_shallow_move.test.cpp`](../../tests/beman/transpose/reference_shallow_move.test.cpp);
no `std::move(*x)` on a wrapper that can hold a reference, in any of the
three libraries.

### Stage 8 — [internal-family](#internal-family) {#internal-family}

**Unblocked 2026-12-06:** every question it needs is decided.

Needs [library-made-context](../transpose/decisions.md#library-made-context)
for the public signatures; the internal uses need nothing. Every `optional`
and `expected` the libraries make for their own purposes is the beman one.

### Stage 9 — [consumers](#consumers) {#consumers}

**Unblocked 2026-12-06:** every question it needs is decided.

Needs [lookup-result-reference](#lookup-result-reference) and
[child-slot-family](#child-slot-family). fingertree and tree_algorithms take
up the reference model where it pays: lookups that return a reference instead
of a copy, and child slots that hold a reference instead of a pointer.

### Stage 10 — [upstream](#upstream) {#upstream}

Runs alongside the others. Send the carried CMake change to both upstreams.
Report to beman.expected what this work finds in it; so far the `= delete`
message warnings on Clang 19 at C++23, GCC 12, and that MSVC cannot compile
the header at all
([vendored-toolchain-floor](#vendored-toolchain-floor)). The last of those
was found and fixed upstream independently, and arrived with the pull to
`eb4a636`; the first two still hold at that commit. The differences from
`optional<T&>` are reported as
[bemanproject/expected#128](https://github.com/bemanproject/expected/issues/128)
([model-disagreement](#model-disagreement)). Pull from both, and keep `reference_model.test.cpp` current with what the
instances actually rely on.

## Questions

The questions about what an instance does are in
[`docs/transpose/decisions.md`](../transpose/decisions.md), which governs
that library, and are linked from the table and the stages above. The
questions below cross libraries or concern the vendoring itself. Same shape,
same rule: a slug names the question, and answering it graduates the entry in
place.

### vendored-package-install

**Question:** Should installing this repository install beman.optional and
beman.expected?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** An option, `BEMAN_TYPECLASS_USE_VENDORED`, default on. Off means
`find_package(beman.optional)` and `find_package(beman.expected)`, and nothing
installed for them; the vcpkg port and any packager set it off. Implemented
when beman.expected has a release with the model this work needs, since until
then there is nothing for `find_package` to find.
**Why:** A prefix with nothing else gets a working install, and a prefix that
has the real packages, or a port that owns them, is not collided with.
**Note:** It does now. Each vendored project calls its own
`beman_install_library`, so `cmake --install` writes
`lib/cmake/beman.optional`, `lib/cmake/beman.expected` and their headers
beside the libraries of this repository, and `beman.transpose`'s package
configuration calls `find_dependency` on both. That is correct in a prefix
that has nothing else. It collides with the real packages in a prefix that
has them, and the vcpkg port (`port/`) would install files that the
`beman-optional` port owns. The installed copy is also whatever commit is
vendored, under the upstream's own version number.
**Log:**
- 2026-11-20 — Raised by stage [vendoring](#vendoring). *Proposed
  resolution:* an option, `BEMAN_TYPECLASS_USE_VENDORED`, default on. Off
  means `find_package(beman.optional)` and `find_package(beman.expected)`
  and nothing installed for them; the port and any packager set it off.
  Deferred until beman.expected has a release that has the model this branch
  needs, because until then there is nothing for `find_package` to find. Not
  a ruling.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

### vendored-toolchain-floor

**Question:** Which compilers must the libraries build on once their headers
include the vendored ones, and what happens on a compiler a vendored library
does not support?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** The floor stays: GCC 14 and Clang 19, with MSVC and AppleClang
at C++23. GCC 12 is unsupported. Clang 19's warnings at C++23 on `=
delete("...")` in beman.expected are tolerated; the vendored targets are
`SYSTEM`, so they are not reported against this repository's code.
**Why:** The MSVC half of the question was answered by the pull of
beman.expected `eb4a636`, which builds there and whose own CI now tests MSVC.
Nothing else needed moving.
**Note:** `beman.transpose` documents GCC 14 and Clang 19 as its floor and
tests MSVC and AppleClang at C++23. Measured here: the vendored headers
compile on GCC 13 to 17 and Clang 19 to 23, which covers the documented
floor. Three things are outside it. GCC 12 cannot compile beman.expected:
`unexpected.hpp` has no definition of `reference_constructs_from_temporary_v`
where the library lacks the trait and the compiler lacks the builtin. Clang 19
at C++23 warns on every `= delete("...")` in beman.expected: the library
guards the construct on `__cpp_deleted_function`, which Clang 19 defines at
C++23 while still calling the construct a C++2c extension. The vendored
targets are added as `SYSTEM`, so the warnings are not reported against this
repository's code. And beman.expected's own CI has no MSVC row,
while this repository's has two.
**Log:**
- 2026-11-20 — Raised by stage [vendoring](#vendoring). Nothing in
  `include/beman/**` includes a vendored header yet, so CI is unaffected
  until stage [beman-instances](#beman-instances). *Proposed
  resolution:* the floor stays where it is; find out what MSVC does by
  pushing the branch and reading CI, before stage beman-instances depends on
  the answer; fix what it finds in beman.expected, upstream. Not a ruling.
- 2026-12-01 — CI read, run of 2026-11-30 on the pull request. Every job
  passes except the six MSVC ones, and those fail in one place: MSVC cannot
  compile `vendor/expected/include/beman/expected/expected.hpp`. Four
  out-of-class member definitions of the primary template are rejected with
  C2244, "unable to match function definition to an existing declaration":
  the converting constructor `expected(U&&)`, `operator=(U&&)`, and both
  `error_or` overloads. In each, the requires-clause in the class names the
  class or a member type through the injected-class-name (`expected`,
  `error_value_type`) and the one on the definition spells it out
  (`expected<T, E>`, `typename expected<T, E>::error_value_type`). GCC and
  Clang treat the two as the same declaration; MSVC does not. Only the
  first errors are known: nothing says the reference specializations
  compile once these do. So the answer to the second half of the question
  is that the branch is red on MSVC as soon as anything includes the
  header, which `reference_model.test.cpp` already does, and stays red
  until beman.expected builds there. It is added to what stage
  [upstream](#upstream) reports. Not a ruling: whether to carry a fix under
  `vendor/expected` meanwhile, to keep the two new tests off MSVC, or to
  let the branch stay red there, is still open.
- 2026-12-01 — Pulled beman.expected to `eb4a636`. It spells the four
  constraints as their declarations do, and its own CI now builds and tests
  with MSVC, so the Note's last sentence no longer holds and the choice
  left open in the entry above should not need making. Whether this
  repository's MSVC jobs pass is for the CI run on the pull to say; nothing
  here can build with MSVC. Re-measured at the new commit: GCC 12 still
  cannot compile the header, and Clang 19 at C++23 still gives the 28
  `= delete` warnings.
- 2026-12-01 — CI read, run on the pull (`0fd4f6db`): every job passes,
  the six MSVC ones included. The floor this repository documents is met by
  the vendored headers on every compiler its CI has. That run covers what
  includes them today, the three reference tests; it says nothing yet about
  the instances, which include neither until stage
  [beman-instances](#beman-instances).
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

### model-disagreement

**Question:** Where beman.optional and beman.expected disagree about the
model, which does an instance assume?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** `optional`'s policy is the model. The instances assume it for
both families and use only what the two agree on. Where beman.expected
differs, the difference is a defect: it is listed under
[vendored-defects](#vendored-defects), reported upstream, and fixed by a pull,
never worked around in the instances.
**Why:** The model's own notes hold that `optional` is the default and that
most of the differences are not justified, and an instance written against two
policies would be written twice.
**Note:** The model's own notes list where the two differ: tagged
construction of the value, binding to the contents of an owning wrapper,
whether a dangling conversion is deleted or constrained away, the assignment
overloads, and deleted overloads beyond the dangling case. The notes hold that `optional` is the default and that most of the
differences are not justified, and beman.expected has work in progress to
align with it. An instance written against today's `expected` would have to
be written twice.
**Log:**
- 2026-11-20 — Raised while writing the plan. *Proposed resolution:* the
  instances assume the `optional` policy for both, use only what the two
  already agree on, and where they need more the fix goes to beman.expected
  and arrives by a pull. `reference_model.test.cpp` asserts only agreed
  properties, plus the `value_type` disagreement, stated as one, so that the
  pull that removes it is noticed. Not a ruling.
- 2026-11-20 — Correction (Steve): `value_type` is not one of the
  disagreements. `expected<T&, E>::value_type` as `T&` is an error in
  beman.expected, being fixed there, and the first draft of this entry was
  wrong to list it as a difference between two models. It is removed from
  the Note and tracked under [vendored-defects](#vendored-defects).
  `reference_model.test.cpp` no longer asserts it. The correction is about
  that one member. It is the outcome the proposed resolution expects, an
  error fixed in beman.expected and taken by a pull, but the question
  stays open for the differences still in the Note.
- 2026-12-01 — Working assumption (Steve): for now, a difference between
  the two is an accident. He knows of none that is deliberate and has
  found many that were not. So an instance assumes `optional`'s behavior,
  a difference is reported to beman.expected as an error, and it is
  tracked under [vendored-defects](#vendored-defects) like any other. Not
  yet a ruling on the question, which stays open against the chance that
  one turns out deliberate.
  Measured at `eb4a636`, GCC 16, for a wrapper over `int&`. Agreeing:
  neither is constructible from `in_place` and an lvalue; both delete the
  conversion from a temporary and do not constrain it away, since a call
  with a second viable overload is ill-formed for both; both assign from
  an lvalue and refuse an rvalue; both refuse an rvalue owning wrapper;
  `emplace`, `operator->` and `value()` on an rvalue give the same types;
  both are trivially copyable. Differing, one found: `optional<T&>` binds
  to what an lvalue `optional<T>` holds, by construction and assignment,
  and `expected<T&, E>` does neither from an lvalue `expected<T, E>`.
  That is two of the Note's five kinds probed and now agreeing, one still
  differing, and two (the assignment overloads beyond these, and deleted
  overloads beyond the dangling case) not probed one by one. The list is
  what a short probe found, not a comparison of the two interfaces.
- 2026-12-01 — A wider comparison, 71 properties over construction,
  assignment, `emplace`, the observers, comparison, the member types and
  `transform`, the same on GCC 16 at C++23 and C++26 and on Clang 23 with
  libc++. 62 agree. The nine that differ are three things: the binding to
  an owning lvalue above; `noexcept` on rebinding assignment; and an
  `operator==` that is not constrained by what it compares. All three are
  reported together as
  [bemanproject/expected#128](https://github.com/bemanproject/expected/issues/128)
  and listed under [vendored-defects](#vendored-defects). Still not
  compared: the monadic operations other than `transform`, and the error
  side of `expected<T, E&>`, which `optional` has nothing to set against.
  A referent that is an array or a function is admitted by `optional<T&>`
  and not by `expected<T&, E>`; D4280 says that is intended, which makes
  it the one difference so far that is deliberate.
- 2026-12-01 — Correction, on Steve's question: "deliberate" was the wrong
  word for the array and function referent. Nobody decided the two should
  differ there. `expected<T, E>` already refuses an array `T` and an array
  or non-object `E`, as the standard requires of it, and the reference
  forms kept those requirements for the referent. `optional<T&>` loosened
  the same requirement of its own base template and then needed LWG 4304
  to make `value_or` well-formed for such a referent. D4280 says it "does
  not rewrite `expected` to pick that up", gives the cost, which is
  `value_or` and `error_or` returning by value and `value()` throwing a
  copy of the error, and leaves it "without explicit direction". So it is
  a difference inherited from the base template and knowingly left, the
  same in origin as the accidents and different only in being written
  down. No difference found so far was chosen for its own sake.
- 2026-12-01 — Steve asked whether `expected` could take the LWG 4304 fix
  and admit the wider referent. Tried on a scratch copy of the header at
  `eb4a636`, not in the vendored tree. What LWG 4304 did to
  `optional<T&>::value_or` is constrain it away for a referent that is not
  a non-array object, and spell its return type `decay_t<T>` so that the
  declaration is well-formed for the types it is not offered to.
  `expected<T&, E>::value_or` already carries that constraint and the
  same body; what is missing is the return type, still `remove_cv_t<T>`,
  and the two requirements on `T` in the class. With those four lines
  changed, `expected<int(&)[3], int>` and `expected<int(&)(int), int>`
  construct, rebind, copy, dereference, and go through `transform`,
  `and_then`, `or_else`, `transform_error` and a throwing `value()`, with
  `value_or` absent for them, on GCC 16 at C++23 and C++26 and Clang 23
  with libc++. Not run: beman.expected's own tests, three of which assert
  today that an array `T` is refused, and nothing was done to the wording.
  That is the value side only. For a reference `E` whose referent is an
  array or a function, two of D4280's three costs are real and have no
  counterpart in `optional`: `error_or` returns the error by value, and
  `value()` throws a `bad_expected_access` holding a copy of it. A decayed
  copy there would be a pointer to a lent object leaving in an exception.
  The two sides separate cleanly, and the value side is the one
  `optional<T&>` is the model for.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above. This confirms the working assumption under which the
  2026-12-01 findings were reported as bemanproject/expected#128.

### vendored-defects

Not a question: the known errors in the vendored trees that this work has
met, each with where its fix stands. A defect is not a design fork, so
nothing here is decided by an instance and nothing here is worked around in
the instances without saying so in this list. Remove an entry when the pull
that fixes it lands.

- **`expected<T&, E>` does not bind to what an lvalue `expected<T, E>`
  holds; `optional<T&>` does, from `optional<T>`** (found 2026-12-01).
  Taken to be an error under the working assumption in
  [model-disagreement](#model-disagreement), confirmed as one by the ruling
  there (2026-12-06). Reported as
  [bemanproject/expected#128](https://github.com/bemanproject/expected/issues/128).
  Recorded in the vendored-difference block of
  [`reference_current_state.test.cpp`](../../tests/beman/transpose/reference_current_state.test.cpp);
  the pull that makes `expected` follow fails that block.
- **Rebinding assignment of `expected<T&, E>` is not `noexcept`;
  `optional<T&>`'s is** (found 2026-12-01). From an lvalue, and from
  another reference `expected`; construction and `emplace` are. Reported
  in the same issue. Nothing here depends on it yet, so it has no block;
  the instances' exception specifications will, from stage
  [beman-instances](#beman-instances).
- **`operator==` on `expected` is viable for a type with no `==`** (found
  2026-12-01). In the primary template too, so not a reference
  difference; `optional` and libstdc++'s `std::expected` constrain it.
  Reported in the same issue. It makes a probe of whether two `expected`s
  can be compared answer yes when they cannot.

- 2026-12-01 — `expected<T&, E>::value_type` was `T&` and is `T` (Steve,
  2026-11-20). Fixed by the pull to beman.expected `eb4a636`; its block in
  the current-state file failed on that pull, as intended, and is deleted,
  and `reference_model.test.cpp` asserts the member for both libraries.

### lookup-result-reference

**Question:** Should a lookup in a persistent structure return a reference to
the element it found?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** Yes for `at`, `search`, `min` and `max`: the lvalue overload
returns `optional<const T&>` into the tree, and the rvalue overload returns
`optional<T>` by value. The operations that return a tree, `view_l`, `view_r`,
`split`, `pop_min` and `pop_max`, do not change. A change to Paper C's
surface.
**Why:** The point of a persistent structure is that elements are shared and
never copied, and a reference into an lvalue tree is as stable as the tree. An
owning wrapper propagates its value category, so a temporary tree hands out a
copy.
**Note:** fingertree's `at`, `search`, `min` and `max` return
`std::optional<T>`: a copy of an element out of a structure whose point is
that elements are shared and never copied. `optional<const T&>` is the type
the lookups were waiting for. The container already hands out references
where it has no failure to report: `front`, `back`, `head_ref` and `last_ref`
return `const T&` into the leaf, with a precondition in place of an empty
state. The nodes of a persistent tree are immutable
and live as long as any version that shares them, so a reference into an
lvalue tree is as stable as the tree. A reference into a temporary tree is
not, and the model has the rule for that: an owning wrapper propagates its
value category, so the lvalue overload returns `optional<const T&>` and the
rvalue overload returns `optional<T>` or is deleted. `view_l`, `view_r`,
`split`, `pop_min` and `pop_max` return new trees along with the element and
are a different case. These are the container's public signatures, so the
surface is Paper C's.
**Log:**
- 2026-11-20 — Raised by the audit. *Proposed resolution:* yes for `at`,
  `search`, `min` and `max`, with the rvalue overload returning by value;
  no change to the operations that return a tree. A change to Paper C's
  surface, so Steve's call. Not a ruling.
- 2026-12-01 — Observation from stage [shallow-move](#shallow-move). The
  container's own `std::move(*x)` and `std::move(x->member)` are all on a
  `View`, a `Split` or a `Digit` the function has just built, which owns
  what it holds; nothing there can reach a caller's object today. Under the
  proposed resolution the referent is `const`, so a leftover `std::move` on
  the result of a lookup would not steal. It would copy, silently, which is
  the cost the change exists to remove; the test for it is a copy count, as
  the tree tests already keep, and not a moved-from check. `head` and
  `search` are written as "build the view or the split, then move the
  element out of it", and that element is a copy in a temporary: a
  reference-returning `search` cannot be the same body with a different
  return type.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.

### child-slot-family

**Question:** What is a child slot that refers to an existing node: an
`optional` of a pointer, or an `optional` of a reference?
**Status:** DECIDED 2026-12-06
**Decided by:** Steve Downey, 2026-12-06, in an interview over the open
questions.
**Decision:** Yes. `child_slot` over `A` stays as it is; the projections use a
reference `A`, so a child of an existing tree is `optional<const
BinaryTree<T>&>`, and `make_slot` binds for it instead of constructing.
tree_algorithms' explicit tier may link beman.optional directly; it still may
not depend on beman.transpose.
**Why:** One empty state instead of two, and binding is what the model
requires anyway, since nothing is constructed through a reference wrapper.
**Note:** `child_slot<A>::type` is `std::optional<A>` for every complete `A`.
The projections that walk an existing tree use `A = const BinaryTree<T>*`, so
a child is an `optional<const BinaryTree<T>*>`: two empty states, `nullopt`
and an engaged null, of which only one is ever used. `optional<const
BinaryTree<T>&>` is the same pointer with one empty state.
`child_slot.hpp` is in tree_algorithms' explicit tier, which may not include
beman.transpose; taking beman.optional there means linking it directly.
**Log:**
- 2026-11-20 — Raised by the audit. *Proposed resolution:* leave
  `child_slot` over `A` as it is, change the projections to a reference `A`,
  and let `make_slot` bind instead of construct for it, which the model
  requires anyway since nothing is constructed through a reference wrapper.
  Whether the explicit tier may depend on beman.optional is a Paper D
  independence question and is Steve's call. Not a ruling.
- 2026-12-01 — Observation from stage [shallow-move](#shallow-move).
  `binary_payload_model::node` and `fixed_binary_payload_model::node` in
  `tree_typeclasses.hpp` take their children as `std::optional<rebind<U>>`
  by value and pass `std::move(*left)` on. Those are subtrees the traversal
  has just built, so the move is right today. If a slot of reference `A`
  ever reaches a signature like that, the same line reads through a lent
  node: with the `const` referent proposed here it copies a whole subtree
  without saying so, and with a mutable one it would move a node out of the
  tree being projected. The binding path of `make_slot` takes the slot
  whole, `*std::move(slot)`, for the same reason the instances do.
- 2026-12-06 — Ruling (Steve), in an interview over the open questions: see
  Decision above.
