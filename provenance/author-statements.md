# What the author said

Each block quote is the author's own text from the session, with its date in UTC.
Spelling and punctuation are as typed; only the line breaks are new, one sentence to a line.
The line under each says what prompted it and where it went.
Statements that were only instructions to do a piece of work are in [history.md](history.md), not here.

Several of these were offered as thinking aloud and say so.
They were recorded in the model document in the author's terms, marked as not settled, with the agent's inferences set apart beneath them as unconfirmed.
That marking should survive any later edit.

## Where the model sits in the author's work

> Own, Lend, Give is possibly the most important idea I've had in a while, so while we need to fix expected, refining it will tee up Variant.
> And if there's other library types that would benefit from rebinding reference semantics.
> As well as typeclass reference support.

2026-12-03. Said while the agent was fixing `expected`.
It turned the model document from a note supporting one library into the thing the libraries are checked against.

> This is all my work feeding back into itself and evolving, and the own, lend, give model is my latest (start of a) theory of rebinding reference semantics.
> I think it works just a little better than what is in typeclass now, but it did evolve from there as I turned back to expected.

2026-12-04. Said after the agent read the `reference-semantics` branch of `typeclass`.
It fixes the direction of reading: `own-lend-give.md` is the head of the theory, and the typeclass work is its predecessor, read forward into the newer terms.
"Where the model came from" in the model document is the result.

> Are there any known unknowns for own, lend, give that we should explore?
> I'd like to try to tackle a Lean model, rooted in the conversion semantics of the C++ typesystem to work out what are the obligations a programmer assumes in making something lendable, which is possibly related to the trait riding along with nullables in the free_value_or repo.
>
> Which we should also look at with a weather eye for lending mistakes.

2026-12-04. This is the charter of phase 17 of the Lean model, in one sentence: the obligations a programmer assumes in making something lendable.
The trait is `enable_borrowed_nullable`.
The look at `free_value_or` produced `free_value_or#14`, `#15` and `#16`.

## Regular void

> expected<void, E> really wants Regular Void, doesn't it.
> `void` being inhabited but not at all regular is weird.

2026-12-03. Recorded in the model document's section on the unit.

## A loan to a parameter

> The difference between string_view and optional<const T&> (or expected<const T&, E>) as a parameter is about lending.
> While a for a particular call stack, a conversion is safe, we didn't automate that and force it to be spelled out because it is in general unsafe.
> That temporary can't lend, it can't be safely copied or stashed, and doesn't generalize to async, at least not without async scopes.
> The choice was partly guided by experience with failures tied to string_view, but Lend may give a more principled way to talk about that.
>
> Which is why I'd like to explore formalizing it, at least after we finish refining the concepts for expected.

2026-12-03. Said while the borrowing overloads were being built.
Recorded under the model document's open point on a loan to a parameter, with one framing sentence of the agent's: a loan whose term is the full-expression.
That sentence is the agent's and was never confirmed.

## Deciding on types, not on state

> Yes, delete on types, and more important this sort of behavior difference based on runtime state was the deciding factor for optional<T&> rebind, with Jean-Heyd calling it a bugfarm in his survey.

2026-12-03. The author's answer to the decision `rvalue-owning-source`.
The phrase "bug farm" is the author's recollection.
P1683R0's own words are "bug-prone" and "harmful to programmers due to its change-of-behavior depending purely on a runtime property (engaged vs. unengaged)"; see [corrections.md](corrections.md).

## What owns

> It occurs that we have not really defined what things own, although it's not really a problem.
> I think a `T` owns itself.
> A T owns its members, even if they are wrappers, references, etc, they are tied to the T. Perhaps what is destroyed by a destructor?

2026-12-04. The origin of the definition of owning as the destructor's reach.
Decision `owning-definition` in `overload/docs/decisions.md`, and "What owns" in the model document.

> A type owns the things its destructor always destroys seems a good "as-if" rule.
> Real code might have conditional destruction, but my intuition is that for non broken cases we can invent an object that does own, as for shared_ptr.

