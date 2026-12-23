# Conformance suite

The catalogue's checkable rules, as one set of tests instantiated for each wrapper.
A test that fails is a cell of the audit matrix that does not hold: it stays red until the library is fixed.
There is no list of expected failures.

```sh
conformance/run.sh                      # build and run with g++-16 and clang++-23
conformance/run.sh -- -LE do-not-repeat # leave out the cells optional cannot change
conformance/run.sh -- -L value-result-lender
```

## What a test is

A test is named `slug/row/case`.
The slug is the rule's section in [the catalogue](../catalogue/rules.md), the row is the wrapper, and the case is what is checked.
Each test carries the slug and the row as CTest labels, so `ctest -L <slug>` runs one rule and `ctest -L <row>` one wrapper.

There are four kinds.

- **Static.** A property decided at compile time and reported at run time: a refusal by a deleted overload or a constraint, the category of every read, triviality.
  A failing static check fails its own test and leaves the rest to run.
- **Runtime.** Behaviour, under AddressSanitizer and UndefinedBehaviorSanitizer: rebinding, `swap`, wrapping a reference result.
  Each case runs in its own process, so a sanitizer abort fails one test.
- **Refusal.** A call a rule says is ill-formed, compiled on its own.
  It holds when it does not compile.
  Each has a control, `<case>-control`, the same call from an lvalue, which must compile; a refusal whose control also fails shows a broken test, not a rule held.
  Where the rule names the refusal form, the diagnostic must match too: `refusal-form` requires the word "deleted".
- **Acceptance.** A call a rule says an operation accepts from an rvalue, compiled on its own.
  It holds when it compiles, and so must its control from an lvalue.
  These are the calls that were refusals until the ruling of 23 December 2026: the result of a function handed to a monadic operation, `fmap` or `bind`.
  Compiling them says nothing of whether a use of the result dangles; that is the caller's to see to, and the catalogue's probes run the uses.

`optional` has shipped and will not change.
Its rows carry the label `do-not-repeat`, and a cell of theirs that fails is recorded in the catalogue as a thing not to repeat or a library issue.

## Rows

| Row | Lent form | Owning form |
|---|---|---|
| `beman-optional` | `beman::optional::optional<X&>` | `optional<X>` |
| `std-optional` | `std::optional<X&>` | `std::optional<X>` |
| `expected-value` | `beman::expected::expected<X&, int>` | `expected<X, int>` |
| `expected-error` | `expected<int, X&>` | `expected<int, X>` |
| `expected-void-error` | `expected<void, X&>` | `expected<void, X>` |
| `expected-both` | `expected<X&, X&>` | `expected<X, X>` |
| `unexpected` | `unexpected<X&>` | `unexpected<X>` |

A row is a struct in [`rows.hpp`](include/conformance/rows.hpp).

