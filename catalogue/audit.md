# Audit

The libraries against the settled [rules](rules.md).
`typeclass` and `free_value_or` were done on 8 December 2026, and `expected`, `transcode` and `optional` on 10 December 2026.
`optional` is checked for what not to repeat, since it has shipped; the standard library's `std::optional<T&>` in libstdc++ 16 is checked beside the beman one.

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
| [expected-value-handles](#expected-value-handles) | `expected` | defect, by [value-result-lender](rules.md#value-result-lender) | yes |
| [expected-triviality](#expected-triviality) | `expected` | defect, recorded in part | yes, with no undefined behaviour |
| [iconv-names](#iconv-names) | `transcode` | defect | yes |
| [iconv-shared-buffer](#iconv-shared-buffer) | `transcode` | defect, by [mutable-loan-sharing](rules.md#mutable-loan-sharing) | yes, with no undefined behaviour |
| [optional-not-to-repeat](#optional-not-to-repeat) | `optional`, both implementations | not to repeat | yes |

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

## expected-value-handles

The lending design of `expected` holds wherever it applies.
Every refusal is a deleted overload, `const&&` included, and each is diagnosed; nothing moves from a handle; a read through a handle is an lvalue; the monadic operations hand over the element itself; assignment rebinds; and constness only narrows.

What fails is [value-result-lender](rules.md#value-result-lender), settled after the code was written, in five operations.

| Operation | Case | Result |
|---|---|---|
| `value_or` on an empty `expected<string_view, int>` with a `std::string` temporary | 3 | heap-use-after-free |
| `error_or` on `expected<int, string_view>`, and its `void` and `T&` forms | 4 | heap-use-after-free |
| rvalue `transform` returning a `string_view` into the owner | 5 | heap-use-after-free |
| rvalue `and_then` returning `expected<const S&, int>` into the owner | 6 | stack-use-after-scope |
| rvalue `transform_error` returning a `string_view` into the error | 7 | heap-use-after-free |

`std::expected` does the same.
The evidence for [reference-result-wrapping](rules.md#reference-result-wrapping), the member `transform` and `transform_error` keeping a reference into an rvalue owner, is cases 8 and 9, and it holds on the error side too.
Since the ruling of 10 December 2026 these are defects: on an rvalue owner that does not lend, both calls are to be ill-formed.

Where: `expected/include/beman/expected/expected.hpp:1866`, `:1897`, `:1953`, `:2116`, `:2220`.
Probe: `expected-cases`.

`free_value_or` vendors an older `expected`, in which case 9 is ill-formed because the error side could not hold a reference.

## expected-triviality

Every specialization whose error is a reference stops being trivially copyable, and trivially copy- and move-assignable, when the referent's own assignment is not trivial, as for `std::string&`.
The defaulted assignment is chosen by `is_trivially_copy_assignable_v<E>`, which asks about assigning through the reference, where the assignment only rebinds a pointer.
`expected<S&, int>`, `unexpected<S&>` and `std::optional<S&>` are trivial.

`expected_reference_rules.test.cpp` records the case of `const int&` as pending, with the mechanism; the cases of class referents are not recorded.
It costs triviality and nothing else.

Where: `expected.hpp:615`, `:658`, `:2533`, `:4043`.
Probe: `expected-triviality`.

## iconv-names

The iconv adaptor keeps the encoding names as `const char*` and calls `iconv_open` only at `begin()`.
A name from a temporary, `name().c_str()`, has gone by then: a use-after-free, and without a sanitizer a view that silently yields nothing.
No rule here reaches it; it is the C string hazard, made worse by opening late.
Opening when the adaptor is built, or keeping the names, removes it.

Where: `transcode/include/beman/transcode/iconv_real.hpp:33`, `:44`.
Probe: `iconv-name`.

Ruling, 16 December 2026, by the author: the adaptor and the view copy each name into a fixed array when they are made, with no allocation.
A name longer than the array holds is not opened, and the view behaves as if `iconv_open` had failed.
The question put was whether to copy into fixed arrays, keep `std::string`s, or keep `const char*` and document the lifetime.

Agent's reading, not confirmed: this applies [callable-warrant](rules.md#callable-warrant)'s second rule to the library's own interface: a pointer it is lent is good for the call, and the library may not keep it past.
The pointer ruling in [value-result-lender](rules.md#value-result-lender) concerns what a function returns, and does not reach this.

## iconv-shared-buffer

Two views made from one named iconv adaptor share the caller's buffer, and each writes it as if it were the only writer, so the second view's output is wrong.
The buffer is a mutable loan, and [mutable-loan-sharing](rules.md#mutable-loan-sharing) says a consumer may not assume it is exclusive.
The header documentation says the buffer's contents are unspecified between two increments of one view, and nothing about two views.
Correction, 16 December 2026: the paper's wording does say it, in `transcode/papers/wording/transcode.iconv.md`: "Two ranges adapted with the same buffer must not be iterated at the same time."
So the case broke a stated condition that nothing checks, and its failure is wrong output with no diagnostic.

Ruling, 16 December 2026, by the author: each iterator owns its output buffer, sized by a template parameter; see [mutable-loan-sharing](rules.md#mutable-loan-sharing).

Where: `transcode/include/beman/transcode/iconv_transcode_view.hpp:102`, `:116`.
Probe: `iconv-shared-buffer`.
The probe is written against the interface before the ruling, which took the buffer away; it no longer compiles, and since 27 December 2026 `run.sh` does not run it.

The rest of `transcode` holds: its views are borrowed exactly when their base is, an rvalue base goes through `views::all`, and no eager function returns anything into its source.
`null_term_view` could declare itself borrowed and does not, which is the safe direction.

## optional-not-to-repeat

`optional<T&>` keeps the rules wherever its own constructors and accessors are concerned, in both implementations.
What it gets wrong, in one implementation or in the wording:

| What | beman | libstdc++ 16 | The wording | Probe |
|---|---|---|---|---|
| `value_or` turns a temporary fallback into a view | dangles | dangles | requires it | `optional-value-or-view` |
| rvalue `transform` and `and_then` keep a reference or handle into the owner | dangle | dangle | requires it | `optional-transform-owner` |
| a converting constructor whose conversion throws | `noexcept(noexcept(...))`, always true: terminates | an internal helper is `noexcept`: terminates | correct | `optional-static`, `optional-noexcept-throw`, [filed][opt-123] |
| `optional(U&&)` tests `U` and converts from an lvalue | binds into the temporary | correct | correct | `optional-lvalue-conversion`, [filed][opt-124] |
| the fallback for the trait, without the standard one | refuses two safe bindings; at C++20 on Clang lets one dangle | n-a | names the standard trait | `optional-polyfill-run`, [filed][opt-125] |
| the `const optional<U>&&` constructor asks the trait of `U`, not `const U` | correct | ambiguous, where the deleted constructor should be named | correct | `optional-const-rvalue` |
| an xvalue argument is refused, `U` being deduced as a non-reference | refused | refused | requires it | `optional-static` |

The last row is right by [temporary-refusal](rules.md#temporary-refusal), and listed so that `expected` and a `variant` over references do it on purpose.

Candidate library issues, in plain terms.
On 11 December 2026 they were filed in the author's fork, before anything goes upstream: [the first][opt-126], [the second][opt-127] and [the third][opt-128].

1. *`transform` and `and_then` on an rvalue `optional` can return a reference into the expiring object.*
   Since `optional<T&>` became valid, `std::move(o).transform(f)`, with `f` returning a reference to a member of its argument, yields an `optional<U&>` into `o`'s value, which dies at the end of the full-expression; `and_then` returning `optional<U&>` does the same.
   `optional<T&>`'s own constructors refuse that binding from an rvalue `optional<T>`.
2. *`value_or` can return a view of a temporary fallback.*
   With `T` a view type such as `string_view`, `value_or(std::string(...))` returns a view of a string destroyed at the end of the full-expression; the primary template has the same shape.
   What test to use is a design question.
3. *Editorial: `optional<T&>::transform`'s return type is spelled two ways*, in the synopsis without `remove_cv_t` and in the detailed specification with it.

The probes of the first three rows and of both candidate dangles were run again on 11 December 2026 against `bemanproject/optional` at `3331321`, whose header is the fork's, on GCC 16.2.1 and Clang 23.1.7, and reproduced.

[opt-123]: https://github.com/steve-downey/optional/issues/123
[opt-124]: https://github.com/steve-downey/optional/issues/124
[opt-125]: https://github.com/steve-downey/optional/issues/125
[opt-126]: https://github.com/steve-downey/optional/issues/126
[opt-127]: https://github.com/steve-downey/optional/issues/127
[opt-128]: https://github.com/steve-downey/optional/issues/128

## Cleared

- `finger_tree_traversable`'s element pointers do not outlast the call, with a deferred context too.
- `std::move(*left)` in `tree_typeclasses.hpp` moves an owned tree, whatever the payload.
- `forward_at` is used only on `std::array`, which owns its elements.
- `FingerTreeIterator` keeps its tree alive and claims no borrowed range.
- `front` and `back` on an rvalue tree are the hazard `vector` has.

## Not covered

MSVC, libc++, and the modules.
`expected`'s comparisons and its hardened mode; `expected<T&, E&>`'s `value_or` and `error_or`, which share code with the cases run.
`optional`'s comparisons, `hash` and `format`.
`transcode`'s codec tables, and two detail adaptors, `single_byte_decode` and `single_byte_encode`, which do not compile for an lvalue vector and are used nowhere.
The `std::execution` adapter under `examples/`.
`beman::optional` and `beman::expected` as typeclass contexts, since no instance is registered for them.
Polymorphic allocator lifetimes, which [resource-holding](rules.md#resource-holding) raises as an open entry.
The correctness of the trees' algorithms.