2026-12-04. Said during the first Lean stage.
It is why a shared owner was read as a handle onto a count, with the count as the owner.
In phase 17 shared owners were left out of the fragment; the statement was logged under `owning-definition`.

## References are several things

> The fact that a reference can be a member, and the referred to isn't destroyed in general, and in fact it's hard in the language to talk about the reference apart from the referent, is more a result of the problem of references generally, and that the language didn't really decide what they were, so they are lots of different things, not entirely coherently.

2026-12-04. A reply to the agent's hard case for the definition of owning, a class with a reference member.

> That's exactly the sort of thing I want to call out and help model.
> It's a pragmatic choice, and everything was worse without it, but it isn't really well founded, it's yet another special case because references are magic.

2026-12-04. About lifetime extension, which makes a reference own while its type stays the type of a reference that does not.
These two statements are why the Lean model has a list of cited special cases of the literal reference, each one a constructor, and the decision `reference-special-cases`.
Asked which further cases to model, the author added three to the list: a `const&` bound to a converted temporary, implicit move on return, and forwarding references.

## The word "warrant"

> While definitely not wanting to change the words, I would like to confirm that "warrant" even if a bit archaic, has the right meaning of certifying a fact, not a promise of an outcome.

In a later message:

> The key part, I believe, is that if I warrant something as true, and I am incorrect, when things break it is my fault, not the code that relied on my warranty.

2026-12-04. The agent had glossed "warrant" as "promise" in two documents and corrected both.
The word stays.
A warrant certifies a fact, and it allocates fault to whoever certified it.
The Lean theorem `false_warrant_is_the_fault` is this second statement.

## Copy, values and places

The agent had asked, as an open question about the ledger, whether a copy of a handle is a second immunity from the owner.

> "A copy is a second immunity from the owner" I'm not sure I understand the question, please expand and explain

In a later message:

> This is not an answer, I'm thinking out loud.
> In some sense, it is `copy` that is the strange operation.
> The value 5 is never really created or destroyed, an int that has the value 5 is in a sense a reference to the member of the class of ints (Not C++ class, the term we stole, although the class is a set in this case), and we spell that reference in the machine as 0x5.
> Destruction becomes important when there is some "resource" involved, the most common being memory, because we live in a finite world.
> We have a name for objects with no resources, "trivial".
> The model we are building lives, possibly uncomfortably, between the platonic ideal of objects of classes always existing, and the real, abstract, machine of C++.
> It also reminds me that we are *lowering* out model to code, and this is not an isomorphism (yet), and there may, and like is, information we can't recover from code.
> And that code may be incorrect!
> Which is one of the principal reasons for the model, to rule why some code is incorrect.
> So, in correct code, a destructor models the ownership of a type, but reading that back from code assumes the code is correct.

In a later message:

> How many 5s are there.
> The reasonable answers are either 1 or uncountable (maybe countable, but that's a different rabbit hole).
> I think 1 may be more tractable?
> The challenge is that C++ is modelling a physical machine.

2026-12-04. Recorded as "Values and places" in the model document and in the log of `loan-ledger`.
The last sentence of the long statement bears on the definition of owning: the destructor defines owning only for correct code, and reading owning back from code assumes the code is correct.

> I do not know if places and physical memory are isomorphic.
> I suspect the tractable model answer is that they are not, but that also might leave important parts out.
> But all models do, that's why we call them "models".

In a later message:

> Unfortunately for pointers we really want them to both be partially ordered and fully ordered.
> A way out might be that `void*` is special and fully ordered, but that anything else is only partially ordered, and some pointers that have the same number are not comparable, and there are architectures like CHERI where this is true at the machine level.
> This is open research within the C++ abstract model, and where things like launder and start_lifetime_as are growing from.

In a later message:

> If we end up having to talk about raw memory, C++ does have a partial answer in char types and std::byte (a primitive exposed as a library type that users can not write themselves).
> Std::byte removes capabilities from char.
> Similar to how optional<T&> removes capabilities and responsibilities from T* (but can be written by users, unlike std::byte).
>
> [The primitive-ness and aliasing capabilities which pessimize codegen are why I think we will end up needing a std::octet to do IO with, totally aside from this discussion.
> But I am obligated to mention this whenever byte comes up because there's always someone who hasn't hit, or understood why, the problem. ]

2026-12-04. Each was recorded as a note at the end of "Values and places", in this order.
The comparison in the third is worth keeping in view: `std::byte` is to `char` as `optional<T&>` is to `T*`, a type that removes capabilities, with the difference that a user can write the second.

## Structural types

> We just did this again in Buzios, making a handful of library types "structural" for purposes of being constant template parameters (used to be NTTP), but EWG promised to provide a way for users to mark, probably with an attribute, and that's what SL [STL is not the standard library, it's a small part of the standard library] implementations are doing.
> But the bug needed fixing now.
> LEWG acquiesced.
> And I voted in favor of adoption after being SA not having a way for me to spell it.

