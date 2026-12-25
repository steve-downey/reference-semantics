#!/bin/sh
# Compile each hazard case with each compiler and compare with the outcome
# its header states. A case is compiled as written, and again with -DREAD
# when it has an EXPECT-READ line. For a rejection the first error is shown,
# since a case rejected for another reason than the one it is about proves
# nothing.
#
#   conformance/hazards/run.sh            # g++-16 and clang++-23
#   COMPILERS="g++-15" conformance/hazards/run.sh
#
# A case with a NEEDS line is skipped where the library lacks that trait:
# Clang 18 has no builtin for it, so libstdc++ does not declare it there.
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../.." && pwd)
out=$(mktemp)
status=0
for src in "$here"/*.cpp; do
    name=$(basename "$src" .cpp)
    case "$name" in
        optional_*) lib="-I$root/optional/include" ;;
        convert_*|transform_*) lib="-I$root/expected/include" ;;
        *) lib="-I$root/free_value_or/include" ;;
    esac
    needs=$(sed -n 's|^// NEEDS: ||p' "$src")
    for cxx in ${COMPILERS:-g++-16 clang++-23}; do
        # A compiler that is not installed would read as a rejection of every
        # case, and as a skip of every case with a NEEDS line.
        command -v "$cxx" >/dev/null || { echo "$cxx: not found" >&2; exit 2; }
        if [ -n "$needs" ] && ! printf \
            '#include <type_traits>\nstatic_assert(!%s<int&, int&>);\n' "$needs" |
            $cxx -std=c++23 -x c++ -fsyntax-only - 2>/dev/null; then
            printf '%-8s %-46s %-5s %s\n' "$cxx" "$name" - "skipped, no $needs"
            continue
        fi
        for mode in "" READ; do
            want=$(sed -n "s|^// EXPECT${mode:+-$mode}: ||p" "$src")
            [ -n "$want" ] || continue
            if $cxx -std=c++23 $lib ${mode:+-D$mode} -fsyntax-only "$src" \
                >"$out" 2>&1; then
                got=compiles
            else
                got=rejected
            fi
            verdict=as-stated
            [ "$got" = "$want" ] || { verdict=DIFFERS; status=1; }
            printf '%-8s %-46s %-5s %-9s %s\n' \
                "$cxx" "$name" "${mode:--}" "$got" "$verdict"
            [ "$got" = rejected ] && grep -m1 -E 'error: static assertion failed|deleted function|(error|note): .*(lifetime|deallocat)' "$out" |
                sed -E 's/.*(error|note): /           /' | cut -c1-150
        done
    done
done
rm -f "$out"
exit $status
