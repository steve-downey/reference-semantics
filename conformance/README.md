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

There are three kinds.

- **Static.** A property decided at compile time and reported at run time: a refusal by a deleted overload or a constraint, the category of every read, triviality.
  A failing static check fails its own test and leaves the rest to run.
- **Runtime.** Behaviour, under AddressSanitizer and UndefinedBehaviorSanitizer: rebinding, `swap`, wrapping a reference result.
  Each case runs in its own process, so a sanitizer abort fails one test.
- **Refusal.** A call a rule says is ill-formed, compiled on its own.
  It holds when it does not compile.
  Each has a control, `<case>-control`, the same call from an lvalue, which must compile; a refusal whose control also fails shows a broken test, not a rule held.
  Where the rule names the refusal form, the diagnostic must match too: `refusal-form` requires the word "deleted".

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
Cases that need an operation a row does not offer hold vacuously for it: `unexpected` has no conversion between its specializations and no monadic operations.

## Rules covered

| Rule | Cases |
|---|---|
| [handle-storage](../catalogue/rules.md#handle-storage) | size, the four triviality traits, `swap` |
| [assignment-meaning](../catalogue/rules.md#assignment-meaning) | rebinding from a handle, from the other state, from an lvalue owner and from a referent; assignment from an rvalue owner refused |
| [read-category](../catalogue/rules.md#read-category) | the read is an lvalue in all four categories |
| [temporary-refusal](../catalogue/rules.md#temporary-refusal) | prvalue and xvalue referents and rvalue owners refused; lvalues bind |
| [loan-passes-on](../catalogue/rules.md#loan-passes-on) | a handle lends on in all four categories; no conversion adds a right |
| [refusal-form](../catalogue/rules.md#refusal-form) | a temporary referent names a deleted function |
| [value-result-lender](../catalogue/rules.md#value-result-lender) | a temporary fallback, a borrowed result from `transform`, a lent handle from `and_then` or `or_else`, each from an rvalue |
| [reference-result-wrapping](../catalogue/rules.md#reference-result-wrapping) | an lvalue owner wraps the reference; an rvalue owner refuses it |

Not yet covered: `free_value_or`, the typeclass instances and verbs, the transcode views, and `variant`, which is not built.

## State on 12 December 2026

207 tests; GCC 16 and Clang 23 fail the same 32.

| Rule | Rows failing | Audit |
|---|---|---|
| handle-storage, triviality | `expected-error`, `expected-void-error`, `expected-both` | [expected-triviality](../catalogue/audit.md#expected-triviality) |
| value-result-lender | every row with the operation | [expected-value-handles](../catalogue/audit.md#expected-value-handles), [optional-not-to-repeat](../catalogue/audit.md#optional-not-to-repeat) |
| reference-result-wrapping, rvalue owner | every row with the operation | [reference-result-wrapping](../catalogue/rules.md#reference-result-wrapping) |
