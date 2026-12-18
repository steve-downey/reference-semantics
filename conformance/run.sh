#!/usr/bin/env bash
# Build and run the conformance suite: run.sh [compiler...] [-- ctest-arguments...].
# The default compilers are the reference ones.  For instance: run.sh -- -LE do-not-repeat
# Prints, for each compiler, every test that does not hold and ctest's summary.
here=$(cd "$(dirname "$0")" && pwd)
compilers=()
while [ $# -gt 0 ] && [ "$1" != -- ]; do compilers+=("$1"); shift; done
[ "${1:-}" = -- ] && shift
[ ${#compilers[@]} -gt 0 ] || compilers=(g++-16 clang++-23)
status=0
for cxx in "${compilers[@]}"; do
    build="$here/build/$cxx"
    cmake -S "$here" -B "$build" -DCMAKE_CXX_COMPILER="$cxx" >/dev/null || exit 1
    cmake --build "$build" -j >/dev/null || exit 1
    echo "== $cxx"
    ctest --test-dir "$build" -j8 "$@" >"$build/ctest.log" 2>&1 || status=1
    sed -n '/The following tests FAILED/,/^$/p' "$build/ctest.log" | grep -oE ' - [^ ]+ \([A-Za-z ]+\)' | cut -c4- | sort
    grep -E 'tests passed' "$build/ctest.log"
done
exit $status
