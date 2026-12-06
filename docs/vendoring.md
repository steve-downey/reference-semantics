# Vendored libraries

<!-- SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception -->

Two libraries are vendored under `vendor/` as git subtrees:

| Prefix | Upstream | Branch | Why it is here |
| ------ | -------- | ------ | -------------- |
| `vendor/optional` | <https://github.com/bemanproject/optional> | `main` | The model of C++26 `optional<T&>` (P2988). |
| `vendor/expected` | <https://github.com/bemanproject/expected> | `main` | The model of `expected<T&, E>` and `unexpected<E&>`. Still in development. |

They are the reference-semantics models the typeclass instances are written
against; see the
[reference semantics plan](coordination/reference-semantics-plan.md).
`beman.transpose` links both, so every library here can include
`<beman/optional/optional.hpp>` and `<beman/expected/expected.hpp>`.

Each is the whole upstream repository, squashed to one commit per pull. That
costs about 9 MB of tree, most of it one bibliography file in
`vendor/optional/papers`. It buys the plain `git subtree` workflow in both
directions, and a vendored project that builds by its own `CMakeLists.txt`
instead of one written here that has to follow it.

One path is not carried. Upstream optional has `papers/P2988/wg21` as a
submodule, and a subtree squash copies the gitlink without the
`.gitmodules` entry that names its URL. A checkout that recurses into
submodules, as CI's does, then fails with "No url found for submodule path".
So the gitlink is deleted here, and that deletion is part of what
`scripts/vendor.sh status` reports as carried for optional. If a pull brings
it back, delete it again with
`git rm --cached vendor/optional/papers/P2988/wg21`.

## The commands

[`scripts/vendor.sh`](../scripts/vendor.sh) holds the upstream URLs and wraps
the three operations.

```sh
scripts/vendor.sh status           # pinned commit, upstream head, carried diff
scripts/vendor.sh pull expected    # merge upstream main, squashed
scripts/vendor.sh pull optional v1.0.0   # or a tag, or any ref
scripts/vendor.sh split expected   # the carried commits, on upstream history
```

`pull` is `git subtree pull --prefix=vendor/<name> <url> <ref> --squash`. It
needs a clean working tree and makes two commits: the squash, whose trailer
records the upstream commit, and a merge. After a pull, build and run the
tests. [`reference_model.test.cpp`](../tests/beman/transpose/reference_model.test.cpp)
states the properties of the model the instances depend on, so a change of
model upstream fails there first.

The upstreams are not configured as remotes. `git fetch --all --tags` would
bring their tags into this repository's tag namespace, and `v1.0.0` already
means something else here.

## Changing vendored code

Fix it in place, in a commit that touches only that `vendor/<name>` tree, then
send the change upstream. `scripts/vendor.sh split <name>` prints the head of
a history that is the pinned upstream commit with the local commits on top of
it. Push that to a fork and open a pull request:

```sh
git push <fork-url> "$(scripts/vendor.sh split expected):refs/heads/<branch>"
```

Once upstream has merged it, the next `pull` brings the same change back and
the merge is a no-op. Keep such commits small and free of anything specific to
this repository. A change that upstream would not take does not belong in
`vendor/`.

### Carried changes

What differs from upstream now. `scripts/vendor.sh status` reports the size of
the difference; this list says what it is and why. Remove an entry when the
pull that contains it lands.

- **`vendor/optional/CMakeLists.txt`, `vendor/expected/CMakeLists.txt`: the
  `process_coverage` target is defined only in a top-level build.** Target
  names are global to a CMake build. Both libraries define a custom target of
  that name, and so does this repository, so no two of the three could be
  configured together. Not yet sent upstream.

## How the build takes them in

The top-level `CMakeLists.txt` calls `add_subdirectory` on each vendored
project. Their tests and examples default to `PROJECT_IS_TOP_LEVEL` and are
off. Each installs as its own package, `beman.optional` and `beman.expected`,
beside the libraries of this repository, and `beman.transpose`'s package
configuration finds both with `find_dependency`.

The vendored subdirectories are added before this project includes its own
`infra/cmake/beman-install-library.cmake`. Each vendored project includes its
own copy of that file, the copies differ, and a CMake function is global: a
call gets whichever definition was included last. Adding the vendored
projects first leaves this project's definition in force for its own targets.

`vendor/` is excluded from pre-commit, from beman-tidy, and from GitHub's
language statistics. The vendored code follows its own repository's rules.

## Known costs

Recorded as open questions in the
[plan](coordination/reference-semantics-plan.md):

- Installing this repository now installs `beman.optional` and
  `beman.expected` too, which collides with the real packages for anyone who
  has them ([vendored-package-install](coordination/reference-semantics-plan.md#vendored-package-install)).
- The vendored libraries have their own toolchain floors, which are not
  this repository's
  ([vendored-toolchain-floor](coordination/reference-semantics-plan.md#vendored-toolchain-floor)).

Known errors in the vendored code, as distinct from costs of vendoring it, are
listed with where their fixes stand under
[vendored-defects](coordination/reference-semantics-plan.md#vendored-defects).
Each gets a block in
[`reference_current_state.test.cpp`](../tests/beman/transpose/reference_current_state.test.cpp)
that the pull bringing its fix will fail.
