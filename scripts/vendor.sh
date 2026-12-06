#!/usr/bin/env bash
# scripts/vendor.sh                                                   -*-sh-*-
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#
# The vendored libraries under vendor/, and the git subtree commands that
# keep them in step with their upstreams. See docs/vendoring.md.
#
# The upstream URLs are recorded here and nowhere else. They are deliberately
# not git remotes: `git fetch --all --tags` would bring each upstream's tags
# into this repository's tag namespace, where v1.0.0 means something else.
#
# Usage:
#   scripts/vendor.sh status
#   scripts/vendor.sh pull <name> [<ref>]
#   scripts/vendor.sh split <name>

set -o nounset
set -o errexit
set -o pipefail

declare -rA UPSTREAM=(
    [optional]=https://github.com/bemanproject/optional.git
    [expected]=https://github.com/bemanproject/expected.git
)
readonly DEFAULT_REF=main

readonly REPO_ROOT="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$REPO_ROOT"

fail() {
    echo "vendor: $*" >&2
    exit 1
}

usage() {
    sed -n 's/^# \{0,1\}//; /^Usage:/,/^$/p' "${BASH_SOURCE[0]}" >&2
    exit 2
}

# The upstream commit the vendored tree was last taken from: git subtree
# records it in the squash commit's trailer.
pinned() {
    git log -1 --format=%b --grep="^git-subtree-dir: vendor/$1\$" \
        | sed -n 's/^git-subtree-split: //p'
}

known() {
    [[ -n "${UPSTREAM[$1]:-}" ]] \
        || fail "no vendored library named '$1'; known: ${!UPSTREAM[*]}"
}

case "${1:-}" in
    status)
        for name in "${!UPSTREAM[@]}"; do
            head="$(git ls-remote "${UPSTREAM[$name]}" "refs/heads/$DEFAULT_REF" | cut -f1)"
            pin="$(pinned "$name")"
            if [[ "$head" == "$pin" ]]; then
                state="current"
            else
                state="upstream $DEFAULT_REF is ${head:-unreachable}"
            fi
            # The squash commit's own tree is the upstream tree, so the
            # difference from it is exactly what is carried here.
            squash="$(git log -1 --format=%H \
                --grep="^git-subtree-dir: vendor/$name\$")"
            carried="$(git diff --shortstat "$squash^{tree}" \
                "HEAD:vendor/$name")"
            printf '%-10s %s\n' "$name" "${UPSTREAM[$name]}"
            printf '%-10s   pinned  %s (%s)\n' "" "$pin" "$state"
            printf '%-10s   carried %s\n' "" "${carried:- nothing}"
        done
        ;;
    pull)
        [[ $# -ge 2 ]] || usage
        known "$2"
        git subtree pull --prefix="vendor/$2" "${UPSTREAM[$2]}" \
            "${3:-$DEFAULT_REF}" --squash
        ;;
    split)
        [[ $# -eq 2 ]] || usage
        known "$2"
        # Prints the head of a history made of the upstream commit the tree
        # was taken from and, on top of it, every local commit that touched
        # the vendored tree. Push that to a fork to send the changes upstream.
        git subtree split --prefix="vendor/$2"
        ;;
    *)
        usage
        ;;
esac
