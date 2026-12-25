# Hazard cases

One translation unit per question, each compiled as written and, where it has an `EXPECT-READ` line, again with `-DREAD`.
`run.sh` compiles every case with every compiler and compares with the outcome the case's header states.

A case that is expected to compile is a lend the library accepts.
Its `READ` form reads through the result after the owner is gone, inside a constant expression, where a read outside an object's lifetime has to be diagnosed.
So "compiles" and then "rejected under READ" is a lend that is accepted and dangles.
Each such case has a control: the neighbouring spelling that the library refuses.

The payloads own storage.
GCC 13 does not diagnose a read of a trivially destructible temporary after its lifetime in a constant expression, and does diagnose a use of storage after deallocation.

## Run of 8 December 2026

GCC 13.3 and Clang 18.1, `-std=c++23`, at the commits the workspace [README](../../README.md) pins.
Clang 18 has no builtin for `reference_constructs_from_temporary`, so libstdc++ does not declare the trait there and the cases that need it are skipped, not failed.

| Case | Catalogue entry | Library | Result |
|---|---|---|---|
| `or_construct_view_of_rvalue_owner` | [value-result-lender](../../catalogue/rules.md#value-result-lender) | free_value_or | **Accepted, and dangles.** GCC: use of allocated storage after deallocation. |
| `value_or_view_of_rvalue_owner` | the same | free_value_or | Refused by `value_or`'s own `static_assert`. The control. |
| `reference_or_rvalue_owner` | [temporary-refusal](../../catalogue/rules.md#temporary-refusal) | free_value_or | Refused, by `borrowed_nullable`. Not a defect: the candidate from the survey is withdrawn. |
| `transform_reference_from_rvalue_owner` | [reference-result-wrapping](../../catalogue/rules.md#reference-result-wrapping) | expected | **Accepted, and dangles**, on both compilers. Clang: member call on object outside its lifetime. |
| `convert_reference_from_rvalue_owner` | [temporary-refusal](../../catalogue/rules.md#temporary-refusal) | expected | Refused: the deleted converting constructor. The control. |
| `optional_transform_reference_from_rvalue_owner` | [reference-result-wrapping](../../catalogue/rules.md#reference-result-wrapping) | optional | **Accepted, and dangles.** Shipped, so recorded and not to be repeated. |

## Second run, 8 December 2026

GCC 16.2.1, GCC 17.0.0 of 5 December, Clang 23.1.7 and Clang 24.0.0 of 1 December, `-std=c++23`, at the same commits.
All six cases give the outcome stated in their headers on all four compilers, and none is skipped.

## Run after the fixes, 18 December 2026

GCC 16 and Clang 23, `-std=c++23`, on `main` with the library fixes merged.
`or_construct_view_of_rvalue_owner` and `transform_reference_from_rvalue_owner` are now refused, by the guards the fixes added, and their headers now expect that.
The other four cases are unchanged.
The section below describes the libraries as they were on 8 December.

## Run after the ruling of 23 December 2026

GCC 16 and Clang 23, `-std=c++23`.
`transform_reference_from_rvalue_owner` is accepted again, and its `READ` form is rejected: the lend compiles and a read after the owner is gone dangles, as on 8 December.
That is now the rule and not a defect: [reference-result-wrapping](../../catalogue/rules.md#reference-result-wrapping) was ruled again on 23 December, and the monadic operations state the caller's obligation in place of refusing.
`or_construct_view_of_rvalue_owner` is still refused, since it is a conversion of the owner's element.
All six cases give the outcome stated in their headers on both compilers.

## Run of 24 December 2026

GCC 16 and Clang 23, `-std=c++23`, by name.
All six cases give the outcome stated in their headers on both compilers, and none is skipped.

Until this run `run.sh` called `g++` and `clang++` by default.
On the author's workstation `g++` is GCC 15 and there is no `clang++`, so with the defaults every Clang case read as rejected, or as skipped where it has a `NEEDS` line.
The run of 18 December was made that way: it said Clang 23 skipped four cases, and Clang did not run.
`run.sh` now defaults to `g++-16` and `clang++-23` and stops if a compiler is not found.

## What the runs say

- `or_construct` with an explicit result type lets a handle out of an rvalue owner, where `value_or` and `or_invoke` refuse the same thing.
  It is an omission in one function and not a choice: the guard the other two use, `value_result_cannot_outlive_v`, applies as written.
- A member `transform` on an rvalue owner reaches the cell the model refuses, and the converting constructor from the same source is deleted.
  That is two answers to one lend in one type.
  Which is right is [reference-result-wrapping](../../catalogue/rules.md#reference-result-wrapping), and it is open.
- `reference_or` is sound on this point.
  It asks the declaration and not the refusal test.

## Not yet cases

Candidates from the survey that no case covers:

- an opted-in nullable whose `operator*() &&` yields `X&&`, which `value_or` moves from ([lending-default](../../catalogue/rules.md#lending-default), run and not kept as a case);
- `expected`'s assignments, against "conversion, then assignment";
- fingertree's `front()` and `back()` on a temporary tree;
- the constructor of `optional<T&>` that tests the forwarded type and converts from an lvalue.