`free-value-or` is a row of functions, not of a wrapper: `value_or`, `reference_or`, `or_invoke` and `or_construct`, over `std::optional` and the handles, in [`free_value_or/`](free_value_or).
`typeclass` is a row of the verbs and instances of beman.transpose, with the fingertree and tree_algorithms containers, in [`typeclass/`](typeclass).
Its lazy test monad is the one the [deferred-bind](../catalogue/audit.md#deferred-bind) measurement used.

`transcode` is a row of the transcode views, in [`transcode/`](transcode).

The declarations that the beman handles lend are made by free_value_or's adapter headers, `beman_optional.hpp` and `beman_expected.hpp`, and not by the types' own headers; the tests include the adapters.
Cases that need an operation a row does not offer hold vacuously for it: `unexpected` has no conversion between its specializations and no monadic operations.

## Rules covered

| Rule | Cases |
|---|---|
| [handle-storage](../catalogue/rules.md#handle-storage) | size, the four triviality traits, `swap` |
| [assignment-meaning](../catalogue/rules.md#assignment-meaning) | rebinding from a handle, from the other state, from an lvalue owner and from a referent; assignment from an rvalue owner refused |
| [read-category](../catalogue/rules.md#read-category) | the read is an lvalue in all four categories |
| [temporary-refusal](../catalogue/rules.md#temporary-refusal) | prvalue and xvalue referents and rvalue owners refused; lvalues bind; `reference_or` refuses an rvalue owner and a temporary fallback |
| [loan-passes-on](../catalogue/rules.md#loan-passes-on) | a handle lends on in all four categories; no conversion adds a right |
| [refusal-form](../catalogue/rules.md#refusal-form) | a temporary referent names a deleted function |
| [value-result-lender](../catalogue/rules.md#value-result-lender) | refused: a temporary fallback from an rvalue; for `free-value-or`, temporary fallbacks to `value_or`, `or_invoke` and `or_construct`, and both `or_construct` overloads on an rvalue owner. Accepted: a borrowed result from `transform`, a lent handle from `and_then` or `or_else`, each from an rvalue; for `typeclass`, `bind` and `fmap` returning a handle or a view from an rvalue `optional` |
| [reference-result-wrapping](../catalogue/rules.md#reference-result-wrapping) | an lvalue owner wraps the reference, and so does an rvalue owner |
| [lending-declaration](../catalogue/rules.md#lending-declaration) | `free-value-or`: the handles declare, in every category; owners do not; `transcode`: a view lends exactly when its base does |
| [mutable-loan-sharing](../catalogue/rules.md#mutable-loan-sharing) | `transcode`: two iconv views from one adaptor, iterated in step, each give their own input |
| [element-handover](../catalogue/rules.md#element-handover) | `typeclass`: `fold_left` and `fold_right` over a `vector`, and `fold_map` over `vector`, `FingerTree`, the rope, `BinaryTree`, `FringeTree` and a rose tree, each with a state that views an element |
| [callable-warrant](../catalogue/rules.md#callable-warrant) | `typeclass`: `fmap` and `invoke` decay a returned reference, over `optional` and `vector` |
| [deferred-continuation](../catalogue/rules.md#deferred-continuation) | `typeclass`: `fmap`, `invoke` and `ap` over a monad whose `bind` runs later |
| [consumer-conduct](../catalogue/rules.md#consumer-conduct) | `free-value-or`: `value_or`, `or_invoke` and `or_construct` take nothing from a lender's referent |

Not yet covered: the typeclass verbs over other instances, and `variant`, which is not built.

## State on 23 December 2026

254 tests; GCC 16 and Clang 23 fail the same 2.
Both are `value-result-lender/fallback_temporary`, in the two `optional` rows: `optional`'s `value_or` converts a temporary fallback to a result that lends, and `optional` will not change.
Six cases that were refusals are acceptances since the ruling of 23 December 2026, and the `optional` rows hold them as the `expected` rows do.

## State on 12 December 2026

254 tests; GCC 16 and Clang 23 fail the same 26.
Every `expected` row holds, on branch `expected-reference-fixes`.

| Rule | Rows failing | Audit |
|---|---|---|
| value-result-lender | both `optional` rows, which will not change | [optional-not-to-repeat](../catalogue/audit.md#optional-not-to-repeat) |
| reference-result-wrapping, rvalue owner | both `optional` rows | [reference-result-wrapping](../catalogue/rules.md#reference-result-wrapping) |
| value-result-lender | `free-value-or`: the three fallbacks and both `or_construct` overloads | [value-handle-results](../catalogue/audit.md#value-handle-results), [or-construct-guard](../catalogue/audit.md#or-construct-guard) |
| element-handover | `typeclass`: `fold_left`, `fold_right`; `fold_map` over the rope and the three tree_algorithms trees | [copied-elements](../catalogue/audit.md#copied-elements) |
| deferred-continuation | `typeclass`: `fmap`, `invoke`, `ap` | [deferred-bind](../catalogue/audit.md#deferred-bind) |
| value-result-lender | `typeclass`: `bind` and `fmap` returning a handle, `fmap` returning a view | [value-handle-results](../catalogue/audit.md#value-handle-results) |
| mutable-loan-sharing | `transcode`: two iconv views, one buffer | [iconv-shared-buffer](../catalogue/audit.md#iconv-shared-buffer) |

The audit's other typeclass findings, `error_set_of::visit`, `Box` assignment, the finger tree adapter's combine and `lifted_monoid`'s capture, are defects without a rule of their own.
They stay in [the audit's probes](../catalogue/probes/run.sh) and go into the library's own tests with the fixes.
So does [iconv-names](../catalogue/audit.md#iconv-names), the iconv adaptor opening encoding names it kept as `const char*`, which the audit found no rule reaches.
