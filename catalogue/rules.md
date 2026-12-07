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
Whether its `borrowed_nullable` requirement covers that case is the audit's first question there.
Every paper's sentence about dangling, against "a proxy that errs both ways".

**Not to repeat.** `optional<T&>` falls back to a polyfill for the trait whose own comment calls it not exhaustive, and one constructor tests the forwarded type and then converts from an lvalue.

## refusal-form

**Question.** How is a refusal written: as a deleted overload, or as a candidate that is not there?

**Status.** SETTLED for `optional` and `expected`.
OPEN for `variant`.

**Rule.** A deleted overload, so that a worse candidate cannot win and the refusal is diagnosed.
One overload per value category of the source, each with a deleted twin.
The `const W&&` overload cannot be left out: without it a `const` rvalue owner binds to the `const W&` constructor and lends from an object about to go.

**Standing.** chosen, as `optional<T&>` and `std::tuple` write it.

**Sources.** The rules document, [R3][rd-r3] and [R4][rd-r4].
The model document, [What the language can say][md-language].
The pattern document, [rule 2][pd-solution].

**Sources differ.** The model document's [`variant`][md-variant] section says R3's deleted twin has to be added to `FUN`.
`steve-downey/expected` pull request 31, not in this snapshot, shows by probe that a deleted twin in `FUN` makes the call ambiguous, and that the candidate has to leave `FUN` instead.
So the deleted-twin form is a mechanism for a type with a fixed position per alternative, and D4280 does not yet say so.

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

**Rule.** Three facts, for every value of the type and for the read that is declared to lend.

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

**Status.** OPEN.
Raised for the author's ruling on 7 December 2026.