In a later message:

> It was personal assurances, because library implementers had exactly the same concerns as I did as a proposal writer in Beman, that actual compiler magic over couples their development cycles and makes it far too easy to break customers using a slightly different release of an SL's headers, a common thing in the wild.
> So right now, it's a private, custom, attribute, but that's likely the final mechanism, but once it's public it can't be changed or pulled, so everyone is being cautious.
> Memories of the problems of implementing std:;byte correctly linger.

2026-12-04. The paper is P3861R1, tracked at `cplusplus/papers#2465`; the author uploaded the Búzios straw-poll slides.
The second statement corrects the first: it was personal assurances, not a promise by EWG.
The model document was corrected to say so.
The paper matters to the model because it says what equivalence means for `optional<T&>` as a template argument: the same object.

## State and time

> State (and time) is still the hard problem of theory.
> In most math and physics, even when we talk about state, we tend to actually talk about a function over time, and then work with the function.
> And why models of object orientation have been historically unsatisfying to OO theorists (it was also a pragmatic model, not from theory, but has been unreasonably successful), ignoring recent advances with codata.

In a later message:

> And places being reused is the uninitialized object problem.
> Which I don't want to work on, yet, as part of this, but want to remember.

2026-12-04. Recorded as "State and time" in the model document, and as the open point "A place reused".
The second statement is a standing instruction: remember it, do not work on it.

## The ledger

> I think with this discussion we can take the third reading of the ledger and drop the theorem.

2026-12-04. The third reading: an immunity is a fact, one per loan, named by any number of handles in no order, and the loan is out until the last name is given back.
The theorem dropped was `ledger_orders_the_returns`.
Logged under `loan-ledger` with the author as `Decided by`.

> Add the warrant part.
> Second, I was present for this talk, and earlier ones, but C++Now is busy and I will not fully trust my recollections or handwritten notes, and do trust the slides.
> Lisa will remember that I was there, so it's not really necessary to say all that, but it's not merely reading the slides cold without context.

2026-12-04. About Lisa Lippincott's *Balancing the Books*.
An earlier draft of the model document said the talk was read "from slides only".
"The accounting" now says the author was at the talk and trusts the slides over recollection.

> I think some context about "alternative" is missing?
> That for optional, I think, we have the alternatives of a T ref and empty, and expected the alternatives are the T and the E?

2026-12-04. A note on the agent's wording, and a useful check on vocabulary: a reader outside the work does not know "alternative" in this sense.
Yes: for `optional` the alternatives are the `T` (or `T&`) and the empty unit; for `expected` they are the `T` and the `E`.

## The stolen referent and `std::move`

