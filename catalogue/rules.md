# Rules

How to read an entry, and what the short names of the sources mean, is in [README.md](README.md).

## alternative-kinds

**Question.** What kinds of thing can a wrapper hold on one side?

**Status.** SETTLED.

**Rule.** A wrapper is a sum of alternatives.
An alternative is *owned*, an object type `X` the wrapper holds; or *lent*, written `X&` and held as a pointer to an `X` something else owns; or *unit*.
A wrapper is a handle on a side whose alternative is lent and an owner on a side whose alternative is owned, and `expected<T&, E>` is both.
Every rule below is asked one alternative at a time.
An alternative written `X&&` is not a kind: see [giving-wrapper](#giving-wrapper).

**Standing.** chosen.

**Sources.** The model document, [The sum reading][md-sum].
The rules document, [Vocabulary][rd-vocab].

**Sources differ.** The rules document says the reading of `unexpected<G>` as an injection's argument and not an alternative is "proposed and not yet confirmed".
Its own plan records the decision as confirmed on 3 December 2026, so that sentence is stale.

**Check.** Write the type as a sum and name each alternative's kind.
A type that is a product, such as `tuple<T&...>`, is outside the catalogue for [assignment-meaning](#assignment-meaning).

## owning-definition

**Question.** What does it mean for an object to own another?

**Status.** SETTLED, 4 December 2026, by the author.

**Rule.** What an object owns is what its destructor destroys.
It is said of objects.
A type owns what its destructor always destroys.
Owning passes through an owned owner and stops at a handle.
It is not a function of a type's members: a handle and the `unique_ptr` shape have the same member and the same read and differ in the destructor alone.

**Standing.** proved, on particular runs: `handle_does_not_own`, `owns_through_pointer`, `same_members_different_owning`, `ownership_transitive`, `loan_cuts_ownership`, `give_keeps_owner` in [`Owning.lean`][lean-owning].
"Always destroys" is a statement over every run and no theorem makes it.
And a destructor models owning in correct code: reading owning back from code assumes the code is correct.

**Sources.** The model document, [What owns][md-owns].
The Lean model, [owning-definition][od-owning].

**Check.** For each alternative, what the type's destructor does to the object the alternative reaches.
An alternative whose object the destructor sometimes destroys is the case of [shared-owner-lending](#shared-owner-lending).

## handle-storage

**Question.** What does a lent alternative hold?

**Status.** SETTLED.

**Rule.** A pointer, possibly absent.
Nothing constructs an `X` through the wrapper.
Copy, move and `swap` act on the pointer.

**Standing.** chosen.
The Lean model takes the same shape as its primitive, a class with a pointer member and an authored read ([pointer-members][od-pointer]).
It follows from rebinding: a reference member cannot be reseated ([assignment-meaning](#assignment-meaning)).

**Sources.** The rules document, [R1][rd-r1].
The pattern document, [rule 1][pd-solution].
The typeclass plan, [The model][tp-model], "Storage".

**Check.** The size and triviality of the specialization, and that `swap` exchanges pointers and leaves both referents alone.
In `expected`, [R1][rd-r1] is recorded as holding, and the probe has a pending case: `expected<int, const int&>` is not trivially copy-assignable (`expected/tests/beman/expected/expected_reference_rules.test.cpp`, the case tagged `[R1][pending]`).

## assignment-meaning

**Question.** Does assignment change what the wrapper refers to, or the thing referred to?

**Status.** SETTLED for a sum.
The derived part is unchecked for `expected`.

**Rule.** Assignment rebinds, in every state, and never assigns through.
This is a rule of sums.
A product of references assigns through, and is right to.
Assignment from another wrapper type is conversion followed by copy or move assignment of the wrapper, so it is subject to [temporary-refusal](#temporary-refusal) and needs no rule of its own.

**Standing.** chosen, following P1683 and P2988.
The second sentence is derived.

**Sources.** The rules document, [R1][rd-r1] and [What is derived][rd-derived].
The pattern document, [rule 3][pd-solution].
The model document, [Sums and products][md-sums] and its open point "Assignment".

**Check.** Every assignment operator the type declares, against "conversion, then assignment".
The model document records that this has not been done for `expected`.
In particular that `h = std::move(owner)` selects the deleted constructor and no `operator=(U&&)`.

## read-category

**Question.** What does a read of a lent alternative yield from each qualification of the wrapper?

**Status.** SETTLED.

**Rule.** `X&`, from `W&`, `const W&`, `W&&` and `const W&&` alike.
`const` on the handle is `X* const`.
An rvalue handle does not make the referent an rvalue.
Deep `const` is spelled in the argument, `const X&`.
An owned alternative yields `X&`, `const X&`, `X&&`, `const X&&`.

**Standing.** proved for the model's handle: `handle_read_ignores_qualification`, `handle_keeps_the_warrant` in [`Warrant.lean`][lean-warrant].
For a literal reference member the language supplies the same answer, proved for every type: `named_rvalue_reads_lvalue` in [`Reference.lean`][lean-reference].
This is the third fact of [lender-warrant](#lender-warrant), and the one of the three that can be observed.

**Sources.** The rules document, [R2][rd-r2].
The model document, the accessor table in [One mechanism][md-accessor].
The pattern document, [rule 4][pd-solution].

**Check.** `decltype` of every accessor on all four qualifications, for every alternative: `*w`, `->`, `value()`, `error()`, and whatever a monadic operation passes its callable.

## operation-table

**Question.** Between a source alternative and a target alternative, which of copy, move and bind happens?

**Status.** SETTLED.

**Rule.**

| Source alternative | Target owned | Target lent |
|---|---|---|
| owned, wrapper an lvalue | Own, a copy | Lend |
| owned, wrapper an rvalue | Give, a move | refused |
| lent, wrapper in any category | Own, a copy, never a move | Lend, the loan passed on |

One mechanism produces it: forward the source wrapper and ask its ref-qualified accessor.
A target owned alternative is direct-non-list-initialized from what the accessor yields.
A target lent alternative binds to it, unless [temporary-refusal](#temporary-refusal) refuses.
A conversion between two wrapper types applies the table once per side, and the two cells need not be the same operation.

**Standing.** chosen.

**Sources.** The model document, [Three operations][md-three] and [One mechanism][md-accessor].
The rules document, [R4][rd-r4] and [R5][rd-r5].

**Check.** The matrix of every target against every source in each of the four value categories, a cell at a time.
`expected/tests/beman/expected/expected_borrow.test.cpp` is that matrix for `expected`.

## owner-conversion

**Question.** What does converting a handle to an owner do to the referent?

**Status.** SETTLED.

**Rule.** It copies, even from an rvalue handle.
Only an owner gives.
The idiom that guarantees it is move the wrapper, then access: `*std::move(r)`, `std::move(r).error()`.
Access then move, `std::move(*r)`, skips the one place that knows whether the alternative is owned.

**Standing.** derived, from [read-category](#read-category) and [operation-table](#operation-table).
Listed because it is the `boost::optional<T&>` defect, and because the same shape was found and fixed in `expected` and in ten places in `typeclass`.

**Sources differ.** The pattern document says the Boost defect was in assignment.
The model document reports what was run: construction moves from the referent, in Boost 1.64 to 1.90.

**Sources.** The rules document, [R5][rd-r5].
The pattern document, [Problem][pd-problem] and [rule 6][pd-solution].
The model document, [Appendix: the stolen referent][md-appendix].
The typeclass plan, stage [shallow-move][tp-shallow].

**Check.** Search every implementation for `std::move(*` and `std::move(` applied to the result of an accessor.
`typeclass/include` still has `forward_at` doing `std::move(container[i])` and `std::move(*left)` in `tree_typeclasses.hpp`, sound today because no view or reference slot is registered.

## temporary-refusal

**Question.** When is a binding to a lent alternative refused, and what does the refusal guarantee?

**Status.** SETTLED as a rule.
Its statement in three documents claims more than is proved.

**Rule.** An owner that is an rvalue can give and cannot lend.
A binding whose source would be a temporary is refused, decided on types with `reference_constructs_from_temporary_v<Target, tested>`.
For a source wrapper, `tested` is the source alternative's template argument `A`, qualified as the wrapper is with an rvalue written as a prvalue: `A&`, `const A&`, `A`, `const A`.
It is not the type the accessor yields.
For an rvalue owner that is `X&&`, an xvalue, and binding to an xvalue materializes nothing, so the trait is false there and nothing would be refused.

The refusal is a proxy and not a guarantee.
It accepts four lends that dangle: the owner's block ends before the handle's; the owner changes alternative while lent; a `const&` parameter binds a temporary and a handle made from the parameter is returned; a handle returned by value into storage that is gone.
It refuses two that are safe: the loan to a parameter from a temporary used within the call ([parameter-loan](#parameter-loan)), and the lent unit ([lent-unit](#lent-unit)).
It cannot see a class whose conversion returns a reference into itself.
No rule on the target, the source wrapper, the template argument and the value category can be right about both an rvalue owner whose handle outlives it and a loan to a parameter, since the four are the same in both.

**Standing.** chosen, with proved limits: `refusal_on_argument_not_on_accessor`, `proxy_not_sound`, `proxy_not_complete`, `same_types_different_term`, `trait_cannot_tell_handle_from_self` in [`Proxy.lean`][lean-proxy].
`trait_matches_machine` in [`Temporaries.lean`][lean-temporaries] shows the trait true exactly when the binding makes a temporary, on the scalar pairings, and GCC and Clang agree on the 218 emitted cases.

**Sources.** The model document, [One mechanism][md-accessor] and [What the Lean model says of it][md-lean].
The rules document, [R3][rd-r3].
The pattern document, [rule 2][pd-solution].
The Lean model, [lending-proxy][od-proxy].

**Sources differ.** The rules document titles R3 "No referent is a temporary" and reports it as holding.
What holds is that the test is applied; the model document's Lean section shows the title's claim false.
D4280 says "Dangling constructors are deleted" without the limits.
The pattern document states the rule as deleted overloads and does not name the trait or which type it is asked of.

**Check.** For each binding constructor and each value category, which type the trait is asked of.
`optional<T&>` asks it of the template argument, and `expected` does the same.
`free_value_or`'s `reference_or` has two tests; the second is on `deref_t<T>`, the accessor's result, which is the form `refusal_on_argument_not_on_accessor` shows refusing nothing for an rvalue owner.
Its `borrowed_nullable` requirement covers that case: `reference_or` on an rvalue `std::optional<int>` is ill-formed there, compiled on GCC 15 and 16 and Clang 20 to 24 (kept as [`reference_or_rvalue_owner`][hz]).
So the second test is redundant for an owner and is not a hole; it is left to catch an `operator*` that returns by value.
Every paper's sentence about dangling, against "a proxy that errs both ways".

**Not to repeat.** `optional<T&>` falls back to a polyfill for the trait whose own comment calls it not exhaustive, and one constructor tests the forwarded type and then converts from an lvalue.
Both were run on 10 December 2026: the polyfill refuses two safe bindings and, at C++20 on Clang, lets one dangle; the constructor binds into the temporary when the conversion's lvalue and rvalue forms differ ([audit](audit.md#optional-not-to-repeat)).
Both are the beman implementation's; libstdc++ 16 and the working draft are correct.

**Log.**
2026-12-22 — The author, on how far a refusal can be argued for in the Standard, after the reception recorded in [reference-result-wrapping](#reference-result-wrapping).
In the author's words: "we are playing sorites.
Always unsafe is easy.
Usually unsafe also easy, especially with an alternate spelling on hand.
Sometimes unsafe starts to get hard.
Occasionally unsafe, where the code is 'obviously' wrong is a hard sell.
We don't 'trust the programmer', but C++ is not a Safe Language."
This is a statement about what can be proposed, not a ruling on any entry.
**Agent's reading, unconfirmed.** It gives two measures for a refusal: how often the refused use is unsafe, and whether a safe spelling is on hand.
Nothing in the catalogue measures the first; its examples are constructed, not counted from code in use.
With that caveat, the cases the review has met, placed on the author's scale by the agent:

| Case | Unsafe when | Safe spelling on hand | Who has to know | On the scale |
|---|---|---|---|---|
| A temporary passed to a function as `optional<const T&>` ([parameter-loan](#parameter-loan)) | the receiver stores it beyond the call | name the temporary first | the receiver, an open-ended set, shown nothing | refused, in `optional` as shipped; the reason given was who has to know |
| A reference to an owned `string_view` from an rvalue `expected` ([owned-lender-reference](#owned-lender-reference)) | whenever the result is kept | return the view by value | the caller who keeps the result, and the author of the callable when it is not written in place | usually; easy |
| `value_or` with a temporary fallback into a view ([value-result-lender](#value-result-lender)) | whenever the result is kept | name the fallback | the caller, who wrote the whole expression | usually; easy |
| `lookup()` on an rvalue map ([`lookup-lifetime-examples.md`](lookup-lifetime-examples.md#what-a-refusal-would-prohibit)) | the result outlives the expression or the loop | name the map | the caller, who wrote the whole expression; in a template, whoever instantiates it | sometimes, with a spelling |
| `transform` returning a reference, on an rvalue owner ([reference-result-wrapping](#reference-result-wrapping)) | the reference is into the argument and is kept | return by value, or name the owner | the caller who keeps the result, and the author of the callable when it is not written in place | sometimes; where LWG pushed back |
| `or_else` on `expected<T&, E>` pointing the value into the owned error ([fixed-result-side](#fixed-result-side)) | the same | none: the operation fixes the result type | the caller who keeps the result, and the author of the callable when it is not written in place | sometimes, with no spelling |
| `and_then` or `or_else` returning an `expected` of a view ([wrapped-lender-result](#wrapped-lender-result)) | the view is into the argument and is kept | return an owning type | the caller who keeps the result, and the author of the callable when it is not written in place | occasionally |
| A pointer result ([value-result-lender](#value-result-lender)) | rarely | not needed | the caller who keeps the result, and the author of the callable when it is not written in place | the author's line already: left to convention |

Each "unsafe when" but the pointer row's has a probe that was run; "rarely" there, and the whole of the last two columns, are judgements.
The first row and the "who has to know" column were added after the author's account of 22 December in the log of [parameter-loan](#parameter-loan).
Read down that column, the cases the review refuses differ from the one `optional` refuses: the party who has to know is usually at the call site, not an open-ended set of receivers.
The exception is the callable, which is a receiver in the same sense; see the log of [callable-warrant](#callable-warrant).
2026-12-22 — The author, on where a refusal can be made at all.
In the author's words: "Value category, infamously, is not lifetime.
So the value category of an expression, in this case the return value of a function, can't tell what we need to know to make the judgement.
Construction is a place that we can, refusing construction or conversion from a temporary that we are going to make a reference to.
These are also the cases where an alternate spelling is usually available.
What is missing, possibly, is knowing if a reference's lifetime is being extended, increasing the safety inside a range for.
Or for a const& in a scope."
Not a ruling on any entry.
**Agent's reading, unconfirmed.** It sorts the refusals the catalogue holds into two kinds.
Made at a construction or conversion from a temporary: this entry's, which covers the converting constructors from an rvalue owner, [parameter-loan](#parameter-loan)'s, and the fallback half of [value-result-lender](#value-result-lender), where `value_or` converts a temporary fallback to a view.
Made from the value category of the owner together with the type a callable returns: [reference-result-wrapping](#reference-result-wrapping), the monadic half of [value-result-lender](#value-result-lender), and the four entries opened on 22 December.
The second kind is the one LWG objected to, and by this statement it is the one the type system cannot judge.
**What was run on the missing fact**, with `std::optional`, GCC 16 and Clang 23, in the probe `optional-transform-kept-safe`:

| Use of `make().transform(f)`, `f` returning a reference into its argument | Result | What extends |
|---|---|---|
| As a range-`for` initializer | clean | every temporary in the initializer, for the loop, since C++23 |
| Bound to `const auto&` | stack-use-after-scope | only the `optional` the reference binds; the owner it refers into is gone |
| `const auto& o = make();` and then `o.transform(f)` | clean | the owner, for the scope |
| `const std::string& s = make().value();` | stack-use-after-scope | nothing: the reference binds through a function that returns a reference |

So the two extensions the author names are not alike: the range-`for` makes the monadic call safe, and a `const&` in a scope does so only when it binds the owner itself, which is the "name the owner" spelling without a copy.
Neither is visible to the operation; whether a temporary's life is extended is a fact of the place it is used, known to the compiler and to no type.
The compilers know a little of it already: GCC warns on the second and fourth rows and Clang on the fourth, and neither warns when the result is kept in an `auto` variable or tested in an `if`, which dangle the same way.

2026-12-23 — Four rows of the scale table above were ruled on: the reference to an owned `string_view`, `transform` returning a reference on an rvalue owner, `or_else` pointing the value into the owned error, and `and_then` or `or_else` returning an `expected` of a view.
Each is accepted, with the callable's obligation stated; see [reference-result-wrapping](#reference-result-wrapping).
The refusals that stand are the ones the author's statement of 22 December places at a construction or conversion.

## refusal-form

**Question.** How is a refusal written: as a deleted overload, or as a candidate that is not there?

**Status.** SETTLED, for `optional` and `expected` and, on 12 December 2026, for `variant`.

**Rule.** A deleted overload, so that a worse candidate cannot win and the refusal is diagnosed.
One overload per value category of the source, each with a deleted twin.
The `const W&&` overload cannot be left out: without it a `const` rvalue owner binds to the `const W&` constructor and lends from an object about to go.

**Standing.** chosen, as `optional<T&>` and `std::tuple` write it.

**For `variant`.** Injection selects an alternative by overload resolution over the imaginary set `FUN`.
For each lent alternative `const X&`, `FUN` gains a deleted twin taking `X&&`, so that a temporary which would select the lent alternative selects the twin, and the call is ill-formed with a diagnostic naming it.
Where an owned `X` sits beside a lent `const X&`, a temporary `X` is ambiguous with or without the twin, and the caller names the alternative with `in_place_type` or `in_place_index`.
A lend between `variant` types takes no part in this: it is by position ([variant-lending](#variant-lending)).

**Decided by.** Steve Downey, 12 December 2026, choosing the deleted twin over leaving the lent candidate out of `FUN` for an rvalue.

**Why, as the agent put it and the author chose.** The twin refuses as `optional` and `expected` refuse, and [value-result-lender](#value-result-lender) settled that a refused call is ill-formed with a diagnostic.
Leaving the candidate out selects another alternative silently, and that one can dangle too.

**Run, 12 December 2026.** `FUN` emulated for two alternatives, a lent `const X&` beside an owned one, on GCC 16 and Clang 23, which agree ([twin](probes/variant-fun-twin.cpp), [selection](probes/variant-fun-select.cpp)):

| From | Lent candidate kept | Left out of `FUN` | Deleted twin |
|---|---|---|---|
| `int` prvalue, `<const int&, long>` | selects `const int&`, dangles | selects `long` silently | ill-formed, names the deleted function |
| `string` prvalue, `<const string&, string_view>` | selects `const string&`, dangles | selects `string_view`, dangles | ill-formed, names the deleted function |
| `int` prvalue, `<const int&, int>` | ambiguous | — | ambiguous |
| `int` lvalue, `<const int&, double>` | selects `const int&`, safe | — | selects `const int&`, safe |

The emulation leaves out the Standard's narrowing exclusion, under which `int` to `double` is no candidate; `int` to `long` is.

**Sources.** The rules document, [R3][rd-r3] and [R4][rd-r4].
The model document, [What the language can say][md-language].
The pattern document, [rule 2][pd-solution].

**Sources differ.** The model document's [`variant`][md-variant] section says R3's deleted twin has to be added to `FUN`.
`steve-downey/expected` pull request 31, not in this snapshot, shows by probe that a deleted twin in `FUN` makes the call ambiguous, and that the candidate has to leave `FUN` instead.
The run above finds the ambiguity only where an owned `X` sits beside a lent `const X&`, and there the call is ambiguous without the twin too; elsewhere the twin refuses and leaving the candidate out falls back silently.
The pull request has not been read here, so it may show a case the run does not.

**Check.** That each of the four categories has both overloads, and that a refused call names the deleted function in its diagnostic.

## loan-passes-on

**Question.** May a handle lend what it was lent?

**Status.** SETTLED.

**Rule.** Yes, in any value category of the handle.
What is lent on is the owner's `X`, not anything of the handle's, and the term is still the owner's.
A handle passes on what it was granted and no more: constness narrows and never widens, so a wrapper over `const X&` converts from one over `X&` and never to it.

**Standing.** chosen.
`lent_source_tested_as_lvalue` in [`Proxy.lean`][lean-proxy] shows the refusal test never refuses a lent source.
The plan's target theorem `loan_passes_on` is not in the model under that name; whether another theorem states it is to be checked.

**Sources.** The model document, [Three operations][md-three] and [A lender passes on only what it was granted][md-grant].
The rules document, [R4][rd-r4].
The pattern document, [Forces][pd-forces].

**Check.** Conversion from a handle in all four categories, and that no conversion adds a right: `W<const X&>` to `W<X&>` is ill-formed.

## lender-warrant

**Question.** What does the author of a lending type certify?

**Status.** SETTLED.

**Rule.** Three facts, for every value of the type.
They are true or false of one alternative at a time; what a consumer can ask is the type's one declaration, by [lending-declaration](#lending-declaration).

1. The referent's lifetime is not the wrapper's.
   Destroying the wrapper, moving from it or assigning to it invalidates no reference already read from it.
2. A copy is as good as the original.
   A reference read from a copy is the one the original would have yielded.
3. An rvalue reads as an lvalue.

The author does not certify that the referent is alive, that the loan is exclusive, or that the referent is `const`.
A consumer gains one permission, that a reference read from an rvalue wrapper may outlive the call, and loses one, to move from it.
To warrant is to certify a fact, not to promise an outcome: if the fact is false, what breaks is the fault of whoever certified it.

**Standing.** warranted, for the first fact.
It cannot be observed: `owner_breaks_the_first_fact` and `false_warrant_is_the_fault` in [`Warrant.lean`][lean-warrant] show the same consumer, operation for operation, defined with a handle and reading released storage with the `unique_ptr` shape.
It is the one obligation the Lean model records for lending, the [`lending-warrant`][od-obligations] row.
For the model's own handle it is a theorem over every run of a grammar, `handle_outlives_every_run` in [`EveryRun.lean`][lean-everyrun]; the grammar leaves out `delete`, `memcpy`, writes through pointers, handles onto other objects, calls and references.
The second and third facts need no declaration, since a run and the read's type decide them.

**Sources.** The model document, [What a lender warrants][md-warrant].
The pattern document, [Forces][pd-forces].
The Lean model, phase 17.

**Sources differ.** `free_value_or`'s comment on `enable_borrowed_nullable` promises that a reference outlives the wrapper's destruction, and says the promise does not cover reset, assignment or move-from.
That is narrower than the first fact.

**Check.** For each type that declares it lends, by argument or by trait: the first fact argued from the destructor, the move operations and every assignment; the second from the copy; the third from [read-category](#read-category).
A type whose destructor reaches the referent in some state fails it: see [shared-owner-lending](#shared-owner-lending).

## lending-declaration

**Question.** What is the unit of a lending declaration: a type, or one read of a type?
And so: where is it written, and what may a generic consumer conclude from it?

**Status.** SETTLED, 7 December 2026.

**Decided by.** The author, 7 December 2026, in this review.

**Rule.**

1. A declaration is made by a type, for its principal read, or not at all.
   There is no second.
   The special numbers are zero and one.
2. A declaration must be true in every state of the type.
   For a read that can yield any of several alternatives, as `visit` does over a `variant`, that means every alternative it can yield is lent.
   So the numbers are zero, one and all, and "all" is one declaration whose truth is a conjunction, not several declarations.
3. A reference template argument is not a declaration.
   It is what the type's own constructors test, in [temporary-refusal](#temporary-refusal).
4. Another side is reached by an adapter that makes it principal, and the adapter is a type with its own declaration.
5. A read no declaration speaks for lets no reference out of an rvalue, at the cost of a copy.
   That is [lending-default](#lending-default).

The three facts of [lender-warrant](#lender-warrant) stay true or false one alternative at a time, and that is how a type's author reasons about them.
What is per type is the declaration: the thing a consumer can ask.

**Why.**
The test for a question of this kind is what `variant` would do, and in general it can do nothing: which alternative is held is a fact of the state.
`variant<A&, B>` cannot make the claim truly, for the reason `shared_ptr` cannot ([shared-owner-lending](#shared-owner-lending)).
A rule that worked for two sides would be a rule for N, and N is what `variant` cannot have.

The theory the consumers are built on has one value of interest.
Functor and Monad are over one parameter, and reaching another takes a different class or a wrapper that moves the focus.
Applying them to a type that holds several values needs an adapter, lens-like, to shift the focus from the first.

The two rules were always written by different people.
The Lean model's [lending-proxy][od-proxy] says so: the refusal test by the author of a wrapper, about construction; the declaration by the author of a type, for its consumers.
A template argument is visible only to the first, so it was never a declaration.

Nothing needs building for it.
Every wrapper of the Lean model has one read, and `Warrant.declared` asks whether the warrant is claimed for the type.

The aim, apart from lending itself, is not to be theoretically interesting.

**Standing.** chosen.
Point 2 for a shared owner is proved, `shared_ptr_warrant` in [`Shared.lean`][lean-shared].
For a sum with one lent and one owned alternative it is proved, `mixed_sum_cannot_declare` in [`Sum.lean`][lean-sum]: the first fact holds in the lent state and fails in the owned one on the same trace, and a claim for the type is accepted all the same.
The Lean model's decision log has the ruling as [lending-declaration][od-declaration].

**What it costs.**

- `expected<T, E&>` lends its error to its own converting constructors, which can see the argument, and to no generic consumer.
  A reference from `error()` on an rvalue is undeclared.
- `expected`'s plan decision `borrow-error`, that the error side lends as the value side does, stands as a statement about construction and about nothing else.
- An eventual `either` has no principal side, and declares nothing without an adapter.

**Sources differ.**
The model document ran the facts and the declaration together, and listed the template argument as a place the declaration is written.
Both were reworded in `expected/` on 8 December 2026, to agree with this entry.
The pattern document's rule 10 has the type declare "for its main read", which agrees, and adds that a reference argument on another side "has said that side lends", which does not.
An earlier draft of this entry said the Lean model defines the warrant for a type and one of its reads.
It is keyed on the type alone.

**What follows.**

- A theorem for point 2 in the Lean model, built on 10 December 2026: `Sum.lean`.
- The typeclass record [instance-focus-selection][td-focus] has a flipped instance "with its own lending fact" and no `Flip<>` wrapper type.
  It agrees with point 4 if the instance object is the adapter.
  Whether an object, and not a type, can carry a declaration is to be tested, with [callable-warrant](#callable-warrant).
- `enable_borrowed_nullable` is specialized by hand for `optional<T&>` and `expected<T&, E>`.
  Under point 3 that is as it should be, and it is the only declaration those types make.

**Where the declaration is made, for now.** Decided by the author, 13 December 2026.
`free_value_or`'s adapter headers make it for the beman types, and `expected` and `optional` depend on nothing.
The library that knows both the trait and the type makes the declaration, which is how separate libraries opt in to a trait neither owns.
The author: "A for now, note to fix up / merge in the actual standard."
In the Standard the trait and the types are in one library, and the declaration goes beside the type, as `string_view`'s does for `enable_borrowed_range`.
That is the fix-up owed when these are proposed together.
Forgetting the adapter include fails safe: `reference_or` on an rvalue `expected<std::string&, int>` is refused without it and compiles and runs with it, GCC 16 and Clang 23, 13 December 2026, [probe](probes/lender-adapter-missing.cpp).
`expected`'s own refusals do not depend on it; its exposition-only `lends` names `expected<V&, G>` directly.
- [borrowed-iteration](#borrowed-iteration): `enable_borrowed_range` is then a range type's declaration for the read that yields its iterators, with nothing special about it.
- [variant-lending](#variant-lending): `variant` declares only when every alternative is lent.

**Check.** For each type in the audit matrix: its principal read, whether a declaration is made for it and where, and whether it is true in every state.
Then every place a reference from another read leaves an rvalue.

**Sources.** The model document, [Two facts, kept apart][md-two].
The pattern document, [Forces][pd-forces], "A read, not a type", and [rule 10][pd-solution].
The typeclass decisions, [context-family-keying][td-family] and [instance-focus-selection][td-focus].
The Lean model, [lending-proxy][od-proxy] and `Warrant.declared` in [`Warrant.lean`][lean-warrant].

**Log.**
2026-12-07 — Raised.
An earlier summary in the review called this a disagreement between a per-read pattern document and a per-type model.
Read closely, every document says lending is a property of one read; what differed was what carries the declaration: the template argument, a trait, or a typeclass instance.
2026-12-07 — The author's order of trust puts the Lean model and the model document above the library records.
2026-12-07 — Decided.
The author's test: what would `variant` do, and the good special numbers are zero and one, since two is asking for N.
Two points were added in discussion and accepted.
`variant` can do one thing: a read over several alternatives lends when all of them are lent, so the numbers are zero, one and all.
And the model document's "per alternative" is kept for the facts and dropped for the declaration.
2026-12-10 — Point 2 proved for a two-alternative sum in the Lean model, and the ruling recorded in its decision log.
2026-12-13 — The author ruled the declaration stays in `free_value_or`'s adapters for now, to be merged beside the types in the Standard.
2026-12-22 — Observed, not ruled on: the three libraries do not read the same declaration for `std::optional<T&>`.
`free_value_or` declares it itself, by `enable_borrowed_nullable`.
`expected` and `typeclass` read only `ranges::enable_borrowed_range`, which the standard library sets for `optional<T&>` only where it has given `optional` range support.
libstdc++ 16 has both.
The libc++ that clang 23 uses here (`_LIBCPP_VERSION` 240000) has `optional<T&>` and not the range support, so there `transform` and `fmap` from an rvalue owner return a handle into the destroyed element and are not refused.
The probe `handle-declared-lender` shows it: stack-use-after-scope for `expected` and `typeclass` with libc++, ill-formed everywhere for `free_value_or`.
`typeclass` builds its three handle refusal tests only where the library makes that declaration, so its test suite does not cover the gap.
**Agent's recommendation, unconfirmed.** Until the declaration sits beside the types, each library that refuses on it declares `optional<T&>` for itself, as `free_value_or` does.
2026-12-23 — The author ruled, in an interview, that `expected` declares `optional<T&>` a lender for itself.
It is a specialization of the exposition-only trait in `expected.hpp`, which now includes `<optional>`.
Since the same day only `value_or` and `error_or` read the declaration in `expected`, so the gap it closes there is a fallback or a result of type `optional<T&>`.
`typeclass` was not ruled on: its `kleisli` still reads `ranges::enable_borrowed_range` alone, and under libc++ lets an `optional<T&>` through.
2026-12-25 — The author ruled, in an interview, that `typeclass` declares `optional<T&>` a lender for itself, as `expected` does.
The trait is `detail::lends_v` in `functor.hpp`, read now only by `kleisli`; the configure check that guards the compile-fail test `kleisli_handle_rvalue` then needs only that `optional<T&>` exists.
Built the same day, `steve-downey/typeclass` pull request 69: 877 tests pass on GCC 16 and 543 on Clang 23 with libc++, `kleisli_handle_rvalue` included, which libc++ had not built before.

## lending-default

**Question.** What may be assumed of a read nobody declared?

**Status.** SETTLED.

**Rule.** That it does not lend: a reference from it may not outlive an rvalue wrapper.
It never means "owned, so an rvalue may be moved from".
Whether a value may be moved from is read off the wrapper by forwarding it, and is a separate fact.
The default is safe because the two stay apart, and it costs a copy where a reference would have been sound.
A wrapper that declares it lends must read as an lvalue from an rvalue; a wrapper that reads so has declared nothing.

**Standing.** chosen.
The independence is proved: `unclaimed_is_refused`, `box_warrants_nothing` and `owner_breaks_the_first_fact` in [`Warrant.lean`][lean-warrant].
The plan's target theorem `not_lent_is_not_movable`, a witness for each of the four combinations, is not in the model under that name.

**Sources.** The model document, [Two facts, kept apart][md-two].
The pattern document, [Forces][pd-forces], "Two facts that pull apart".

**Check.** That nothing infers lending from an lvalue read.
`free_value_or` trusts any lvalue nullable, which is a third rule beside the trait and the argument: an lvalue's own lifetime stands in for the loan's term.
That nothing checks the converse either.
A type opted in to `enable_borrowed_nullable` whose `operator*() &&` returns `X&&` is moved from by `value_or`: run on 7 December 2026, the referent is left empty.
The fault is the declarer's, since the third fact is false of the type; but it is the fact that can be observed, so `borrowed_nullable` could check it.

## mutable-loan-sharing

**Question.** May a lender of a mutable referent be copied?

**Status.** SETTLED, 4 December 2026, by the author.

**Rule.** Yes.
A mutable loan is shared and not exclusive.
Two copies of a handle may both write, each sees the other's write, and each keeps the warrant.
The warrant never promised exclusivity.

**Standing.** proved: `mutable_loan_is_shared` in [`Warrant.lean`][lean-warrant].
The ledger does not balance on the same run, `ledger_rejects_copied_mutable_loan` in [`Ledger.lean`][lean-ledger], and that is recorded as a finding about the ledger.

**Sources.** The model document, [The accounting][md-accounting] and its open point "A mutable lender that can be copied".
The Lean model, [loan-ledger][od-ledger].

**Sources differ.** The pattern document lists this under "What is not settled", as the part of the warrant with no accounting behind it.
It predates the ruling.

**Check.** Nothing; it is what `optional<T&>` is.
It bears on what a consumer may assume: not exclusivity.

**A stated condition of exclusivity.** Settled 16 December 2026 by the author, for the `transcode` iconv views.
The paper's wording already required that two ranges adapted with the same output buffer not be iterated at the same time.
Asked whether to keep that condition or give each iterator a buffer of its own, the author chose the buffer of its own, sized by a template parameter, with no allocation.

Agent's reading, not confirmed: a stated condition that a mutable loan be exclusive is not ruled out, but where the borrowed buffer only sets a batch size, owning it costs less than a condition nothing can check.
See [iconv-shared-buffer](audit.md#iconv-shared-buffer).

## shared-owner-lending

**Question.** Does a shared owner lend?

**Status.** SETTLED, 6 December 2026.

**Rule.** Not under the warrant as stated.
The count is the owner and each `shared_ptr` a handle onto it.
A `shared_ptr` keeps the second and third facts, and the first only while another copy holds the count.
It lends while it is not the last and owns when it is, and which it is is a fact of the state and not of the type.
Its type cannot make the claim truly.

**Standing.** proved: `count_owns`, `shared_owner_reach`, `shared_ptr_warrant` in [`Shared.lean`][lean-shared].

**Sources.** The model document, [What owns][md-owns], "Shared owners".
The Lean model, [shared-owners][od-shared].

**Check.** Any type that keeps its referent alive by a count and reads it as an lvalue.
In `typeclass`: `FingerPayloadRef`, a `shared_ptr` handle reading `const T&`, and the fingertree iterator, which holds its tree by `d_root_keepalive` and yields `T&`.
Neither may be declared to lend, and a reference read from an rvalue of either may not be let out.

## loan-term

**Question.** How long does a loan last, and where is that written?

**Status.** SETTLED as far as the model reaches, 6 December 2026.

**Rule.** The term of a loan is in no type.
It can be computed from a run once the type's author has claimed the warrant, and the claim is the only thing the computation is told that a program's text does not say.
Through copies of a handle the loan lasts until the last is destroyed or overwritten; a move ends the source's part; a binding's lasts as long as the binding.

**Standing.** proved, on runs: `handle_term_ends_with_last_name`, `derived_books_agree`, `false_claim_books_a_loan` in [`LoanTerm.lean`][lean-loanterm].

**Sources.** The model document, the open point "The term of a loan".
The Lean model, [loan-term][od-loanterm].

**Check.** Nothing a type can be checked for.
It is the reason [temporary-refusal](#temporary-refusal) cannot be made sound, and the standing answer to "can the constructor catch this".

## consumer-conduct

**Question.** What does code that is handed a wrapper do, so that it is right for an owner and a lender alike?

**Status.** SETTLED.

**Rule.** It reads the wrapper whole, `*std::forward<W>(w)`, and takes what the wrapper yields, never adding an rvalue cast to the result.
It lets a reference out of a call only for a read the wrapper declared it lends.

**Standing.** derived, from [read-category](#read-category) and [lending-default](#lending-default).
`consumer_safe_under_warrant` in [`Warrant.lean`][lean-warrant] is the second sentence for one consumer.

**Sources.** The pattern document, the end of [Solution][pd-solution].
The model document, [Two facts, kept apart][md-two].

**Check.** Every generic function over wrappers: the `free_value_or` functions, the typeclass instances and derived operations.
In `typeclass`, derived monad operations capture `[&]` and assume a synchronous bind, and `finger_tree_traversable` keeps a vector of element pointers on the same assumption; each is a reference kept on a term the consumer assumes and nothing declares.
The [audit](audit.md) cleared the second and reproduced the first, for a `bind` that is deferred.
What the consumer hands a callable, and what it does with what comes back, is [callable-warrant](#callable-warrant).

## callable-warrant

**Question.** What does the author of a function handed to a typeclass operation warrant about the reference arguments it is given and the references it returns?

**Status.** SETTLED, 8 December 2026.
Raised on 7 December 2026 from the author's account of where the typeclass algorithms stand.

**Rule.** A function that returns a reference warrants that its referent lasts at least as long as the argument's referent.
It is the weakest warrant that a projection such as `&employee::name` already keeps.
Whether the reference may be kept is then the algorithm's to work out, from the operand it read the argument from: an lvalue, or a type that declares it lends.
From any other rvalue, a kept reference is the algorithm's fault and not the function's.
For a function of several arguments, it is the shortest-lived of their referents.
So the algorithm may keep the reference only if every operand is an lvalue or declares that it lends.

The algorithm warrants that a reference argument is good for the call, and nothing longer.
A function that keeps one past its return relies on what its author knows of the operand, and the fault is the author's if that is wrong.
Returning a reference is not keeping it.

The plain verbs decay a returned reference, so they always produce values.
A reference result comes only from a separate, named form.
From an rvalue operand that does not lend, a result that refers into it is the caller's to use before the operand is destroyed, and the named form does not refuse it, as the member operations do not.

The warrant is assumed and not declared.
Passing a function to an algorithm makes it, and if it is false the fault is with whoever supplied the function.

**Decided by.** The author, on 7 December 2026 for the first two rules, and on 8 December 2026 for the third, the fourth and the case of several arguments.

**The author's account of the third.** It mirrors the distinction between member `transform` and the algorithm `transform`.
It suggests a different, named, algorithm for the cases where a mutating algorithm is actually desired.
It is also the reason for some of the semantics of `ranges`: to avoid copies of containers, and instead work lazily, holding information in the views and iterators.

**Inferred from it, not confirmed.** A view can hand on a reference result without a copy because it keeps the operand, or a reference to it, and calls the function again on each read.
An eager verb has let go of the operand by the time it returns, so it has to copy.
A lazy form would be a third way to avoid the copy, beside the named reference form.
And a mutating algorithm may mean the named reference form, whose result can be written through, or one that updates the operand in place; the second needs no reference in the result.

**The author's account of the fourth.** Adding ceremony would probably not increase safety, and would annoy programmers.
Making them type more boilerplate for something they are incorrectly certain about doesn't increase correctness, much, and it increases code bloat, since wrappers are not free in C++.
UTF transcoding is leaning the same way: when a programmer is certain that a `char*` always holds UTF-8, requiring a cast, or a "range cast", does not improve correctness.
That case is slightly different.
The signature is of no use for any other scenario, and mojibake is incorrect defined behavior, not unsafe.

**Inferred from it, not confirmed.** The argument tells against a mark a programmer adds at each call.
It leaves [lending-declaration](#lending-declaration) alone, where the type's author declares once and the default without it is safe.

**Not taken.** That the referent outlasts the call whatever the operand was, which every member projection breaks on an rvalue owner.
That the function warrants nothing, so that the algorithm must always decay.
That an argument may be kept when the operand is an lvalue or declares that it lends: the function cannot see which, since `X&` looks the same from either and from an rvalue `unique_ptr`.
That a verb keep the reference where that is safe and decay otherwise, which makes the result's type depend on the operand's value category.
That the named form accept only functions marked as keeping the warrant, by a trait or a wrapper.
That a verb keep the reference and be ill-formed where that is not safe, which refuses a projection from an rvalue owner when only a copy was wanted.

**The setting.** The typeclass algorithms come from a value-semantic model, as Ranges does, and have expectations of the contexts they operate on.
The functions they accept are open extension points written in ordinary C++: they may take a parameter by reference, keep it, move from it, or return a reference.
The algorithm cannot see which.
So, as with [lender-warrant](#lender-warrant), the rule is not something the algorithm enforces.
It is a set of facts the function's author certifies, and if one is false, what breaks is that author's fault and not the algorithm's.
The Standard already reads a semantic requirement this way ([res.on.requirements]/2), and the Lean model's plan left the door open for it: the typeclass side "may import [the lending side] later, when a functor is asked what it does with a reference argument".

**The questions it answers.**

1. *What the algorithm hands over.*
   By [consumer-conduct](#consumer-conduct) it reads the context whole and passes what the read yields: an lvalue from a lender in any category, an rvalue only from an owner on its way out.
   That half is the algorithm's to keep, and the stolen referent is what breaking it looks like ([owner-conversion](#owner-conversion)).
2. *What the function may do with a reference argument.*
   Whether it may keep it past the call.
   Settled, by the rule above: not on the algorithm's word.
   Whether an rvalue argument may be moved from is already answered by its type.
3. *What a returned reference may refer to.*
   Settled, by the rule above: anything that lasts at least as long as the argument's referent.
   So never a local or a by-value parameter.
   With several arguments, the shortest-lived.
4. *What the algorithm may do with a returned reference.*
   Decay it, which needs nothing from the function and costs a copy, or keep it, which rests on item 3 and on the term of the context it was read from.
   Settled, by the rule above: the plain verbs decay it, and a named form keeps it.
   What a member such as `transform` does is [reference-result-wrapping](#reference-result-wrapping).
5. *Whether the warrant is declared or assumed.*
   Settled, by the rule above: assumed.
   The default, the plain verb, is the one that needs no warrant, and calling the named form is the opt-in.

**What is recorded.** The typeclass decisions [reference-operand-constness][td-constness], that the function receives `T&` and that owning is detected from `*as_const(o)` and `*move(o)`, and [reference-result-wrapping][td-wrapping], that `invoke`, `fmap` and `pure` decay.
Both are library records.
The second is the default that needs no warrant, which is a point in its favour that its own entry does not make.
The first detects owning by observation.
Checked on 7 December 2026, it is used only to choose the constness and category of what the function is handed, which is the fact that can be observed, and not to conclude that anything lends.
So it agrees with [lending-default](#lending-default), though its word for what it detects is not [owning-definition](#owning-definition)'s: by it a `unique_ptr` does not own.

The model document, above both, has two of the answers as proposals in [For a typeclass][md-typeclass]: `fmap` hands the function what the ref-qualified accessor yields from the forwarded wrapper, and a reference result is lent.
The first is item 1.
The second is the opposite of the rule, and it is a hazard exactly when the operand is an rvalue owner ([reference-result-wrapping](#reference-result-wrapping)).
Its reason, that decay is "an Own the caller did not ask for", no longer holds: the caller asks for it by choosing the verb.
The section was reworded in `expected/` on 10 December 2026 to follow the rule.

**Standing.** Warranted.
The Lean model has `Semantic` requirements and `#owes` for exactly this kind of fact, and no callable with a reference parameter yet.

**Sources.** The author, 7 December 2026.
The Lean model, the design of phase 17, "Two layers, and a third side", and [lending-side][od-side].
The model document, [For a typeclass][md-typeclass].

**Check.** Every operation in `typeclass` that takes a function: what category it passes, and what it does with a reference result.
Every derived operation that wraps the user's function in a closure of its own, since the closure is a second function with the same questions.

**Log.**
2026-12-07 — Raised.
2026-12-07 — The author ruled on item 3: at least as long as the argument's referent.
2026-12-07 — The author ruled on item 2: the argument is good for the call and nothing longer.
2026-12-08 — The author ruled on item 4: the plain verbs decay, and a reference result needs a named form.
This upholds the typeclass ruling of 6 December 2026, and narrows it: the named form is refused on an rvalue that does not declare that it lends.
2026-12-08 — The author ruled on item 5, that the warrant is assumed, and confirmed shortest-lived for several arguments.
The entry is settled.
2026-12-22 — The author, after the reception recorded in [reference-result-wrapping](#reference-result-wrapping): for the monadic and higher-order functions it may make more sense to explain the obligations of the function, instead of banning, although the function argument may be the border to defend, rather than the return, which is less analysable in the type system.
Not a ruling; the word is "may".
**Agent's reading, unconfirmed.** This is the form this entry already has, a warrant that is stated and assumed, offered for the member operations as well, where [reference-result-wrapping](#reference-result-wrapping) now refuses.
If it were ruled, that refusal and the four entries opened on 22 December would be decided by it.
The argument is the border the second rule here speaks to, an argument good for the call and nothing longer, and what the function is handed is [element-handover](#element-handover)'s question.
It is also where the function stands as the receiver does in [parameter-loan](#parameter-loan): it is handed a reference, and nothing shows it that the element is on its way out.
The return type says only that a reference comes back, not what it refers to, which is the objection LWG made.
2026-12-23 — The direction of 22 December is now a ruling, made in an interview: the member operations of `expected` and `fmap` and `bind` in `typeclass` state the obligation and do not refuse.
It is recorded in [reference-result-wrapping](#reference-result-wrapping) and in [value-result-lender](#value-result-lender).
Asked where the obligation should be stated, the author chose prose in the documents and the paper, and a trial of compiler warnings, nothing from which lands until the author has seen it.

**The trial, 23 December 2026.** Thirteen uses of the four operations on an rvalue `beman::expected`, compiled against three copies of the header with Clang 23 (`-Wall -Wextra -Wdangling`) and GCC 16 (`-Wall -Wextra -Wdangling-reference`).
The files are in [`probes/lifetimebound-trial/`](probes/lifetimebound-trial).

| Header | A result into the argument, kept (variable, `const&`, returned) | Used within the full-expression, as an argument, or as a range-`for` initializer | A value result, kept | A reference to another object, kept |
|---|---|---|---|---|
| As landed, no annotation | silent, both compilers | silent | silent | silent |
| `[[clang::lifetimebound]]` on every rvalue overload | Clang warns | silent | Clang warns, wrongly | Clang warns, wrongly |
| The annotation only on an overload chosen when the result keeps a loan | Clang warns | silent | silent | Clang warns, wrongly |

GCC has no such attribute: it warns that the attribute is ignored, 24 times a translation unit, and gives no lifetime warning in any row.
So the best a warning does is what the refusal did, on one compiler, as a warning: it is silent on the three uses that are sound by where they are used, and it warns on the reference to another object, which is the case the refusal was withdrawn for.
The third row was tried on the primary template's `transform` only, with the operation split into two constrained overloads that forward to one implementation.

**The ruling on the trial, 25 December 2026.** Nothing from the trial lands in a library.
The narrow form, the third row, is described in D4280's discussion of the monadic operations as implementation experience: what a warning can do, and where it stops.
Decided by Steve Downey, in an interview, choosing the third of three options; the others were to land nothing anywhere, and to land the narrow form in `expected` behind a `__has_cpp_attribute` guard.
The paragraph was written the same day, in the paper's section on the monadic operations; the author has not read it.
The recommendation was the agent's: the library then does not warn on a case the ruling accepts, and the paper can answer "why not a warning?" with the trial.

2026-12-25 — The author ruled, in an interview, that the ruling of 23 December reaches the named form, which is not yet built: it states the obligation and does not refuse.
The narrowing of 8 December, that it was refused on an rvalue that does not declare that it lends, is withdrawn, and the rule above now says so.
The recommendation was the agent's, on the author's ground for 23 December: the named form applies a function, and is neither a construction nor a conversion.

## nothrow-pointer-operations

**Question.** Which operations on a lent alternative may throw?

**Status.** RECORDED.
It rests on the rules document alone; the model neither states nor checks it.

**Rule.** None whose effect is storing or copying a pointer.
Each is `noexcept`, conditioned only on the bind.
Where the same operation also constructs or assigns an owned alternative it is conditionally `noexcept` on exactly those operations.

**Standing.** chosen.

**Sources.** The rules document, [R6][rd-r6].

**Check.** `noexcept` on every such operation.
In `expected`, construction of a lent error from `unexpect` is not `noexcept`.
It is left so on purpose: the declaration is the working draft's, and `expected`'s plan ruled that only new declarations gain `noexcept`.
The typeclass plan lists rebinding as not `noexcept` in `expected`; that was true of the copy it vendors and has since been fixed.

**Not to repeat.** Three converting constructors of the beman `optional<T&>` are declared `noexcept(noexcept(is_nothrow_...))`, which is always true, and libstdc++ 16 declares the helper they share `noexcept`.
The working draft is correct, `noexcept(is_nothrow_constructible_v<T&, U>)`, since binding can throw when a conversion function does: in both implementations such a conversion terminates ([audit](audit.md#optional-not-to-repeat)).
So the fault is in the implementations, and an earlier note here that the value was right and only the spelling wrong was mistaken.

## owning-template-remainder

**Question.** Where does everything not about reference-ness come from?

**Status.** RECORDED.
It rests on the rules document alone; the model neither states nor checks it.

**Rule.** Equality, the monadic signatures, `swap`'s constraints and the observers' Mandates are the owning template's, with the rules here applied and nothing added or dropped.

**Standing.** chosen.

**Sources.** The rules document, [R7][rd-r7].

**Check.** A diff of each reference specialization's declarations against the primary's.
The typeclass plan lists an unconstrained `operator==` in `expected`; that was true of the copy it vendors and has since been fixed.
`unexpected<E&>::operator==` uses Mandates, as `unexpected<E>` does, so it follows the rule.
The `expected<T&, E>` value constructor and `operator=(U&&)` lack an exclusion the primary has.

## comparison-meaning

**Question.** What does `==` on a handle compare, and which equality do laws about handles use?

**Status.** RECORDED for `==`: the pattern document and the rules document say it, and the model document discusses it without ruling.
OPEN for the laws.

**Rule.** `==` compares referents.
Two handles that compare equal need not refer to the same object, so a handle has deep equality and shallow assignment.

**Open.** Whether such a type is regular in the sense the typeclass laws assume.
A law that is to see an accidental copy has to be stated on addresses.
P3861R1 gives `optional<T&>` a second, shallow equality with a name, template-argument equivalence on the place.

**Standing.** chosen.

**Sources.** The pattern document, [rule 8][pd-solution].
The rules document, [What is derived][rd-derived].
The model document, [Values and places][md-places] and the open point "Which equality the laws use".

**Check.** That no algorithm relies on `a == b` implying the two may be substituted under assignment.

## member-type-names

**Question.** What do `value_type` and `error_type` name for a lent alternative?

**Status.** RECORDED.
It rests on the pattern document and the typeclass records; the model neither states nor checks it.

**Rule.** `value_type` is `X`, not `X&`: it names what generic code would hold, and what that materializes must own its storage.
The reference is `decltype(*w)`.
For a side the type carries and is not about, the member keeps the template argument: `expected<T, E&>::error_type` is `E&`, so that `expected<U, error_type>` keeps the reference.

**Standing.** chosen.

**Sources.** The pattern document, [rule 9][pd-solution].
The typeclass plan, [The model][tp-model].
The typeclass decisions, [reference-error-grade][td-grade].

**Check.** The member types, and every use of `value_type` to declare storage.
The vendored `expected` in `free_value_or` predates the change of `value_type` to `T`.

## referent-types

**Question.** Which types may a lent alternative refer to?

**Status.** RECORDED, and the records disagree.
The model says nothing of which types a referent may be.

**Rule.** In `expected`, a non-array object type.
`optional<T&>` admits arrays and functions, after LWG 4304.

**Standing.** chosen.

**Sources.** The rules document, [R8][rd-r8].

**Sources differ.** The rules document calls the difference meant.
The typeclass plan records array referents as "inherited and deferred, not chosen", and logs a trial of LWG 4304's change on `expected<T&, E>`.
The pattern document's working assumption is that every difference between the two types is an accident.
One of the three has to give, and none of them outranks the others.

**Check.** The Mandates on each specialization, and what `value_or` does with an array referent.

## exception-exit

**Question.** What leaves when `value()` throws from a lent error?

**Status.** SETTLED, 3 December 2026.
That the exit is an Own is the model document's; that the slice is accepted is a decision of `expected`'s plan, and RECORDED.

**Rule.** A copy of the referent, in a `bad_expected_access<remove_cvref_t<E>>`, never a handle.
The exit by exception is an Own, since a handler can run after the lender is gone.
A referent that is a polymorphic base is sliced, and that is accepted.

**Standing.** chosen.

**Sources.** The rules document, [R9][rd-r9].
The model document, [The exit by exception][md-exit].

**Check.** `expected` only.
The slice and the Mandates have no test.
The typeclass plan notes the neighbouring case: a decayed copy of an array or function error would be a pointer to a lent object leaving in an exception.

## injection-payload

**Question.** How does a lent error bind from an `unexpected<G>`?

**Status.** SETTLED, 3 December 2026, in the model document.
The Lean model has no injection, so nothing checks it.

**Rule.** `unexpected<G>` is the argument of the error side's injection and not an alternative.
A lent error binds to what `std::forward<Src>(u).error()` yields, by [temporary-refusal](#temporary-refusal) and [operation-table](#operation-table) as for any other source.

**Standing.** chosen.

**Sources.** The rules document, [R10][rd-r10].
The model document, [The bias and the injection][md-bias].

**Check.** `expected` only.
`unexpected<E&>` has no conversion from `unexpected<G&>`, which the uniform rule would give it.

## element-handover

**Question.** When the operand is an lvalue, may an algorithm hand the function a copy of an element in place of the element?

**Status.** SETTLED, 9 December 2026.
Raised by the [audit](audit.md#copied-elements), 8 December 2026.

**Decided by.** The author, 9 December 2026.

**Rule.** No.
For an lvalue operand, the function is handed the element itself, as the container yields it.
The same function on the same operand then means the same thing whatever the operation and whatever the type.

**Not taken.** That a copy is allowed, since a copy is good for the call and [callable-warrant](#callable-warrant) promises no more.
It makes what the function's author knows of the operand of no use, and makes one function safe on some types and not on others.

**The case.** A fold whose state is a `string_view` or a pointer, "the longest string in this vector", keeps a reference argument past the call.
[callable-warrant](#callable-warrant) says the function's author then relies on what they know of the operand.
What they know, that it is a named vector, is right, and the result dangles, because what they were handed was not in the vector.
[consumer-conduct](#consumer-conduct) says a consumer takes what the wrapper yields, which reads against the copy, but it was written of wrappers and not of containers.

**What is there today.** Both, in one library, by operation and by type.

**Log.**
2026-12-08 — Raised by the audit.
2026-12-09 — The author ruled: the element itself.

## deferred-continuation

**Question.** May an operation derived from `bind` assume that `bind` calls its continuation before it returns?

**Status.** SETTLED, 10 December 2026.
Raised by the [audit](audit.md#deferred-bind), 8 December 2026.

**Decided by.** The author, 10 December 2026, on the measured costs.

**Rule.** No.
A derived operation keeps the caller's operands as `views::all` keeps a range: an rvalue is moved in, an lvalue is referred to.
That covers the function, the monad object, `ap`'s second operand and `invoke`'s remaining operands.
What it asks of a `bind`, lazy or not, is weaker: the continuation, and the argument it was handed, outlive the result the continuation returns.
That requirement is stated on `derive_monad`.
The closures call the function with the constness and category they are called with, as `std::bind_front`'s call wrapper does, so that neither a function whose call is not `const` nor a `bind` that calls its continuation as `const` is refused.

**Why.** The higher-order facilities in C++ are mostly lazy, and the measurement found the change costs the immediate monads no copy and no object code on lvalues, and a few moves on rvalues.

**To do before it lands, in `typeclass`.** Build the call wrapper, which was not measured.
Review the `noexcept` specifications, since moving an operand in can throw where referring to it could not.
Check that a sender's `let_value` and `views::join` meet the requirement; that they do was read and not run.

**The case.** `fmap`, `invoke` and `ap` derived from `bind` capture by reference: the function, the monad object, the second operand in `ap`, and in `invoke` each element already bound.
A `bind` that keeps its continuation for later runs it after those are gone.
No instance in `typeclass` is lazy today; `invoke` says it assumes one that is not, and `fmap` and `ap` do not say so.

**The author's account, 10 December 2026.** Range and sender binds are lazy, so it is hard to say that no shipped instance will be lazy shortly.
For better or worse, the higher-order facilities in C++ now are mostly lazy.
The author is loath to switch the model here, at least not without solid ideas about the costs.

**Not taken.** That `bind` be required to call its continuation before it returns, so that a lazy monad supplies its own `fmap` and `ap`.
That a derived operation own everything it uses, which copies each element and the function, refuses move-only types, makes `invoke` up to twelve times larger, and hands the function a copy, which [element-handover](#element-handover) forbids.

**Measured.** What the derivations capture, and what capturing it some other way costs, are in the [audit](audit.md#deferred-bind), measured on 10 December 2026.

**Log.**
2026-12-08 — Raised by the audit.
2026-12-10 — Put to the author with a recommendation to state the requirement; not taken, pending the costs.
2026-12-10 — Costs measured, at the author's direction.
2026-12-10 — The author ruled: keep operands as `views::all` does, with the weaker requirement.

## value-result-lender

**Question.** When an operation returns by value and the value is itself a handle, has the loan ended?

**Status.** SETTLED, 9 December 2026, and narrowed on 23 December 2026 to a fallback and a conversion: see [What a function returns](#what-a-function-returns).

**Decided by.** The author, 9 December 2026.

**Rule.** A value result whose type declares that it lends may not be made from an rvalue that does not declare that it lends.
That holds for a fallback, and for what an observer such as `value_or` returns.
Until 23 December 2026 it held for what a function given to an algorithm or to a monadic operation returns as well.
The declaration asked of the result type is the one of [lending-declaration](#lending-declaration): for the types that exist today, `enable_borrowed_range` and `enable_borrowed_nullable`.
A view type that declares nothing is not refused, as in Ranges.
A pointer lends, but a pointer result is not refused: see [Pointers](#pointers-as-results) below.
A refused call is ill-formed, with a diagnostic that says why, as `reference_or` and the deleted binding constructors are.

**Why.** It is what Ranges does: `ranges::find` on an rvalue range yields an iterator only when the range is a `borrowed_range`, and the same declaration decides for the input and for the handle returned.
Ranges returns `ranges::dangling` in place of refusing because many of its algorithms are worth calling for their effect alone; these operations are called only for their result, so a placeholder would move the error to the next line.
It adds no ceremony at the call, which the author ruled against in [callable-warrant](#callable-warrant): a type's author declares once.
One rule covers each case the [audit](audit.md#value-handle-results) found.

**Not taken.** That from an rvalue owner the result be the owner's own value type, which is `free_value_or`'s rule today: it catches a view that declares nothing, but `bind` and `fmap` have no own value type to compare with, and it does not reach the fallback.
That the caller keep the term, as `std::optional::and_then` and `value_or` do.
That a refused call return a placeholder, as `ranges::dangling` is; an operation called for its effect may follow Ranges when one appears.

**The case.** A value-returning observer returns a value, and that copy is taken to end the loan.
It does not when what is copied out is a handle.
`value_or(optional<string>, string_view)` returns a `string_view` by value into a `string` that is on its way out.
The trait does not see it, for the reason it does not see a conversion that returns a reference into its source.
It is the fourth of the lends [temporary-refusal](#temporary-refusal) accepts, the handle returned by value, and the lending declaration is true of it.

**What is there today.** `free_value_or` refuses an rvalue owning nullable in `value_or` and `or_invoke` unless the result type is the nullable's own value type.
`or_construct` has no such guard.
`or_construct<std::string_view>(f(), "d")`, where `f` returns `std::optional<std::string>`, compiles and is a heap-use-after-free under AddressSanitizer, on GCC 15 and 16 and Clang 20 to 24, 7 December 2026.
It is kept as [`or_construct_view_of_rvalue_owner`][hz], with `value_or_view_of_rvalue_owner` as the control that is refused.
Issue 14 named `value_or` and `or_invoke` and is closed; this is the same hole in the third function.
`expected<T&, E>::value_or` returns `remove_cv_t<T>` from one `const` overload, and `optional<T&>::value_or` returns `decay_t<T>`.

**Sources.** The model document, the open point "A value result that is itself a lender".
The pattern document, [rule 7][pd-solution].
`steve-downey/free_value_or` issue 14.

The [audit](audit.md#value-handle-results) found the same case on the function's side, in `bind` and `fmap`, and in the fallback of all three value-producing functions.
[callable-warrant](#callable-warrant) does not reach it, since what the function returns is not a reference.

**What settled it.** Whether the declaration of [lending-declaration](#lending-declaration), asked of the result type, is enough to refuse it, or whether the rule has to be on the pair of the source's category and the result type, as `free_value_or` has it.
The first.

### What a function returns

**Question.** Does the rule reach the result of a function handed to `fmap`, `bind` or a member monadic operation?

**Decided by.** The author, 23 December 2026, in an interview.

**Decision.** No.
`and_then`, `or_else`, `transform` and `transform_error` in `expected`, and `fmap` and `bind` in `typeclass`, accept a result that lends from an rvalue that does not, and state the obligation: a result that refers into the function's argument is used before the operand is destroyed, and is not kept.
The rule stands where a conversion is made: a temporary fallback in `value_or`, `error_or` and the `free_value_or` functions, and the owned element of an rvalue nullable converted to a result that lends.

**Why.** The author's statement of 22 December 2026, in the log of [temporary-refusal](#temporary-refusal).
The result of a function need not refer into its argument, and neither its type nor the operand's value category says whether it does.
At a conversion the source of the binding is the argument itself, and another spelling is usually on hand.

**Ruled separately.** `kleisli` in `typeclass` keeps its refusal: [composition-operand-loan](#composition-operand-loan), 25 December 2026.

### The error side

**Question.** Does the rule hold for an `expected`'s error as it does for its value?

**Decided by.** The author, 13 December 2026.

**Decision.** Yes.
On an rvalue `expected` whose error is neither a reference nor a lender, `or_else` may not return `expected<T, G&>`, and `transform_error` may not return a reference or a type that lends.
`error_or` refuses a temporary fallback as `value_or` does.

**Why.** An error held by reference dangles as a value does, and `expected` already treats its two sides alike in its constructors and assignment.

**Since 23 December 2026.** The `or_else` and `transform_error` half went with [What a function returns](#what-a-function-returns), for the error side as for the value side.
`error_or` still refuses a temporary fallback.

### Pointers as results

**Question.** A pointer is a lender: does the library refuse a pointer result made from an rvalue that does not lend?

**Decided by.** The author, 13 December 2026.

**Decision.** No.
A pointer counts as a lender in the model, and as a source it passes a loan on.
As a result it is not refused by the library; it is left to convention and style.

**Why, in the author's terms.** "Pointers count as lenders on the theory that pointers have all the semantics and distinguishing them is impossible.
But are too common to ban by the library, and need to be banned by convention and style.
I think."
The closing "I think" is the author's; the ruling may be revisited.

**Agent's reading, unconfirmed.** The rule is then asymmetric for pointers, and on purpose: both sides refuse less.
`std::move(e).transform([](int i) { return names[i]; })` with a table of `const char*` compiles, and so does `std::move(e).transform` returning `c_str()` of the owned `string`, which dangles.
No compiler or library check tells those apart; the second is for review and static analysis to catch.

**Log.**
2026-12-09 — The author ruled that the result type's declaration decides.
2026-12-09 — The author ruled that a refused call is ill-formed.
2026-12-13 — The author ruled that a pointer result is left to convention.
2026-12-13 — The author ruled that the error side follows the same rule.
2026-12-22 — A result of `std::optional<T&>` is not refused by `expected` or `typeclass` under a standard library that does not declare it a borrowed range; see the log of [lending-declaration](#lending-declaration).
2026-12-23 — The author ruled that the rule does not reach what a function handed to a monadic operation returns; it stands for a fallback and a conversion.

## reference-result-wrapping

**Question.** When a callable given to `transform` or `fmap` returns an lvalue reference, is the result a wrapper over the reference or over a value?

**Status.** SETTLED, and ruled again on 23 December 2026.
For the typeclass verbs, in [callable-warrant](#callable-warrant): they decay, and a reference result needs a named form.
For the member operations, by the ruling below.
`optional` and `expected` now agree.

**Decision.** A member `transform` or `transform_error` whose callable returns an lvalue reference wraps the reference, whatever the value category of the owner.
On an rvalue owner that does not lend, a result that refers into the callable's argument is the caller's to use before the owner is destroyed.
The operation does not refuse it, and the library states the obligation in place of the refusal.
The same holds for `and_then` and `or_else` whose callable returns an `expected` that lends.
A caller who wants to keep the result names the owner, or writes a callable that returns by value.

**Decided by.** Steve Downey, 23 December 2026, in an interview, withdrawing the ruling of 10 December 2026 in full: none of the four monadic operations refuses on lending grounds, in any of `expected`'s three templates.
Asked how far back the ruling went, the author chose all of it over keeping the refusal of a bare reference result that `expected`'s `main` had on 12 December.
The ground is the author's statement of 22 December 2026, in the log of [temporary-refusal](#temporary-refusal): value category is not lifetime, the value category of what a function returns cannot tell what is needed to make the judgement, and a construction or conversion from a temporary is a place where it can.

**The ruling of 10 December 2026, withdrawn.** From 10 to 23 December the decision was that on an rvalue owner that does not lend the call is ill-formed, with a diagnostic, as [value-result-lender](#value-result-lender) applied to the member operations.
What follows, down to **Cost**, is the record of that ruling and its reasons.
The author chose then to refuse over decaying on an rvalue and over keeping the reference as `optional` does.
The author's points, in the author's terms:

- Note the difference from `optional`, and that it may need closer examination.
- There was a similar case for `optional`: conversions that might be safe for the duration of a function call, but not if the result was stashed, were refused, so some additional ceremony was required to make them explicit.

**Why, as the agent put it and the author chose.** It applies a settled rule rather than adding one, and refuses the way `expected`'s deleted constructors do.
It keeps the member operation and the algorithm apart as [callable-warrant](#callable-warrant) records: the member keeps a reference where that is safe and refuses where it is not; the algorithm decays.
By [callable-warrant](#callable-warrant) the function warranted only that its result lasts as long as its argument, so the operation that would keep the reference past the argument is the one at fault.
Not taken: decaying on an rvalue, which makes the result type depend on the operand's value category, the reason the same choice was rejected for the typeclass verbs; keeping the reference as `optional` does, which would make `expected` an exception to [value-result-lender](#value-result-lender).

**Cost.** A callable returning a reference to something outside its argument, such as a global, is refused on an rvalue though it is safe; the operation cannot tell the two apart, and the workaround is to call it on a named object.
This cost is what the ruling of 23 December 2026 declined to pay.
The cost of that ruling is the opposite one: a result that refers into the argument and is kept compiles, and dangles.

**Agent's inferences, not confirmed by the author.**

- The similar case the author names appears to be the refusal [temporary-refusal](#temporary-refusal) records as refusing a safe loan, the loan to a parameter from a temporary used within the call, which [parameter-loan](#parameter-loan) holds open.
  If so, the two refusals are one pattern: safe for the call, unsafe once kept, refused, with an explicit form for the safe use.
  That suggests asking, when the explicit form is designed, whether one form can serve both.
  The author's account of 22 December 2026, in the log of [parameter-loan](#parameter-loan), describes that case and gives its reason.
- `beman::expected` does not declare `expected<T&, E>` a lender in its own headers; only `free_value_or` declares it, for its own purposes.
  The refusal rests on that declaration, so `expected` should make it itself.

**The answers.**

- The pattern document, [rule 7][pd-solution]: `transform` wraps what the callable returns, a reference included.
- D4280: a reference-returning callable gives `expected<U&, E>`, "a property of the callable".
- The typeclass decisions, [reference-result-wrapping][td-wrapping], decided 6 December 2026: `invoke`, `fmap` and `pure` decay; a reference result is available only where the caller names a reference context as the target; "`invoke` is not `transform`".
- The model document: lists it as open, "lent, or decayed by default with the lent result as a second named form".
  Its section [For a typeclass][md-typeclass] takes the first side, as a proposal nothing has been built against: "decaying a reference result is an Own the caller did not ask for".

**The hazard.** A member `transform` on an rvalue owning wrapper, with a callable that returns a reference into its argument, yields a handle into the temporary.
That is the refused cell of [operation-table](#operation-table), reached without any constructor [temporary-refusal](#temporary-refusal) guards.
The typeclass decisions measured it on `optional` and recorded it as accepted.
Run on 7 December 2026 with a callable `const emp& -> const std::string&` and a prvalue owner, `std::optional`, `beman::optional` and `beman::expected` each compile it with no error and each is a stack-use-after-scope under AddressSanitizer, on GCC 16 and Clang 23.
The two Beman types are kept as cases, [`transform_reference_from_rvalue_owner`][hz] and `optional_transform_reference_from_rvalue_owner`.
In `expected` the converting constructor from the same rvalue owner is deleted (`convert_reference_from_rvalue_owner`), so the two ways to the same lend disagree.
`transform_error` has the same shape: run on 10 December 2026 in `beman::expected`, it is a stack-use-after-scope on both compilers ([audit](audit.md#expected-value-handles)).
In `optional` the working draft requires the behaviour, and the audit drafts it as a candidate library issue ([audit](audit.md#optional-not-to-repeat)).

**Trust.** Three of the four answers are library records.
The model document's is open with a leaning, and the leaning is the opposite of the typeclass ruling.

**What would have settled it.** A rule for the member operation on an rvalue owner, where by [callable-warrant](#callable-warrant) the function has warranted only that its result lasts as long as its argument: refuse a reference result there, as the constructors would, or state it as the caller's term to keep.
For `optional` the behaviour is fixed, so the entry will carry a **Not to repeat** or a stated acceptance, whichever the ruling is.

**A stated acceptance.** `optional`'s `transform` and `and_then` on an rvalue owner keep a reference or handle into it, and the working draft requires it ([audit](audit.md#optional-not-to-repeat)).
From 10 to 23 December 2026 this entry carried it as a thing not to repeat, and `expected` did not follow it.
By the ruling of 23 December 2026 `expected` does the same, and it is accepted with the obligation stated.

**Log.**
2026-12-10 — The author ruled that the member operations refuse a reference result on an rvalue owner that does not lend.
2026-12-22 — The author reported how the `optional` case was received in LWG: little appetite for changing the monadic operations.
Two objections were made, given here in paraphrase.
The reference need not be into the object the callable was handed: a callable that looks its argument up in another map and returns a reference to what it finds is refused with the rest, and that was called paternalistic even for someone who takes value category to stand for lifetime.
And a callable whose result does not depend on its input is not a fringe case.
The first is the Cost this entry already records.
The author's conclusions: the route is a paper, not an issue; a change to these operations would be an uphill battle in LEWG; and the author had forgotten the range-`for` over an `optional` in place of `if`.
**Agent's reading of that last point, unconfirmed.** It is a second safe use a refusal on the pair of types would reject: as a for-range-initializer the call's temporaries last for the loop, so the same call that dangles in an `if` is correct in a `for`.
The probe `optional-transform-kept-safe` runs the four: kept in a variable and as the condition of an `if`, stack-use-after-scope; a reference to another map's element, and the same call in a range-`for`, clean; GCC 16 and Clang 23 alike.
This bears on `std::optional` and `std::expected`, and on what the `expected` paper says of the reference implementation; it does not reopen the ruling for the Beman members, which is the author's to revisit.
2026-12-22 — The author on `lookup`: a change there may be easier, and it is still LEWG's to decide, with a different balance.
The range-`for` makes `for (int x : make_map().lookup(key))` safe too, so whether `lookup() &&` should exist is a design decision: whether to make "build a container on the fly to look up one element" ill-formed.
It is the question of whether value category stands for lifetime again; modifying an rvalue can be valid, and the library still has many `&& = delete` overloads.
What it needs is a paper for LEWG that sets out the uses a change would prohibit.
[`lookup-lifetime-examples.md`](lookup-lifetime-examples.md) has the start of that list: of its nine correct programs, five call `lookup` on a temporary map.
2026-12-23 — The author ruled, in an interview, that the four monadic operations of `expected` state the callable's obligation and do not refuse, and that the ruling reaches all of what was refused, the part `expected`'s `main` had before the reconcile included.
The same ruling was made for `fmap` and `bind` in `typeclass`.
The obligation is stated in prose: R3 of `expected/docs/reference-semantics.md`, the model document, D4280R0, and a comment in each header.
The author also asked for a trial of compiler warnings in place of the refusal; its result is in the log of [callable-warrant](#callable-warrant), and nothing from it has landed.
[fixed-result-side](#fixed-result-side), [wrapped-lender-result](#wrapped-lender-result) and [owned-lender-reference](#owned-lender-reference) are decided by this ruling.
2026-12-23 — The probes, run on GCC 16 and Clang 23 after the change, show what the ruling accepts.
Eleven cases that were ill-formed on 22 December compile, and ten of them are a use-after-scope or a use-after-free under AddressSanitizer, each of them a result into the argument kept in a variable: `handle-by-value` cases 1, 3 and 6, `expected-cases` cases 5 to 9, and `handle-declared-lender` cases 1 and 2.
The eleventh, `result-side-loans` case 6, runs clean: it is the reference out of a `tuple<S&>`, which was refused though nothing dangled.
No other probe changed.
The conformance suite holds 252 of 254 on both compilers, the two that fail being `optional`'s `value_or` with a temporary fallback.
2026-12-25 — The author ruled that the workspace branch `lwg-optional-rvalue-reference-result`, a draft LWG issue asking that the monadic operations of an rvalue `optional` refuse a reference into it, is kept as a record and does not go forward: the ruling of 23 December superseded it.

## parameter-loan

**Question.** May a handle be made from a temporary when it is only a parameter?

**Status.** SETTLED as a choice with a cost.
Whether the Lend model can give it a more principled footing is still open, below.

**Decision.** A handle such as `optional<const T&>` or `expected<const T&, E>` is not made from a temporary, as a parameter or anywhere else.
The refusal of [temporary-refusal](#temporary-refusal) stands and is stated as a choice: it refuses safe loans to parameters to keep the variable and the return value safe.
The caller makes the safe use explicit by naming the temporary first.
The refusal of [reference-result-wrapping](#reference-result-wrapping), which also refuses uses safe within the full-expression, is the same choice.

**Decided by.** Steve Downey, 12 December 2026, choosing it over a second, parameter-only type and over accepting temporaries as `string_view` does.

**Why, as the agent put it and the author chose.** The author's account of 3 December says such a handle cannot lend on, cannot safely be copied or stashed, and does not carry over to async.
The type system cannot hold a temporary to that, so refusing is the only form that keeps the guarantee.
It follows [callable-warrant](#callable-warrant)'s reasoning on ceremony: the safe default is set once, by the type, and the caller adds ceremony only for the case that needs it.
P2988 states the same choice: "eliminating dangling in such cases outweighs parameter cases."
Not taken: a parameter-only type, which the language cannot keep to parameters, so it is `string_view`'s rule under another name; accepting temporaries, which gives up the lookup-return protection the wrappers were made for, and `optional` has shipped refusing.

**Cost.** Code such as `f(std::string("x"))`, where `f` takes `optional<const std::string&>`, must name the string first.

**Run, 12 December 2026.** A handle with deleted copy and move, constructible from a temporary, on GCC 16 and Clang 23 ([probe](probes/parameter-only-handle.cpp)): a parameter initialized from a prvalue compiles and is clean; a copy is refused; a named variable initialized from a temporary compiles and is a stack-use-after-scope when read; an aggregate member initialized from a temporary compiles.
No class type can be made parameter-only.

**Still open.** The author's hope that Lend "may give a more principled way to say so".
A principled form would need the term of the loan, and [loan-term](#loan-term) shows no type carries it; so it would need the language, not a library.

**The case.** [temporary-refusal](#temporary-refusal) refuses a lend from an owner on its way out.
For a parameter that lend is sound, and `string_view` and `function_ref` allow it.
The refusal protects the variable and the return value at the parameter's expense.
The author's account, 3 December 2026: the conversion is safe for one call stack and unsafe in general, so `optional<const T&>` and `expected<const T&, E>` make the caller spell it out; such a handle cannot lend on, cannot safely be copied or stashed, and does not carry over to async without async scopes; and Lend may give a more principled way to say so.
That what `string_view` takes is a loan whose term is the full-expression is an agent's framing of that account, in the model document and never confirmed.

**Standing.** `proxy_not_complete` in [`Proxy.lean`][lean-proxy] has the loan to a parameter as a refused safe run.

**Sources.** The model document, the open point "A loan to a parameter".
The rules document, [R3][rd-r3], "It is a choice".

**What would have settled it.** Whether the rule is stated as a choice with a cost, or the wrappers get a second, parameter-only form.
It is the same question as [loan-term](#loan-term) asked of a signature.

**Log.**
2026-12-12 — The author ruled: no handle from a temporary, as a parameter or anywhere else.
2026-12-22 — The author's account of the decision when `optional<T&>` was written, given for comparison with the other cases.
A temporary passed in to a function was the borderline case.
It was disallowed because, although the downward stack was fine, it was not at all clear to anyone receiving it, which is an open-ended set, that it was unsafe to store beyond the call.
**Agent's reading, unconfirmed.** The reason given is who has to know, and not how often the use goes wrong: the party who can make it unsafe is the receiver, and nothing the receiver is handed shows the temporary.
That is a third measure beside the two in the log of [temporary-refusal](#temporary-refusal), and the table there has a column for it.

## giving-wrapper

**Question.** Is an alternative written `X&&` a kind, and what would a wrapper over it do?

**Status.** OPEN.
Not a kind until it has a reading.

**The case.** It would give and not lend: leave to move, granted once, so a copy is not as good as the original.
The Standard's precedents for the read disagree: `move_iterator` yields `X&&` whatever its own category, and `tuple<X&&>` yields `X&` from an lvalue tuple and `X&&` from an rvalue one.
Without destructive move it has no reading as a right used once.

**Sources.** The model document, the open point "A wrapper over `X&&`".
The pattern document, [What is not settled][pd-open].

**History.** beman.optional has two 2024 branches, one adding an `optional<T&&>` specialization and one removing it, and neither is on its `main`.
The catalogue adds no rule.

## lent-unit

**Question.** What is the lent form of a unit alternative?

**Status.** SETTLED, 12 December 2026.

**Decision.** The lent form of a unit alternative is the unit itself: the lend of `1 + A` is `1 + A&`.
The lend of `variant<monostate, T>` is `variant<monostate, T&>`, not `variant<const monostate&, T&>`.
`expected<void, E&>` already has this shape.
Writing `const monostate&` as an alternative stays legal; it is not what a lend produces.
The rule does not wait on P0146: a regular `void` would be one more unit, and the rule would hold for it.

**Decided by.** Steve Downey, 12 December 2026, choosing it over lending a unit as a reference like any other alternative and over waiting for P0146.
The author's points, in the author's terms:

- "I wish we could wait for C, but that would be waiting for Godot."
- There is still no fundamental agreement from EWG that the library needs it.

**Why, as the agent put it and the author chose.** A lent unit as a reference is a handle with an address and no information: it has a term, can dangle, and protects nothing.
The refusal of [temporary-refusal](#temporary-refusal) is decided on the whole conversion, so a wrapper with another lent alternative is refused from an rvalue whatever its unit becomes; the over-refusal the entry first named seldom fires alone.
What the ruling settles is the shape of the lent type, where generic code computes it, which [variant-lending](#variant-lending) needs.

**Recognizing a unit.** A type counts as unit by declaration: a trait the library sets for `void`, `monostate`, `nullopt_t` and `tuple<>`, which a user's type may also set.
It is not inferred, and the list is not closed.

**Decided by.** Steve Downey, 12 December 2026, choosing a declaration over inferring unit from an empty, copyable, equality-comparable type, and over a closed list of library types.

**Why, as the agent put it and the author chose.** A wrong answer is a silent change either way: a type wrongly counted as unit loses its identity, since a copy replaces the reference; a type wrongly left out keeps a term it did not need.
Inference is wrong for an empty type whose address matters, such as a tag compared by address, and would change the lent form of function objects such as `std::less`.
A declaration states what the type's author means, as [lending-declaration](#lending-declaration) requires for lenders, and is set once by the type, as [callable-warrant](#callable-warrant)'s reasoning on ceremony asks.
A closed list would leave a user's own unit type lent as a reference, for no gain.
The trait's name is not chosen.

## variant-lending

**Question.** What are the rules for a sum whose alternative is chosen by overload resolution and can change?

**Status.** OPEN.
Nothing is built.
This entry is the input list for the proposal that extends `variant` to references.

**What is known.**

- Injection is by overload resolution over `FUN`, and the deleted-twin form does not carry over: see [refusal-form](#refusal-form).
- A lend between two `variant` types is by position, settled below under **Matching alternatives**.
- By [lending-declaration](#lending-declaration), a `variant` declares that it lends only when every alternative is lent.
  Whether an alternative is lent in a given state is known to `visit`'s callable and to no type.
  A unit alternative counts as lent here: by [lent-unit](#lent-unit) it is its own lent form, so `variant<monostate, T&>` declares that it lends.
  Decided by Steve Downey, 12 December 2026, confirming the agent's inference: "a unit type counts as lent, degenerate and trivial, but better to say it is than not."
- A change of alternative while a loan is out is one of the four lends [temporary-refusal](#temporary-refusal) accepts, and no rule on types can refuse it.
  `optional` and `expected` have the same hazard in `reset`, `emplace` and assignment of an owner, so it is not new with `variant`; `variant` has more ways to reach it and a valueless state.
- The Lean model has a union whose inactive-member read is the hazard, and no `variant`.

**Matching alternatives.** Settled 12 December 2026.
A `variant` lends by position: alternative *i* lends to alternative *i*, so `variant<A, B>` lends as `variant<A&, B&>`, and the index does not change.
No overload resolution takes part, so [refusal-form](#refusal-form)'s question does not arise for a lend, and repeated types such as `variant<int, int>` lend.
Injection by type, into a reordered or wider `variant`, is not a lend; it may be offered as an ordinary conversion between `variant` types, under the rules conversions follow.

**Decided by.** Steve Downey, 12 December 2026, choosing position over injection by type.

**Why, as the agent put it and the author chose.** A lend is a view of the same sum and not a conversion into another one; the model's `(A + B)& = A& + B&` is positional.
By type, the index can change, repeated types are ambiguous, and each injection has to answer the refusal question with `FUN` overloads.

**Worked through** in [`variant.md`](variant.md), one question per section, on 11 December 2026.

**Sources.** The model document, [`variant`][md-variant] and the open point of the same name.
The rules document, [Checking another type against this][rd-checking], step 7.

## reference-read-accounting

**Question.** Is a reference read from a handle a name of the loan in its own right, or an action of the handle?

**Status.** OPEN.
It waits on the ledger's author.

**The case.** To the warrant it is another name of the loan, good after the handle it came from is gone.
To the ledger it is an action of the handle, so a read through it after the handle ends is refused, though the run is defined.
Counting the reference as a name of its own would make it a copy, and for a mutable loan a copy duplicates a right.

**Standing.** `loaded_read_outlives_its_name` in [`LoanTerm.lean`][lean-loanterm] is the disagreement as a theorem.

**Sources.** The model document, [The accounting][md-accounting].
The Lean model, [loan-ledger][od-ledger] and [loan-term][od-loanterm].

**Check.** Nothing in a type.
The warrant is the rule the catalogue follows; the ledger is a second checker that nothing else rests on.

## literal-reference-cases

**Question.** Which rules about literal references follow from no account of what a reference is?

**Status.** OPEN: a list exists and is not known to be complete.

**Rule.** The rebinding reference is the primitive, a pointer object with an authored read.
A literal reference is a binding and no object, and each rule the language has for one is a named exception.
A reference that extends a temporary owns it, and one of the same type bound to an lvalue does not, so whether a reference owns is not in its type.

**Standing.** proved, case by case: `Reference.Special` in [`Reference.lean`][lean-reference], `extended_reference_owns` in [`Owning.lean`][lean-owning], and the extension paths in [`Temporaries.lean`][lean-temporaries].

**Sources.** The model document, [What owns][md-owns] and the open point "The special cases of literal references".
The Lean model, [reference-special-cases][od-special].

**Sources differ.** The model document says "fourteen so far" in one place and "seventeen since 6 December 2026" in another.

**Check.** It bears on a type only where the type holds a literal reference member or returns one into a temporary.
The paths the model cannot name, subscripting, `.*`, the conditional and the comma, are where an audit has to reason by hand.

**Log.**
2026-12-27 — An agent's observation, not a ruling: a sweep of the draft for rules specific to references, in [literal-reference-sweep.md](literal-reference-sweep.md), with a probe for each candidate whose behaviour is observable.
Of forty-one candidates not already constructors of `Special`, one is a special case by the author's definition (the expansion statements of [class.temporary]/8 and /9, already named as missing), twenty-two are unclear and carry the argument both ways, and eighteen follow from the rebinding-reference account.
GCC 16 does not extend the temporaries of an enumerating expansion statement, and Clang 23 crashes on the same case.
2026-12-28 — The author ruled on the twenty-two unclear candidates, by interview: six become constructors of `Special`, which with the expansion statements makes seven; three widen `convertedTemporary` or `forwardingReference`; nine follow from the account; four are not list items.
The rulings are in [literal-reference-sweep.md](literal-reference-sweep.md#the-authors-rulings-28-december-2026).
The list is still not known to be complete: coroutine reference parameters and the conditional operator were not swept, and nothing is built.

2026-12-29 — The rulings are built in `overload`, pull request 48, merged as `bd0fe7f`: seven new constructors of `Special` and two widened descriptions.
The status stays OPEN until the author closes it.

2026-12-29 — `overload` pull request 49, merged as `834e9e0`, adds fourteen differential cases for the special cases, every new constructor but `expansionStatementTemporaries`.
GCC 16 and Clang 23 agree with all fourteen; Clang 17 to 21 accept a reference bound through a null pointer in constant evaluation, filed as a compiler disagreement in `overload/docs/findings.md`.

## place-reuse

**Question.** What does a handle refer to when the storage it points to holds a different object than it did?

**Status.** DEFERRED, at the author's direction of 4 December 2026: not to be worked on yet, and not to be forgotten.

**Sources.** The model document, [State and time][md-state] and the open point "A place reused".

## borrowed-iteration

**Question.** When may an iterator, or a range made from a wrapper, outlive the wrapper it came from?

**Status.** OPEN.
No source states a rule.

**Standing.** unstated.
The Lean model names `enable_borrowed_range` as a lending declaration and has no iterators.

**What the libraries do.**

- `optional<T&>` specializes `enable_borrowed_range`, and its iterators hold a `T*`; the justification is one comment in the header.
- `transcode`'s `decode_view` and `encode_view` are borrowed when their base is, and their iterators hold `current_`, `end_` and a copy of the codec, with no pointer back into the view.
  That is sound only while every codec is self-contained.
  Its iconv views once kept a caller's `span` buffer under a precondition written in prose.
  Since the ruling of 16 December 2026 in [mutable-loan-sharing](#mutable-loan-sharing), each iterator owns its output buffer, sized by a template parameter, and the views declare nothing for `enable_borrowed_range`.
- `fingertree`'s iterator keeps its tree alive by a count: [shared-owner-lending](#shared-owner-lending).

**What a rule would say.** Probably that a borrowed range is the first fact of [lender-warrant](#lender-warrant) asked of the range and its iterators.
By [lending-declaration](#lending-declaration), `enable_borrowed_range` is then the range type's one declaration, for the read that yields iterators.
The first sentence is a proposal of this draft and is in no source.

**Log.**
2026-12-27 — Probed, GCC 16 and Clang 23, both with ASan and UBSan; the agent's observation, not a ruling.
"Borrowed" below is what `ranges::find` on an rvalue returns, checked by `static_assert`; "kept" is `begin()` of an rvalue held past the full-expression and then used.

| Case | Declared borrowed | `find` on an rvalue | ASan |
|---|---|---|---|
| `optional<T&>`, beman and libstdc++ 16, referent alive | yes | iterator | clean, also for `begin()` and `end()` kept |
| `optional<T&>`, built from a temporary referent | — | ill-formed: the constructor is deleted, all three libraries | — |
| `optional<T&>`, referent a temporary's member reached through a function | yes | iterator | stack-use-after-scope |
| `optional<T>`, beman and libstdc++ 16 | no | `dangling` | kept: stack-use-after-scope |
| `std::optional`, libc++ with Clang 23 | — | ill-formed: no range support, for `T&` or `T` | — |
| beman `expected<T&, E>` and `expected<T, E>` | — | not ranges | — |
| `decode_view`, UTF-8 and single-byte, over `string_view` | yes | iterator, advanced to the end after the view is gone | clean |
| `decode_view` over a `string` rvalue (`owning_view`) | no | `dangling` | kept: heap-use-after-free |
| `encode_view` over `u32string_view` | yes | iterator, advanced to the end | clean |
| `encode_view` over a `u32string` rvalue | no | `dangling` | kept: heap-use-after-free |
| iconv view over `string_view` | no | `dangling` | kept and advanced 4096 bytes: clean |
| iconv view over a `string` rvalue | no | `dangling` | kept: heap-use-after-free |
| `fingertree`, vendored in `typeclass/include` | no | `dangling` | kept: clean |
| `fingertree`, a reference read from a temporary iterator of a temporary tree | no | — | heap-use-after-free |

Where a library declares a type borrowed, ASan agrees in every case whose referent is alive.
The `optional<T&>` case that fails is one where the referent died, which [lender-warrant](#lender-warrant) does not certify.
Neither optional guards `begin()` on an owning rvalue: it is not ref-qualified, so the iterator of a temporary `optional<T>` is kept without a diagnostic.
`transcode` agrees with itself: its views are borrowed when the base is, and its iterators copy the codec, so none reaches into the view.
The iconv view declares nothing, yet its iterator over a borrowed base outlives the view cleanly: it owns its conversion descriptor and its output buffer.
Its declaration is more conservative than its iterator.
The `fingertree` iterator keeps the tree alive by a count on a copy of it, so it outlives the tree; a reference read from an rvalue iterator does not outlive the iterator.
That is [shared-owner-lending](#shared-owner-lending) one level down: the iterator owns when it is the last.
This entry's account of the iconv views is out of date.
Since this workspace's commit `cb1a08761`, "Give each iconv iterator its own output buffer", there is no caller's `span`, and [iconv-shared-buffer](probes/iconv-shared-buffer.cpp) is ill-formed on both compilers.
2026-12-27 — The iconv paragraph above is brought up to the ruling of 16 December 2026, and `run.sh` no longer runs `iconv-shared-buffer`, which is kept as the record of the interface before the fix.
Probes: [optional](probes/borrowed-iteration-optional.cpp), [expected](probes/borrowed-iteration-expected.cpp), [transcode](probes/borrowed-iteration-transcode.cpp), [iconv](probes/borrowed-iteration-iconv.cpp), [fingertree](probes/borrowed-iteration-fingertree.cpp).

## resource-holding

**Question.** What does an object hold when it uses a resource, a memory resource or an execution context, and what do Own, Give and Lend do to it?

**Status.** OPEN.
Raised by the author, 17 December 2026: allocators, and possibly other resource-handling types, need to be addressed more formally in the model, and the gap may need a second example, perhaps a thread or a scheduler.
What follows is a proposal of this draft and is in no source.

**The case.** In [operation-table](#operation-table) only a Lend can be refused, and a Give is a move of something the source owns.
A `pmr::string` given out of the scope of its arena dangles, and there is no reference in the program and no lent alternative for [temporary-refusal](#temporary-refusal) to ask about.
The string owns its characters by [owning-definition](#owning-definition), since its destructor ends them, and the storage they are in belongs to the arena.

**Proposal.** An object that uses a resource holds two things, and an allocator-aware string hides the difference by holding both.

- A **name** for the resource.
  It is lent, it is copied freely, and all it needs is that the resource is still there.
  A `polymorphic_allocator` is a name, and so is a scheduler: each is a handle with one lent alternative and no empty state, and each meets the three facts of [lender-warrant](#lender-warrant).
- A **debt** to the resource: a block to give back, work to complete.
  It has one holder, and is settled once, with the resource it is owed to or one equal to it.

| Holds | Examples | Copy | Move | Assign |
|---|---|---|---|---|
| a name, no debt | `polymorphic_allocator`, a scheduler, the sender `schedule` returns | the same resource | the same resource | rebinds |
| one name for all its debts | `pmr::string` | new debts, so a resource has to be chosen | both move | the name stays, and the debts move only between equal resources |
| a name with each debt | `shared_ptr` from `allocate_shared`, `unique_ptr` with a stateful deleter | shared, or not available | both move | settles its own, then takes both |

What follows from it:

- **A Give can dangle.** A given value takes its debts and its name with it, and the term of the name is the resource's.
- **An Own ends the loan only where a copy has debts.** A copied string owes new blocks and has to be told a resource, and by default it is not the source's.
  A copied sender is one more name for the same run loop, and dangles as a moved one does.
- **Whether a Give moves anything is a fact of the run.** Between resources that are not equal a move assignment copies, and between equal ones it takes the block.
  Like [loan-term](#loan-term), that is in no type.
- **Assignment of a name alone rebinds**, as [assignment-meaning](#assignment-meaning) says of a handle.
  A holder with debts out may take another name only once they are settled.
  That `polymorphic_allocator` deletes assignment is a choice made for the containers that hold one, and the `scheduler` concept requires `copyable`.
- **Equality of names is a third kind**, beside the place and the value of [comparison-meaning](#comparison-meaning): two are equal when what is owed to one may be settled with the other.
- **What a resource does when it ends while owed is part of its description.** A run loop refuses, by `terminate`; a monotonic arena forgives.

**A thread is the control case.** A `jthread` is a debt with nothing to name, since what it is owed to is always there and is the only one of its kind, as the heap is for a `std::string`.
What makes a thread dangle is what its function captured, which is [callable-warrant](#callable-warrant)'s question.

**The type parameter.** The author, 17 December 2026: we have perhaps become more careful about including resource ownership as a type parameter.
A type can give the resource itself, as `std::allocator` does, and then there is no name to dangle.
It can give the kind of resource, as `polymorphic_allocator` or a run loop's scheduler does, and then it shows that there is a loan and not which resource or for how long.
Or it can give nothing, as `task_scheduler` and a `shared_ptr`'s deleter do.
`allocator_traits<A>::is_always_equal` separates the first from the second.

**Standing.** proved, on books written by hand, in [`Resource.lean`][lean-resource]: `give_out_of_arena_is_owed`, `sender_out_of_scope_is_named`, `unequal_give_is_an_own`, `name_changes_after_debts`, `scheduler_rebinds`, `work_is_settled_first`; and of every state of the books, `rebind_without_debts` and `finish_leaves_nothing`.
No run of the machine stands beside the entries, so the theorems say what these books do and nothing about a program.
The books are a first cut and a proposal: [resource-books][od-resource].

**Sources.** None states it.
The audit lists polymorphic allocator lifetimes as [not covered](audit.md#not-covered).
P2047R7, an allocator-aware `optional`, keeps the allocator beside the sum for the reason [assignment-meaning](#assignment-meaning) gives for rebinding: otherwise what an assignment does depends on whether the target is engaged.

**Observed.** [`probes/resource-holding.cpp`](probes/resource-holding.cpp), on GCC 16.2.1 and Clang 23 under the sanitizers, 20 December 2026.
A `pmr::string` given out of the scope of its arena is a heap-use-after-free, and copied out it is on the default resource and reads.
Move-assigned between resources that are not equal it keeps its resource and does not take the block, and on one resource it takes it.
The scheduler's half was run outside this workspace, on 17 December 2026, against `beman.execution`, which is not a subtree here: a sender moved or copied out of the scope of its `run_loop` is a use after return, and a `run_loop` destroyed with work queued calls `terminate`.

**What would settle it.**

- Whether the split is the right one, which the author has not ruled on.
- Whether a name is an entry of the ledger or of books of its own, and the other points open in [resource-books][od-resource].
- What Lend does when the owner holds a name: a handle on an allocator-aware object then depends on two terms, the object's and its resource's.
- Whether an owning wrapper keeps its name beside the sum, as P2047 does, or inside it, as `std::optional<pmr::string>` does.
- Whether a wrapper with a lent alternative may ever hold a name.
  The author's account, 17 December 2026: propagation does not apply to `optional<T&>`, which is a restricted pointer as well as a range and a value type, and turning a reference type into an owner for the sake of allocator coherence would change what code means in an allocator context.

**Check.** For a type that takes an allocator, a scheduler or a deleter: which of a name and a debt it holds, and what its copy, its move and its assignment do to each.
For a conversion that makes an owner from a handle: that the new owner's resource is the default or the one it was told, and never the referent's.

**Log.**
2026-12-17 — Raised by the author.
2026-12-18 — Entered as open, with the books in the Lean model.
2026-12-20 — The probe added and run.

## fixed-result-side

**Question.** When an operation fixes one side of its result as a reference, may the callback point that side into the side the rvalue owns?

**Status.** DECIDED, 23 December 2026.

**Decided by.** The author, 23 December 2026, in an interview: by the ruling in [reference-result-wrapping](#reference-result-wrapping) that the monadic operations state the callable's obligation and do not refuse, and by the answer that the three cases close as accepted.

**Decision.** Accepted, as the entry recommended.
It is an instance of the callable's obligation, and the one with no other spelling, since the operation fixes the type of the result.
The probe stays as the example of the obligation.
Raised 21 December 2026, and by [expected-open-cases](../resync.md#expected-open-cases) left open while `expected` was reconciled with its `main`.

**The case.** `or_else` must return an `expected` with the same value type, and `and_then` one with the same error type.
When that type is a reference, the callback's result has a reference side whatever it does.
On an rvalue `expected<const S&, S>`, `or_else` hands the callback the owned error, and the callback returns `expected<const S&, int>` referring to it.
On an rvalue `expected<S, const S&>`, `and_then` does the same with the owned value and the error side.
Both are a stack-use-after-scope under AddressSanitizer, on GCC 16 and Clang 23, 22 December 2026.
Probe: `result-side-loans`, cases 1 and 2.

**What is there today.** Accepted, by the library's `main` and by the workspace.
[value-result-lender](#value-result-lender) tests the side the callback may change: `lends-error` for `or_else`, `lends` for `and_then`.
The fixed side is not tested, because every call has it.

**Why it is not simply refused.** Refusing a result that lends on either side would refuse every `or_else` on an rvalue `expected<T&, E>` with an owned error, the one that returns a reference to a global included.
The types cannot tell the two calls apart.

**Recommendation, the agent's, unconfirmed.** Accept it, and document it as the caller's to keep, as [reference-result-wrapping](#reference-result-wrapping) records the opposite cost: there a safe call is refused, here an unsafe one is kept.

**Log.**
2026-12-21 — Found while checking a reader's note on `or_else`, with a table of the four monadic operations against eight input shapes.
2026-12-22 — Entered as open, with the probe.
2026-12-23 — Decided: accepted, with the obligation stated.

## wrapped-lender-result

**Question.** Does a lender inside the `expected` a callback returns make that result one that lends?

**Status.** DECIDED, 23 December 2026.

**Decided by.** The author, 23 December 2026, in an interview: by the ruling in [reference-result-wrapping](#reference-result-wrapping) that the monadic operations state the callable's obligation and do not refuse, and by the answer that the three cases close as accepted.

**Decision.** Accepted, against the entry's recommendation to refuse.
The question was whether a lender inside a returned `expected` makes the result one that the operation refuses, and no result is refused now.
`transform` and `transform_error` accept the same view returned bare, so the member operations agree with each other again.
The probe stays as the example of the obligation.

**The case.** `and_then` and `or_else` return what the callback returns, an `expected`.
By [value-result-lender](#value-result-lender) that result is refused from an rvalue owner when it is `expected<U&, E>`, or `expected<T, G&>` on the error side.
An `expected<string_view, int>` or `expected<int, string_view>` holds a loan as well, and is not refused.
`or_else` on an rvalue `expected<int, S>` returning `expected<int, string_view>` into the error, and `and_then` on an rvalue `expected<S, int>` returning `expected<string_view, int>` into the value, are each a heap-use-after-free on GCC 16 and Clang 23, 22 December 2026.
Probe: `result-side-loans`, cases 3 and 4.

**What is there today.** Accepted by both copies.
`transform` and `transform_error` refuse the same view when it is returned bare, so the member operations disagree with each other.
The input side already looks through the wrapper: an rvalue `expected<string_view, int>` counts as an owner of a lender.
`steve-downey/expected` issue 41 holds the same question for `and_then`.

**Recommendation, the agent's, unconfirmed.** Refuse it: a result `expected<V, G>` lends when `V` does, and lends on its error side when `G` does, so that the result side looks through the wrapper as the input side does.

**Log.**
2026-12-21 — Found with the same table.
2026-12-22 — Entered as open, with the probe.
2026-12-23 — Decided: accepted, with the obligation stated.

## owned-lender-reference

**Question.** From an rvalue that owns a lender, is a reference result kept?

**Status.** DECIDED, 23 December 2026.

**Decided by.** The author, 23 December 2026, in an interview: by the ruling in [reference-result-wrapping](#reference-result-wrapping) that the monadic operations state the callable's obligation and do not refuse, and by the answer that the three cases close as accepted.

**Decision.** Accepted, against the entry's recommendation to refuse a reference result from an owned lender.
It is the highest of these cases on the author's scale, unsafe whenever the result is kept and with another spelling on hand, and it is accepted with the rest because the operation cannot tell a reference to the owned view from a reference to anything else.
The probe stays as the example of the obligation.

**The case.** An rvalue `expected<string_view, int>` owns a `string_view` and does not own what it views.
[value-result-lender](#value-result-lender) lets a result that keeps a loan through, because the element lends.
That is right for a `string_view` returned by value, which views the characters.
It is wrong for a `const string_view&` returned to the callback's own argument, which refers to the view object inside the temporary `expected`.
It is a stack-use-after-scope on GCC 16 and Clang 23, 22 December 2026.
Probe: `result-side-loans`, case 5.

**What is there today.** The workspace accepts it.
The library's `main` refused it until the reconcile, since it refused every reference result from an rvalue that is not `expected<T&, E>`.
So the reconcile, by [conflict-authority](../resync.md#conflict-authority), let a dangling call through that `main` had stopped.

**Recommendation, the agent's, unconfirmed.** A reference result is kept only from an element that is a reference; from an owned lender a value result that lends is kept and a reference result is refused.
In the header that is one more term in `may-keep-from-rvalue`: whether the result is a reference.

**Log.**
2026-12-21 — Found with the same table, where the cell had first been marked safe.
2026-12-22 — Entered as open, with the probe.
2026-12-23 — Decided: accepted, with the obligation stated.

## reference-product-element

**Question.** Is a product of references an element that lends?

**Status.** CLOSED as outside the catalogue, 25 December 2026.
Kept open by the author on 23 December 2026, when the three entries beside it were decided.

**Decision.** A product of references is outside the catalogue, as [alternative-kinds](#alternative-kinds) already puts it.
It is not ruled a lender, and no library here declares one.
The reader's reading, that a product of references is a reference to a product, is noted as consistent with the model; the catalogue does not adopt it as a rule.

**Decided by.** Steve Downey, 25 December 2026, in an interview.
Since that day nothing refuses a result from a monadic operation, so the question now bears only on the refusals that stand, at a fallback and a conversion: whether a `tuple<T&...>` counts as a lender there.
[alternative-kinds](#alternative-kinds) puts a product such as `tuple<T&...>` outside the catalogue.

**The case.** A reader of the pattern took "a product of references is a reference to a product" to mean that an rvalue wrapper over `tuple<S&>` is a handle, so a callback handed `S&` out of it may return a reference.
Nothing dangles in that call: the `S` is not the wrapper's.
`transform` on an rvalue `expected<tuple<S&>, int>` returning `S&` is ill-formed today, since `tuple` declares nothing.
Probe: `result-side-loans`, case 6.

**What a rule would need.** Every element a reference, since one owned element is enough to dangle.
The callback handed the elements and not the product: handed the product, it can return a reference to the tuple object, which is the wrapper's and expires, the hole of [owned-lender-reference](#owned-lender-reference).
And the same type counting as a lender when it is the result, by [lending-declaration](#lending-declaration), where a type declares once.

**Recommendation.** None was made.
It was the author's to rule on, and no library here holds a product.

**Log.**
2026-12-21 — Asked in a reader's note.
2026-12-22 — Entered as open, with the probe.
2026-12-23 — Kept open by the author; its scope is now the refusals at a fallback and a conversion.
2026-12-23 — `transform` on an rvalue `expected<tuple<S&>, int>` returning `S&` now compiles and runs clean (`result-side-loans`, case 6), since no result is refused.
2026-12-25 — Closed by the author as outside the catalogue; the reader's reading is noted as consistent with the model.
At a fallback or a conversion, where the refusals stand, a `tuple<T&...>` does not count as a lender, since it declares nothing.

## composition-operand-loan

**Question.** When an operation binds a temporary it made itself, may the function it applies return a result that refers into that temporary?

**Status.** SETTLED, 25 December 2026.

**Decision.** `kleisli` keeps its refusal.

**Decided by.** Steve Downey, 25 December 2026, in an interview, choosing the first of three options.

**The case.** `kleisli(f, g)` in `typeclass` returns a function that calls `bind(f(x), g)`.
The operand of that `bind` is the result of `f`, a temporary that ends inside the composition's call operator.
A `g` that returns an `optional<T&>` or a `string_view` into its argument gives a result that is dead before the caller has it.
`kleisli` refuses it, by the test `fmap` and `bind` used until 23 December 2026.
Refusal test: `typeclass/tests/beman/transpose/fail/kleisli_handle_rvalue.test.cpp`.

**Why it was not decided with the rest.** The ruling of 23 December 2026 in [reference-result-wrapping](#reference-result-wrapping) named `fmap` and `bind`.
Its obligation is one the caller can meet: use the result before the operand is destroyed, within the full-expression.
Here the caller never holds the operand and has no expression in which to use the result, so a result into the argument is unsafe always, not when kept.
What a ruling for `kleisli` has in common with the other is the ground for withdrawing: a `g` whose result refers to something else is refused too, though it is sound.

**Why.** The agent's recommendation, which the author chose without adding a reason.
It is the "always unsafe when it is into the argument" end of the author's scale, and the other spelling is on hand: bind `f`'s result as an lvalue and call `bind`.

**The cost.** A `g` whose result refers to something other than its argument, such as a global table, is refused, though it is sound.

**Not chosen, recorded for later.** The other two options put to the author.
Withdrawing the refusal and stating the obligation, as for `fmap` and `bind`, would document a dangle no caller can avoid.
Refusing only for an eager monad would be the precise rule, by the agent's reading, unconfirmed: under [deferred-continuation](#deferred-continuation) a deferred `bind` moves its rvalue operand into its result, so a result into `f`'s output lives as long as the composition's result does.
`typeclass` has no declaration for a monad whose `bind` runs the continuation before it returns, so that refinement waits until a deferred monad needs it.

**Log.**
2026-12-23 — Entered as open when `fmap` and `bind` stopped refusing and `kleisli` was left as it was.
2026-12-25 — Decided: the refusal stays.

## What no source states

Found while assembling the entries, and not yet entries of their own because nothing says what the rule would be.

- `swap` between a handle and an owner state of the same wrapper, and its exception guarantee.
- Hashing: whether a handle hashes its referent, to agree with [comparison-meaning](#comparison-meaning).
- Conversion between wrapper families, `optional<T&>` to `expected<T&, E>`.
  The typeclass decisions rule that families are adapted and never converted; no document says so for the libraries themselves.
- A handle that is null or disengaged, as a state of the warrant.
  The Lean model has it only as a null pointer in an invariant.
- Constant evaluation, where a dangling read is diagnosed and the rules could be checked by the compiler.

[hz]: ../conformance/hazards/README.md
[md-sum]: ../expected/docs/own-lend-give.md#the-sum-reading
[md-three]: ../expected/docs/own-lend-give.md#three-operations
[md-accessor]: ../expected/docs/own-lend-give.md#one-mechanism-ask-the-accessor
[md-language]: ../expected/docs/own-lend-give.md#what-the-language-can-say
[md-warrant]: ../expected/docs/own-lend-give.md#what-a-lender-warrants
[md-owns]: ../expected/docs/own-lend-give.md#what-owns
[md-two]: ../expected/docs/own-lend-give.md#two-facts-kept-apart
[md-grant]: ../expected/docs/own-lend-give.md#a-lender-passes-on-only-what-it-was-granted
[md-accounting]: ../expected/docs/own-lend-give.md#the-accounting
[md-lean]: ../expected/docs/own-lend-give.md#what-the-lean-model-says-of-it
[md-places]: ../expected/docs/own-lend-give.md#values-and-places
[md-state]: ../expected/docs/own-lend-give.md#state-and-time
[md-bias]: ../expected/docs/own-lend-give.md#the-bias-and-the-injection
[md-exit]: ../expected/docs/own-lend-give.md#the-exit-by-exception
[md-unit]: ../expected/docs/own-lend-give.md#unit
[md-sums]: ../expected/docs/own-lend-give.md#sums-and-products
[md-variant]: ../expected/docs/own-lend-give.md#variant
[md-typeclass]: ../expected/docs/own-lend-give.md#for-a-typeclass
[md-appendix]: ../expected/docs/own-lend-give.md#appendix-the-stolen-referent
[rd-vocab]: ../expected/docs/reference-semantics.md#vocabulary
[rd-r1]: ../expected/docs/reference-semantics.md#r1-it-is-a-handle
[rd-r2]: ../expected/docs/reference-semantics.md#r2-access-is-shallow-in-const-and-in-value-category
[rd-r3]: ../expected/docs/reference-semantics.md#r3-no-referent-is-a-temporary
[rd-r4]: ../expected/docs/reference-semantics.md#r4-a-lent-alternative-may-borrow
[rd-r5]: ../expected/docs/reference-semantics.md#r5-only-an-owner-gives
[rd-r6]: ../expected/docs/reference-semantics.md#r6-what-only-stores-a-pointer-cannot-throw
[rd-r7]: ../expected/docs/reference-semantics.md#r7-everything-not-about-reference-ness-is-the-owning-templates
[rd-r8]: ../expected/docs/reference-semantics.md#r8-the-referent-is-a-non-array-object-type
[rd-r9]: ../expected/docs/reference-semantics.md#r9-what-leaves-by-exception-is-owned
[rd-r10]: ../expected/docs/reference-semantics.md#r10-an-injection-forwards-its-payload
[rd-derived]: ../expected/docs/reference-semantics.md#what-is-derived-and-not-a-rule
[rd-checking]: ../expected/docs/reference-semantics.md#checking-another-type-against-this
[pd-problem]: ../typeclass/docs/rebinding-reference-pattern.md#problem
[pd-forces]: ../typeclass/docs/rebinding-reference-pattern.md#forces
[pd-solution]: ../typeclass/docs/rebinding-reference-pattern.md#solution
[pd-open]: ../typeclass/docs/rebinding-reference-pattern.md#what-is-not-settled
[tp-model]: ../typeclass/docs/coordination/reference-semantics-plan.md#the-model
[tp-shallow]: ../typeclass/docs/coordination/reference-semantics-plan.md#shallow-move
[td-family]: ../typeclass/docs/transpose/decisions.md#context-family-keying
[td-focus]: ../typeclass/docs/transpose/decisions.md#instance-focus-selection
[td-constness]: ../typeclass/docs/transpose/decisions.md#reference-operand-constness
[td-wrapping]: ../typeclass/docs/transpose/decisions.md#reference-result-wrapping
[td-grade]: ../typeclass/docs/transpose/decisions.md#reference-error-grade
[td-rules]: ../typeclass/docs/transpose/decisions.md#rebinding-reference-rules
[od-owning]: ../overload/docs/decisions.md#owning-definition
[od-pointer]: ../overload/docs/decisions.md#pointer-members
[od-side]: ../overload/docs/decisions.md#lending-side
[od-proxy]: ../overload/docs/decisions.md#lending-proxy
[od-declaration]: ../overload/docs/decisions.md#lending-declaration
[od-ledger]: ../overload/docs/decisions.md#loan-ledger
[od-loanterm]: ../overload/docs/decisions.md#loan-term
[od-shared]: ../overload/docs/decisions.md#shared-owners
[od-resource]: ../overload/docs/decisions.md#resource-books
[od-special]: ../overload/docs/decisions.md#reference-special-cases
[od-obligations]: ../overload/docs/obligations.md
[lean-owning]: ../overload/Overload/Lending/Owning.lean
[lean-warrant]: ../overload/Overload/Lending/Warrant.lean
[lean-proxy]: ../overload/Overload/Lending/Proxy.lean
[lean-ledger]: ../overload/Overload/Lending/Ledger.lean
[lean-loanterm]: ../overload/Overload/Lending/LoanTerm.lean
[lean-shared]: ../overload/Overload/Lending/Shared.lean
[lean-sum]: ../overload/Overload/Lending/Sum.lean
[lean-everyrun]: ../overload/Overload/Lending/EveryRun.lean
[lean-resource]: ../overload/Overload/Lending/Resource.lean
[lean-reference]: ../overload/Overload/Object/Reference.lean
[lean-temporaries]: ../overload/Overload/Object/Temporaries.lean