**What the sources agree on.** Lending has to be declared, because the first fact of [lender-warrant](#lender-warrant) cannot be observed.
Lending is in truth a property of one read: `expected<T&, E>` lends its value and owns its error, and `expected<T, E&>` the reverse.
The model document says the warrant is made per alternative.
The pattern document says "a read, not a type".
The Lean model defines the warrant for a wrapper type and one of its reads.

**Where they part.**

- *The template argument.*
  A wrapper that spells an alternative `X&` has declared that side lent.
  This is per alternative, it is what [temporary-refusal](#temporary-refusal) reads, and it is available only to code that can name the wrapper's arguments.
  `expected` uses it for both sides, by its plan's decision `borrow-error`.
- *A trait.*
  `enable_borrowed_range`, and P4270's `enable_borrowed_nullable`.
  One fact per type, about one read, `*w`.
  For `expected<T&, E>` it is silent on `error()`.
  It is all a consumer has that knows a wrapper only through `*` and `bool`.
- *The pattern document's rule 10.*
  One declaration per type, for its main read, mirroring the trait, "since there is nowhere to put a second"; a reference argument on another side says that side lends.
  The typeclass decisions add that each focus of an instance has its own lending fact ([instance-focus-selection][td-focus]), which is per read again, carried by the instance and not by the type.

The first two are in the model document.
The third is a record of the typeclass work, and so is `expected`'s `borrow-error`; by the [order of trust](README.md#which-source-is-trusted) they are positions to test and not constraints on the ruling.

So there are three carriers, the argument, the trait and the instance, and no statement of how they relate.
None of these is a contradiction in what lending is.
It is a gap in what a declaration is.

**What a ruling has to say.**

1. Whether the catalogue's unit is the read, with the trait defined as "the declaration for the read `*w`", or the type, with other sides handled as exceptions.
2. Whether a reference template argument is a declaration on its own, or only evidence a trait specialization is expected to agree with.
   Today `enable_borrowed_nullable` is specialized by hand for `optional<T&>` and `expected<T&, E>`, so the two can disagree.
3. What a consumer may do with a read no carrier speaks for, such as `error()` seen through the trait.
   [lending-default](#lending-default) says: let no reference out.
4. Whether a declaration can be true of some states of a type and not others.
   [shared-owner-lending](#shared-owner-lending) shows a type for which it is.

**What waits on it.** The row for every type in the audit matrix: what its declaration is and where it is found.
The reconciliation of `free_value_or`'s `borrowed_nullable` with `expected`'s per-side rule.
The typeclass instances' lending fact, and the decision [rebinding-reference-rules][td-rules], which is still open there.
Whether the Lean model's `Lending.warrant` needs a second argument for the read where it now has the type's one read.

**Sources.** The model document, [Two facts, kept apart][md-two].
The pattern document, [Forces][pd-forces], "A read, not a type", and [rule 10][pd-solution].
The typeclass decisions, [context-family-keying][td-family] and [instance-focus-selection][td-focus].
The Lean model, the design of phase 17, "The warrant is three predicates on runs".

**Log.**
2026-12-07 — Raised.
An earlier summary in the review called this a disagreement between a per-read pattern document and a per-type model.
Read closely the model is per alternative too; what differs is the carrier.
2026-12-07 — The author's order of trust puts the Lean model and the model document above the library records.
So the ruling starts from the warrant as the Lean model has it, for a type and one of its reads, and the instance as a carrier becomes part of [callable-warrant](#callable-warrant) and not a third answer here.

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
That nothing checks the converse either: an opted-in type whose `operator*() &&` returned `X&&` would be moved from.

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
What the consumer hands a callable, and what it does with what comes back, is [callable-warrant](#callable-warrant).

## callable-warrant

**Question.** What does the author of a function handed to a typeclass operation warrant about the reference arguments it is given and the references it returns?

**Status.** OPEN.
Raised on 7 December 2026 from the author's account of where the typeclass algorithms stand.
No source states it.

**The setting.** The typeclass algorithms come from a value-semantic model, as Ranges does, and have expectations of the contexts they operate on.
The functions they accept are open extension points written in ordinary C++: they may take a parameter by reference, keep it, move from it, or return a reference.
The algorithm cannot see which.
So, as with [lender-warrant](#lender-warrant), the rule is not something the algorithm enforces.
It is a set of facts the function's author certifies, and if one is false, what breaks is that author's fault and not the algorithm's.
The Standard already reads a semantic requirement this way ([res.on.requirements]/2), and the Lean model's plan left the door open for it: the typeclass side "may import [the lending side] later, when a functor is asked what it does with a reference argument".

**What the entry has to state.** This list is the draft's proposal for the questions, not for the answers.

1. *What the algorithm hands over.*
   By [consumer-conduct](#consumer-conduct) it reads the context whole and passes what the read yields: an lvalue from a lender in any category, an rvalue only from an owner on its way out.
   That half is the algorithm's to keep, and the stolen referent is what breaking it looks like ([owner-conversion](#owner-conversion)).
2. *What the function may do with a reference argument.*
   Whether it may keep it past the call.
   By [lending-default](#lending-default) the answer for an argument read from an undeclared context is no.
   Whether an rvalue argument may be moved from is already answered by its type.
3. *What a returned reference may refer to.*
   The argument's referent, in which case its term is the argument's; something that outlives the operation; never a local or a by-value parameter.
   Which of the first two it is cannot be observed from the function's type, which is the lender's first fact over again.
4. *What the algorithm may do with a returned reference.*
   Decay it, which needs nothing from the function and costs a copy, or keep it, which rests on item 3 and on the term of the context it was read from.
   That choice is [reference-result-wrapping](#reference-result-wrapping).
5. *Whether the warrant is declared or assumed.*
   A lender declares; a callable has nowhere to declare today.
   If it is assumed, the default has to be the one that needs no warrant.

**What is recorded.** The typeclass decisions [reference-operand-constness][td-constness], that the function receives `T&` and that owning is detected from `*as_const(o)` and `*move(o)`, and [reference-result-wrapping][td-wrapping], that `invoke`, `fmap` and `pure` decay.
Both are library records.
The second is the default that needs no warrant, which is a point in its favour that its own entry does not make.
The first detects owning by observation, and [lending-default](#lending-default) says a read that looks like an lvalue has declared nothing; what it is used to conclude needs checking against that.

**Standing.** Once stated, warranted.
The Lean model has `Semantic` requirements and `#owes` for exactly this kind of fact, and no callable with a reference parameter yet.

**Sources.** The author, 7 December 2026.
The Lean model, the design of phase 17, "Two layers, and a third side", and [lending-side][od-side].
The model document, [For a typeclass][md-typeclass].

**Check.** Every operation in `typeclass` that takes a function: what category it passes, and what it does with a reference result.
Every derived operation that wraps the user's function in a closure of its own, since the closure is a second function with the same questions.

**Log.**
2026-12-07 — Raised.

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
In `expected`, construction of a lent error from `unexpect` is not `noexcept`, recorded as pending.
The typeclass plan's comparison of the two libraries found rebinding not `noexcept` in `expected` where it is in `optional`.

**Not to repeat.** Four converting constructors of `optional<T&>` are specified `noexcept(noexcept(is_nothrow_...))`, which is always true.
The value is the right one for a pointer store; the spelling is a wording defect to report, not a behaviour to change.

## owning-template-remainder

**Question.** Where does everything not about reference-ness come from?

**Status.** RECORDED.
It rests on the rules document alone; the model neither states nor checks it.

**Rule.** Equality, the monadic signatures, `swap`'s constraints and the observers' Mandates are the owning template's, with the rules here applied and nothing added or dropped.

**Standing.** chosen.

**Sources.** The rules document, [R7][rd-r7].

**Check.** A diff of each reference specialization's declarations against the primary's.
In `expected`, `unexpected<E&>::operator==` uses Mandates where the reference specializations use constraints, and the typeclass plan found an unconstrained `operator==`.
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

## value-result-lender

**Question.** When an operation returns by value and the value is itself a handle, has the loan ended?

**Status.** OPEN.

**The case.** A value-returning observer returns a value, and that copy is taken to end the loan.
It does not when what is copied out is a handle.
`value_or(optional<string>, string_view)` returns a `string_view` by value into a `string` that is on its way out.
The trait does not see it, for the reason it does not see a conversion that returns a reference into its source.
It is the fourth of the lends [temporary-refusal](#temporary-refusal) accepts, the handle returned by value, and the lending declaration is true of it.

**What is there today.** `free_value_or` refuses an rvalue owning nullable in `value_or` and `or_invoke` unless the result type is the nullable's own value type.
`or_construct` appears to have no such guard; that is read from the code and not yet compiled.
`expected<T&, E>::value_or` returns `remove_cv_t<T>` from one `const` overload, and `optional<T&>::value_or` returns `decay_t<T>`.

**Sources.** The model document, the open point "A value result that is itself a lender".
The pattern document, [rule 7][pd-solution].
`steve-downey/free_value_or` issue 14.

**What would settle it.** Whether the declaration of [lending-declaration](#lending-declaration), asked of the result type, is enough to refuse it, or whether the rule has to be on the pair of the source's category and the result type, as `free_value_or` has it.

## reference-result-wrapping

**Question.** When a callable given to `transform` or `fmap` returns an lvalue reference, is the result a wrapper over the reference or over a value?

**Status.** OPEN: the sources give different answers for different operations, and none states the rule that separates them.

**The answers.**

- The pattern document, [rule 7][pd-solution]: `transform` wraps what the callable returns, a reference included.
- D4280: a reference-returning callable gives `expected<U&, E>`, "a property of the callable".
- The typeclass decisions, [reference-result-wrapping][td-wrapping], decided 6 December 2026: `invoke`, `fmap` and `pure` decay; a reference result is available only where the caller names a reference context as the target; "`invoke` is not `transform`".
- The model document: lists it as open, "lent, or decayed by default with the lent result as a second named form".

**The hazard.** A member `transform` on an rvalue owning wrapper, with a callable that returns a reference into its argument, yields a handle into the temporary.
That is the refused cell of [operation-table](#operation-table), reached without any constructor [temporary-refusal](#temporary-refusal) guards.
The typeclass decisions measured it on `optional` and recorded it as accepted.
The primary `expected`'s rvalue `transform` and `transform_error` have the same shape.

**Trust.** Three of the four answers are library records, and the fourth, the model document's, is that it is open.
So nothing above the third tier has answered it.

**What would settle it.** [callable-warrant](#callable-warrant), since a reference result is sound exactly when what the callable returned is good for as long as the result is kept.
Then a rule for the member operation on an rvalue owner: refuse a reference result there, as the constructors would, or state it as the caller's term to keep.
For `optional` the behaviour is fixed, so the entry will carry a **Not to repeat** or a stated acceptance, whichever the ruling is.

## parameter-loan

**Question.** May a handle be made from a temporary when it is only a parameter?

**Status.** OPEN.

**The case.** [temporary-refusal](#temporary-refusal) refuses a lend from an owner on its way out.
For a parameter that lend is sound, and `string_view` and `function_ref` allow it.
The refusal protects the variable and the return value at the parameter's expense.
The author's account, 3 December 2026: the conversion is safe for one call stack and unsafe in general, so `optional<const T&>` and `expected<const T&, E>` make the caller spell it out; and what `string_view` takes from a temporary may be a loan whose term is the full-expression, which nothing in its type says.

**Standing.** `proxy_not_complete` in [`Proxy.lean`][lean-proxy] has the loan to a parameter as a refused safe run.

**Sources.** The model document, the open point "A loan to a parameter".
The rules document, [R3][rd-r3], "It is a choice".

**What would settle it.** Whether the rule is stated as a choice with a cost, or the wrappers get a second, parameter-only form.
It is the same question as [loan-term](#loan-term) asked of a signature.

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

**Status.** OPEN.
It depends on what happens to P0146.

**The case.** The model says the lent form of unit is unit.
No wrapper can say that today except by `void`, and [temporary-refusal](#temporary-refusal) refuses a harmless `const monostate&`.

**Standing.** `proxy_not_complete` has the lent unit as a refused safe run.

**Sources.** The model document, [Unit][md-unit] and the open point "A lent unit".

## variant-lending

**Question.** What are the rules for a sum whose alternative is chosen by overload resolution and can change?

**Status.** OPEN.
Nothing is built.
This entry is the input list for the proposal that extends `variant` to references.

**What is known.**

- Injection is by overload resolution over `FUN`, and the deleted-twin form does not carry over: see [refusal-form](#refusal-form).
- Whether a lend between two `variant` types is by position or by type is not settled.
- A change of alternative while a loan is out is one of the four lends [temporary-refusal](#temporary-refusal) accepts, and no rule on types can refuse it.
  `optional` and `expected` have the same hazard in `reset`, `emplace` and assignment of an owner, so it is not new with `variant`; `variant` has more ways to reach it and a valueless state.
- The Lean model has a union whose inactive-member read is the hazard, and no `variant`.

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
  Its iconv views keep a caller's `span` buffer under a precondition written in prose.
- `fingertree`'s iterator keeps its tree alive by a count: [shared-owner-lending](#shared-owner-lending).

**What a rule would say.** Probably that a borrowed range is the first fact of [lender-warrant](#lender-warrant) asked of the range and its iterators, and so that `enable_borrowed_range` is one more carrier in [lending-declaration](#lending-declaration).
That is a proposal of this draft and is in no source.

## What no source states

Found while assembling the entries, and not yet entries of their own because nothing says what the rule would be.

- `swap` between a handle and an owner state of the same wrapper, and its exception guarantee.
- Hashing: whether a handle hashes its referent, to agree with [comparison-meaning](#comparison-meaning).
- Conversion between wrapper families, `optional<T&>` to `expected<T&, E>`.
  The typeclass decisions rule that families are adapted and never converted; no document says so for the libraries themselves.
- A handle that is null or disengaged, as a state of the warrant.
  The Lean model has it only as a null pointer in an invariant.
- Constant evaluation, where a dangling read is diagnosed and the rules could be checked by the compiler.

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
[od-ledger]: ../overload/docs/decisions.md#loan-ledger
[od-loanterm]: ../overload/docs/decisions.md#loan-term
[od-shared]: ../overload/docs/decisions.md#shared-owners
[od-special]: ../overload/docs/decisions.md#reference-special-cases
[od-obligations]: ../overload/docs/obligations.md
[lean-owning]: ../overload/Overload/Lending/Owning.lean
[lean-warrant]: ../overload/Overload/Lending/Warrant.lean
[lean-proxy]: ../overload/Overload/Lending/Proxy.lean
[lean-ledger]: ../overload/Overload/Lending/Ledger.lean
[lean-loanterm]: ../overload/Overload/Lending/LoanTerm.lean
[lean-shared]: ../overload/Overload/Lending/Shared.lean
[lean-everyrun]: ../overload/Overload/Lending/EveryRun.lean
[lean-reference]: ../overload/Overload/Object/Reference.lean
[lean-temporaries]: ../overload/Overload/Object/Temporaries.lean