> While I am painfully aware of the boost::optional<T&> stealing problem, I wasn't always, and it is my go-to example for the Beman process because it came in as an issue on beman.optional.
> This may be the first time a reader other than me is finding out about it, so we should add a section spelling out the problem with words,  some code, and a godbolt link showing the problem (I have not checked if boost has changed it, it's very possible they have not for fear of breaking a non-broken case) as an appendix, cross linked internally.

In a later message:

> This overlaps almost entirely with the problem of what you have to warrant when you write std::move(`expression`), especially when that expression might evolve.

In a later message:

> Value category changes are non-local because they can change overload sets, leading to different functions being called, and code still compiling but now being incorrect.

In a later message:

> Beman.optional may have had it early on for assignment as well, or there's a more "bank shot" combination that created a similar problem in assignment involving other conversions, but best to stick to reproductions and citable facts.

2026-12-05. The appendix "The stolen referent" in the model document.
The second and third statements are its section "What `std::move` warrants".
The fourth is a standing rule for this kind of text: reproductions and citable facts only.
The issue is `bemanproject/optional#92`.

## Move, copy and regular types

> The non-destructive move compromise means a copy *is a* valid move, and it is common.
> The correctness condition of a valid but unspecified state is a warrent the author must make and part of the contract.
> This model is closely aligned with Stepanov-Regular types, with C++ regular and semi-regular also trying to model stepanov regular.

2026-12-05. Recorded as "Move, copy and regular types", after "State and time".
It contradicted a sentence of the agent's in the draft-email example that said where the example did not fit; that sentence was fixed.
*Elements of Programming* is in the model document's References, with no citations in the text, as the author asked.

## An example away from the language

> In our terms, Gmail now owns the draft, we are borrowing it here.

In a later message:

> Record that in the model document as an example for intuition building, where we 'gave' the draft to Gmail when we  'owned' it, and now need to ask Gmail to 'lend' it to us.

2026-12-05. The session had written a draft email, created it in Gmail, and was then asked to change it.
The author's point is the arc: the session owned the text, gave it to Gmail, and from then on had to ask Gmail to lend it.
"An example away from the language" in the model document.
The working rule that came with it is in [working-notes.md](working-notes.md).

## How work lands

> I am thinking this through still, but I have a feeling that when I ask for stacked PRs, I may really want them to land in a long running feature branch, where each PR is a full thought, but not actually a full release, and landing them each on `main` is, mildly, misleading.
> Especially for `specgen`.
> `main` should always move from releasable to releasable, and a PR ends in a green state, so for immature projects that's fine.
> For more mature projects, perhaps not?
> Please give feedback, and what others might be doing as current best practices, but keeping in mind that most people who talk about process are bad at it, control freaks, or junior senior developers driven mad by new responsibilities.
> Like gitflow or "conventional commits".

In a later message:

> I'm thinking, not a forever running `develop` or `next` branch, just a branch that treats a PR as more like a commit, with branches off it with real commits leading to a "complete thought" but not necessarily what someone else would want to consume.
> The feature branch would be closed with a merge commit to `main` and deleted.
> Lifetime a day, maybe up to a week, but certainly not a month unless I'm suspended on it.

In a later message:

> Yes, still merge commits.
> In my opinion, fast forward is only for syncing and never the way to land work, and squash ends up saying a line was changed for the wrong reason when I am looking at history.
> Both have their place, especially for fixing up exploratory work with an interactive rebase, but aren't what someone looking later should ever see.

2026-12-03. These became the section "How work lands" in the author's user-level instructions, kept in `steve-downey/dotfiles`, and the section "What releasable means here" in `expected/CLAUDE.md`.
The workspace's own rules of one prefix per commit and several commits under one merge follow from the same position.

## Markdown and code

> Do not use a column width limit at all for Markdown, and instead use semantic lines, one per sentence, with paragraphs as single blank lines.
> Markdown is almost always rendered, not read directly, and one line per sentence reduces diff noise.
> This is unlike code, which is not rendered, usually, and must be line length limited for good cognitive reasons.
> I usually use Lakosian 79 columns to avoid the historical problems of Mac/DOS/Unix end of line markers, but whatever the primary .clang-format says rules.

2026-12-05. Now in `expected/CLAUDE.md`, `overload/CLAUDE.md` and the user-level instructions.
This directory follows it.

## The MSVC defect

> The pre-processor should hide the in-class definition from specgen, so it ought to be OK to guard it with an MSVC check.
> Let's postpone landing the fix on main to avoid conflicts because we are definitely touching the same code.

2026-12-03. About `expected#23`.
The fix is designed and not made; see [loose-ends.md](loose-ends.md).
