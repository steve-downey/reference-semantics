# Audit

The libraries against the settled [rules](rules.md).
`typeclass` and `free_value_or` are done, 8 December 2026.
`expected`, `transcode` and `optional` are not started.

The unsafe findings were run on GCC 16 and Clang 23 under AddressSanitizer and UndefinedBehaviorSanitizer, and both compilers fail every one.
[probes/run.sh](probes/run.sh) runs them again.
Nothing in a library has been changed.

## Result

No operation moves from the referent of a wrapper that truly lends.
The plain typeclass verbs decay a reference result, as [callable-warrant](rules.md#callable-warrant) requires.
No named reference form exists yet, except `reference_or`, which refused every dangling call it was given.

What fails is of two kinds: defects, which need only fixing, and cases the rules do not reach, which need a ruling.

| Finding | Where | Kind | Reached by ordinary use |
|---|---|---|---|
| [or-construct-guard](#or-construct-guard) | `free_value_or` | defect | yes |
| [error-set-visit](#error-set-visit) | `typeclass` | defect | yes |
| [box-assignment](#box-assignment) | `typeclass` | defect | yes |
| [combine-aliasing](#combine-aliasing) | `typeclass` | defect | yes |
| [lifted-monoid-capture](#lifted-monoid-capture) | `typeclass` | defect | with a deferred context |
| [value-handle-results](#value-handle-results) | both | defect, by [value-result-lender](rules.md#value-result-lender) | yes |
| [copied-elements](#copied-elements) | `typeclass` | defect, by [element-handover](rules.md#element-handover) | yes |
| [deferred-bind](#deferred-bind) | `typeclass` | defect, by [deferred-continuation](rules.md#deferred-continuation) | in a user's monad |
| [narrow-cases](#narrow-cases) | `typeclass` | defects | seldom |
| [safe-but-wrong](#safe-but-wrong) | `typeclass` | defects | yes, with no undefined behaviour |

## Matrix: free_value_or

| Function | Read whole, no steal | Guards the nullable | Guards the fallback |
|---|---|---|---|
| `reference_or` | holds | holds | holds |
| `value_or` | holds | holds, but for a read that is a view of the wrapper | fails |
| `or_invoke` | holds | as `value_or`, by reading | fails |
| `or_construct` | holds | **fails** | fails |

The "guards" columns of the last three are [value-result-lender](rules.md#value-result-lender), which is open; "fails" there means that it dangles.

## Matrix: typeclass

*Handover* is [read-category](rules.md#read-category), [owner-conversion](rules.md#owner-conversion) and [consumer-conduct](rules.md#consumer-conduct).
*Decays* and *closures* are [callable-warrant](rules.md#callable-warrant): the plain verb gives a value, and the library's own closures keep nothing past the call.
A cell marked *read* was judged from the code and not run.

| Operation | Handover | Decays | Closures | Result is good |
|---|---|---|---|---|
| `optional` `invoke` and what derives from it | fails: `const T&` for an lvalue `optional<T&>` | holds | n-a | holds |
| `optional` `fmap` | copies from an rvalue owner | holds | n-a | handle by value dangles |
| `optional` `bind`, `kleisli` | copies from an rvalue owner | n-a | `kleisli` fails on a temporary object | handle by value dangles |
| `expected` `invoke`, same error | holds | holds | holds | holds |
| `expected` `invoke`, bare and graded; `bind` | copies from an rvalue owner | read | read | read |
| accumulating `expected`, `alt`, `raise` | read | read | read | read |
| monad-derived `fmap`, `invoke`, `ap` | holds; `ap` read | read | fail if `bind` is deferred | fails with it |
| `invoke` derived from `ap` alone | fails: copies all but the last | instance's | holds | not checked |
| vector `fmap`, `traverse`, `for_each`, `transpose` | holds | holds | holds | holds |
| vector `fold_map`, `combine_all` | holds | holds | holds | holds |
| derived `fold_left`, `fold_right` | hands over a copy | holds | holds | view of an element dangles |
| `array`, `simd_lanes` | holds | holds | holds | holds |
| `zip_list` | holds | holds | holds | fails for `bool` |
| `sender` `pure`, `invoke` | holds | holds | holds | holds |
| `sender<const T&>::ready` | n-a | n-a | fails | fails |
| `eliminate` | holds | holds | holds | holds |
| `error_set_of::visit` | hands over a temporary | **fails** | n-a | **fails** |
| `recover`, `collapse` | copies from an rvalue, read | holds | holds | holds |
| `lifted_monoid::combine` | holds | holds | **fails** | **fails** |
| `FingerTree` `fmap`, `fold_map`, `traverse` | holds | holds | holds | holds |
| `FingerTreeRope` `fold_map` | hands over a copy | holds | holds | view of an element dangles |
| binary, fringe, rose `fmap`, `traverse` | holds | holds | holds | holds |
| binary, fringe, rose `fold_map` | hands over a copy | holds | holds | view of an element dangles |
| `fold_fix`, `fold_with`, `refold` | a local layer, by design | fails if a reference is named | holds | fails with it |
| finger tree adapter's `fold_map` with a combine | holds | holds | holds | **fails** |
| `simd` | read | read | read | read |

## or-construct-guard

`or_construct` lacks the guard that `value_or` and `or_invoke` have, in both overloads.
`or_construct<std::string_view>(f(), "d")`, where `f` returns `std::optional<std::string>`, is a use-after-free.
Issue 14 fixed the other two.

Probes: `or-construct`, `or-construct-list`.

## error-set-visit

`error_set_of::visit` visits `to_variant()`, a temporary copy, and returns `decltype(auto)`.
A handler that returns a reference into its argument keeps its warrant, and the result dangles on a named, lvalue set.

Where: `typeclass/include/beman/transpose/error_set.hpp:456`.
Probe: `error-set-visit`.

## box-assignment

`Box`'s two assignments delete what they hold before they read the source.
The source may be inside it, so `tree = std::move(*tree.inner.left)`, replacing a tree by its child, is a use-after-free.
If the copy throws after the delete, the destructor deletes again.

No rule here is broken; it is an owner's assignment.
Where: `typeclass/include/beman/tree_algorithms/box.hpp:42`.
Probes: `box-assign`, `box-assign-binary`, `box-assign-throw`.

## combine-aliasing

The finger tree adapter's fold does `acc.emplace(combine(*acc, next))`.
`emplace` destroys `*acc` before it reads the argument, and a combine such as `std::ranges::max` returns a reference to it.
By [callable-warrant](rules.md#callable-warrant) the fault is the library's.

Where: `typeclass/include/beman/typeclass_tree_adapters/finger_tree.hpp:535`.
Probe: `combine-alias`.

## lifted-monoid-capture

`lifted_monoid::combine` passes `invoke` a closure over `this`.
A deferred context, `sender` for one, runs it after the monoid is gone.
`fold_map` takes the monoid by value, so a fold with it fails.
The comment on `kleisli_monoid`, in the same file, says to capture a copy for this reason.

Where: `typeclass/include/beman/transpose/induced_monoid.hpp:118`.
Probe: `lifted-monoid`.

## value-handle-results

A function may return a handle by value, as `optional<const X&>` or `string_view`.
Decay does not reach it.

- `bind(find(1), name)`, where `find` returns an owner and `name` a handle into it, dangles.
  So do `kleisli` and `fmap`, and so does the Standard's own `find(1).and_then(name)`.
- `value_or`, `or_invoke` and `or_construct` on an empty `optional<string_view>`, with a `std::string` temporary as the fallback, dangle.
  `std::optional::value_or` does too.
  In `or_invoke` the temporary is made inside the call, so no use of the result's characters is good.
- `value_or` on a type whose `operator*` returns a view of itself by value dangles.

Probes: `handle-by-value`, `fallback-*`, `view-of-self`.

## copied-elements

Some folds hand the function a copy of each element, and the copy dies before the fold returns.
A fold whose state is a view of, or a pointer to, an element then dangles, though the container is a named lvalue and the function's author is right about it.
`std::ranges::fold_left` with the same function is good.

It is the derived `fold_left` and `fold_right`, which is all `vector` has, and `fold_map` on the binary, fringe and rose trees and the rope.
`fold_map` on `vector` and `FingerTree` hands over the element, and so do `fmap` and `traverse` on the same trees, so the answer varies with the operation and the type.
The tree copies are recorded in `typeclass` as accepted, for their cost; the dangling is not recorded.
By [element-handover](rules.md#element-handover), ruled 9 December 2026, each is a defect.

Where: `typeclass/include/beman/transpose/fold.hpp:503` and `:557`; the trees' `fold_map`.
Probes: `fold-element-copy`, `fold-map-copy`, `fold-map-copy-rope`.

## deferred-bind

The operations derived from `bind` capture by reference and assume that `bind` calls its function before it returns.
In a user's lazy monad `fmap`, `invoke` and `ap` each use a stack frame that is gone.
No shipped instance is lazy.
Only `invoke` documents the assumption, and nothing checks it.

Where: `typeclass/include/beman/transpose/monad.hpp:250`, `:296`, `:302`, `:401`.
Probe: `deferred-bind`.

What is captured, read from the code on 10 December 2026, and what owning it would cost, not yet measured:

| Captured | In | Kind | Cost of owning it |
|---|---|---|---|
| the function | `fmap`, `invoke`, `ap` | the caller's | a move from an rvalue; from an lvalue a copy, or a reference as `views::all` keeps |
| the monad object | all three | usually empty | nothing for an empty object |
| the second operand | `ap` | the caller's, a whole context | a move from an rvalue; from an lvalue a copy of the whole context per outer element, or a reference |
| each element bound so far | `invoke` with several operands | the outer continuation's parameter | a move or a copy per element, and the function is then handed the copy, which [element-handover](rules.md#element-handover) forbids for an lvalue operand |

The first three are what Ranges does with an adaptor's operands: an rvalue is moved in and an lvalue is referred to.
The fourth has no answer in that pattern.
A sender's `let_value` keeps the value in the operation state for as long as the work it starts, which is the shape of an answer, and costs storage in the result.

### Measured, 10 December 2026

Three changes to the derived `fmap`, `invoke` and `ap`, built in a temporary copy of `monad.hpp`, with `typeclass` itself unchanged.
[probes/deferred/run.sh](probes/deferred/run.sh) builds and runs them.

- *ranges*: the function, the monad object, `ap`'s second operand and `invoke`'s remaining operands are kept as `views::all` keeps a range: an rvalue is moved in, an lvalue is referred to.
  What the continuation is handed, and the function it hands on, are still referred to.
- *ranges, const*: the same, with closures that are not `mutable`.
- *owned*: *ranges*, and what the continuation is handed, and the function, are copied into each inner closure.

The shipped `optional` and `expected` monads supply only `pure` and `bind`, so every one of these operations on them is derived and every change reaches them.

| | as it is | ranges | ranges, const | owned |
|---|---|---|---|---|
| user's lazy monad, `fmap`, `invoke`, `ap` | use after scope or return | clean | clean | clean |
| copies, any operation on lvalues | none | none | none | `invoke` copies each element and the function; `ap` copies the function |
| moves, `invoke` of three rvalues | 3 | 7, and 1 of the function | as ranges | 10, and 3 of the function |
| moves, `fmap` or `ap` of rvalues | 1 | 1 or 2, and 1 of the function | as ranges | as ranges |
| move-only function or payload | accepted | accepted | accepted | refused |
| a function whose call is not `const`, as an rvalue | accepted | accepted | refused | accepted |
| a user's `bind` that calls its continuation as `const` | accepted | refused | accepted | refused |
| object code at `-O2`, GCC 16 | | identical | identical | `invoke` 12 times larger |
| object code at `-O2`, Clang 23 | | identical but for `invoke` of rvalues, 46 to 54 bytes | as ranges | `invoke` 2 to 6 times larger |
| 13 test files, GCC 16 | pass | pass | pass | not run |
| compile time of those files | | within noise | within noise | not run |

The counts are the same for `optional` and `expected`.
The `noexcept` specifications were not reviewed; moving an operand in can throw where referring to it could not.

What *ranges* still assumes of a lazy `bind`, read from the change and not confirmed: that the continuation, and the argument it was handed, outlive the result it returns.
The user's lazy monad in the probe meets it, since it runs the continuation's result in the same full-expression.
A sender's `let_value` keeps both for as long as the work it starts, and `views::join` keeps the inner range while it walks it; neither was run.
*owned* assumes nothing, and costs the copies, the refusals and the code size above, and it hands the function a copy, which [element-handover](rules.md#element-handover) forbids for an lvalue operand.

The `mutable` choice cannot satisfy both rows that refuse: a closure that owns the function must call it `const` or not, and the code as it is never had to choose because it referred to the function.

## narrow-cases

- `fold_fix<const T&>` compiles and returns a reference to a local.
  Probe: `named-reference-result`.
- A tree with a `const X&` payload binds a temporary.
  These types are owners, so refusing a reference payload would do.
  Probe: `reference-payload`.
- `kleisli` keeps a reference to the monad object, which dangles when the object is a temporary.
  Probe: `kleisli-object`.
- `sender<const T&>::ready` refers to a copy inside the sender.
  A demonstration type.
  Probe: `sender-reference`.
- `zip_list<bool>` returns a reference to a temporary at C++23; C++26 rejects it.
  A demonstration type, and not a matter of these rules.
  Probe: `zip-list-bool`.
- A moved-from `FingerTree` says it is not empty and crashes on `size()`.
  Not a matter of these rules.
  Probe: `moved-from-tree`.

## safe-but-wrong

- `invoke` on an lvalue `optional<T&>` hands over `const T&`.
  Ruled on 6 December 2026 and not yet built.
- `fmap`, `bind`, `join` and some `expected` forms copy from an rvalue owner where they could give, and refuse or fail hard on a move-only payload.
- A function returning a reference to a type that cannot be copied is accepted, then fails hard.
- `expected` with a move-only error fails hard.
- An instance with `ap` alone copies every operand but the last, so a write through the first is lost.
  Probe: `ap-only-invoke`.
- A `const` tree can be modified through `Box`, which owns what it holds.
  Probe: `box-const`.

All but the two with probes were reported by the reading of 8 December 2026 and have not been run a second time.

## Cleared

- `finger_tree_traversable`'s element pointers do not outlast the call, with a deferred context too.
- `std::move(*left)` in `tree_typeclasses.hpp` moves an owned tree, whatever the payload.
- `forward_at` is used only on `std::array`, which owns its elements.
- `FingerTreeIterator` keeps its tree alive and claims no borrowed range.
- `front` and `back` on an rvalue tree are the hazard `vector` has.

## Not covered

MSVC, libc++, and the modules.
The `std::execution` adapter under `examples/`.
`beman::optional` and `beman::expected` as typeclass contexts, since no instance is registered for them.
Polymorphic allocator lifetimes.
The correctness of the trees' algorithms.
