#!/usr/bin/env bash
# Run the audit's probes: run.sh [compiler...]. Prints one line a case.
# baseline.txt is the run of 27 December 2026 on g++-16 and clang++-23, with
# addresses and process ids normalized. To compare a new run:
#   run.sh | sed -E 's/0x[0-9a-f]+/0xADDR/g; s/line [0-9]+: [0-9]+ Aborted/Aborted/g' \
#     | diff catalogue/probes/baseline.txt -
# A case is a file, a standard, and the macros that select it.
here=$(cd "$(dirname "$0")" && pwd); top=$(cd "$here/../.." && pwd)
out=$(mktemp -d); trap 'rm -rf "$out"' EXIT
[ $# -gt 0 ] || set -- g++-16 clang++-23
export ASAN_OPTIONS=detect_stack_use_after_return=1:detect_leaks=0
# The generated configuration headers are not needed for a probe.
for d in beman/transpose beman/free_value_or beman/expected beman/transcode; do mkdir -p "$out/gen/$d"; : > "$out/gen/$d/config_generated.hpp"; done
echo "#define BEMAN_TRANSCODE_USE_MODULES() 0" > "$out/gen/beman/transcode/config_generated.hpp"
# free_value_or vendors older copies of expected and optional, so its include directory is last.
# A case's flags may name @beman-optional, for the beman implementation of optional in place of the standard library's.
# They may name @libc++, for clang with libc++ in place of its default library; other compilers skip the case.
run() {
    local f=$1 std=$2; shift 2
    local flags=() a
    local libcxx=
    for a in "$@"; do
        if [ "$a" = @beman-optional ]; then flags+=(-DBEMAN "-I$top/optional/include")
        elif [ "$a" = @libc++ ]; then libcxx=1
        else flags+=("$a"); fi
    done
    for cxx in "${compilers[@]}"; do
        printf '%-26s %-30s %-11s ' "$f" "$*" "$cxx"
        if [ -n "$libcxx" ]; then
            case $cxx in clang*) ;; *) echo 'skipped: libc++ is asked for and this is not clang'; continue ;; esac
        fi
        if timeout 300 "$cxx" "-std=$std" ${libcxx:+-stdlib=libc++} -g -fsanitize=address,undefined \
            "${flags[@]}" -I"$out/gen" -I"$top/expected/include" -I"$top/transcode/include" \
            -I"$top/typeclass/include" -I"$top/free_value_or/include" "$here/$f.cpp" -o "$out/x" >"$out/log" 2>&1; then
            timeout 60 "$out/x" >"$out/res" 2>&1
            grep -m1 -oE 'AddressSanitizer: [A-Za-z-]+|runtime error: .{0,60}|terminate called.{0,40}' "$out/res" || printf 'ok: %s\n' "$(tr '\n' ' ' <"$out/res" | cut -c1-70)"
        else
            printf 'ill-formed: '; grep -m1 -oE 'error: .{0,80}' "$out/log" || echo
        fi
    done
}
compilers=("$@")
while read -r line; do [ -n "$line" ] && run $line; done <<'CASES'
or-construct c++26
or-construct-list c++26
fallback-value-or c++26
fallback-value-or-member c++26
fallback-or-invoke c++26
lender-adapter-missing c++26
lender-adapter-missing c++26 -DADAPT
fallback-or-construct c++26
view-of-self c++26
control-steal c++26
error-set-visit c++26
lifted-monoid c++26
fold-element-copy c++26
fold-element-copy c++26 -DPTR
fold-element-copy c++26 -DFRIGHT
sender-reference c++26
zip-list-bool c++23
deferred-bind c++26 -DOP=1
deferred-bind c++26 -DOP=2
deferred-bind c++26 -DOP=3
handle-by-value c++26 -DOP=1
handle-by-value c++26 -DOP=2
handle-by-value c++26 -DOP=3
handle-by-value c++26 -DOP=4
handle-by-value c++26 -DOP=5
handle-by-value c++26 -DOP=6
kleisli-object c++26
ap-only-invoke c++26 -DOP=1
box-assign c++26
box-assign c++26 -DCOPY
box-assign-binary c++26
box-assign-throw c++26
combine-alias c++26 -DMAX=std::ranges::max
fold-map-copy c++26
fold-map-copy c++26 -DFTREE
fold-map-copy c++26 -DBT
fold-map-copy c++26 -DFR
fold-map-copy c++26 -DRO
fold-map-copy-rope c++26
named-reference-result c++26
reference-payload c++26 -DBT
moved-from-tree c++26
box-const c++26
expected-cases c++26 -DCASE=3
expected-cases c++26 -DCASE=4
expected-cases c++26 -DCASE=5
expected-cases c++26 -DCASE=6
expected-cases c++26 -DCASE=7
expected-cases c++26 -DCASE=8
expected-cases c++26 -DCASE=9
expected-triviality c++26
result-side-loans c++26 -DCASE=1
result-side-loans c++26 -DCASE=2
result-side-loans c++26 -DCASE=3
result-side-loans c++26 -DCASE=4
result-side-loans c++26 -DCASE=5
result-side-loans c++26 -DCASE=6
handle-declared-lender c++26 -DCASE=0
handle-declared-lender c++26 -DCASE=0 @libc++
handle-declared-lender c++26 -DCASE=1
handle-declared-lender c++26 -DCASE=1 @libc++
handle-declared-lender c++26 -DCASE=2
handle-declared-lender c++26 -DCASE=2 @libc++
handle-declared-lender c++26 -DCASE=3
handle-declared-lender c++26 -DCASE=3 @libc++
iconv-name c++26
variant-same-alternative c++26
visit-reference c++26
optional-static c++26
optional-static c++26 @beman-optional
optional-noexcept-throw c++26
optional-noexcept-throw c++26 @beman-optional
optional-lvalue-conversion c++26
optional-lvalue-conversion c++26 @beman-optional
optional-polyfill-run c++20 @beman-optional
optional-const-rvalue c++26
optional-const-rvalue c++26 @beman-optional
optional-value-or-view c++26
optional-value-or-view c++26 @beman-optional
optional-transform-owner c++26
optional-transform-kept-safe c++26 -DCASE=1
optional-transform-kept-safe c++26 -DCASE=2
optional-transform-kept-safe c++26 -DCASE=3
optional-transform-kept-safe c++26 -DCASE=4
optional-transform-kept-safe c++26 -DCASE=5
optional-transform-kept-safe c++26 -DCASE=6
optional-transform-kept-safe c++26 -DCASE=7
optional-transform-owner c++26 @beman-optional
optional-transform-owner c++26 -DAND_THEN
optional-transform-owner c++26 -DAND_THEN @beman-optional
parameter-only-handle c++26 -DNONE
parameter-only-handle c++26 -DSTASH
parameter-only-handle c++26 -DCOPY
parameter-only-handle c++26 -DVAR
variant-fun-twin c++26 -DC1 -DBASE
variant-fun-twin c++26 -DC1 -DTWIN
variant-fun-twin c++26 -DC2 -DBASE
variant-fun-twin c++26 -DC2 -DTWIN
variant-fun-twin c++26 -DC3 -DBASE
variant-fun-twin c++26 -DC3 -DTWIN
variant-fun-twin c++26 -DC4 -DBASE
variant-fun-twin c++26 -DC4 -DTWIN
variant-fun-twin c++26 -DC5 -DBASE
variant-fun-twin c++26 -DC5 -DTWIN
variant-fun-select c++26
resource-holding c++26 -DOP=1
resource-holding c++26 -DOP=2
resource-holding c++26 -DOP=3
resource-holding c++26 -DOP=4
borrowed-iteration-optional c++26 -DCASE=0
borrowed-iteration-optional c++26 -DCASE=0 @beman-optional
borrowed-iteration-optional c++26 -DCASE=0 @libc++
borrowed-iteration-optional c++26 -DCASE=1
borrowed-iteration-optional c++26 -DCASE=1 @beman-optional
borrowed-iteration-optional c++26 -DCASE=1 @libc++
borrowed-iteration-optional c++26 -DCASE=2
borrowed-iteration-optional c++26 -DCASE=2 @beman-optional
borrowed-iteration-optional c++26 -DCASE=2 @libc++
borrowed-iteration-optional c++26 -DCASE=3
borrowed-iteration-optional c++26 -DCASE=3 @beman-optional
borrowed-iteration-optional c++26 -DCASE=3 @libc++
borrowed-iteration-optional c++26 -DCASE=4
borrowed-iteration-optional c++26 -DCASE=4 @beman-optional
borrowed-iteration-optional c++26 -DCASE=4 @libc++
borrowed-iteration-optional c++26 -DCASE=5
borrowed-iteration-optional c++26 -DCASE=5 @beman-optional
borrowed-iteration-optional c++26 -DCASE=5 @libc++
borrowed-iteration-optional c++26 -DCASE=6
borrowed-iteration-optional c++26 -DCASE=6 @beman-optional
borrowed-iteration-optional c++26 -DCASE=6 @libc++
borrowed-iteration-expected c++26
borrowed-iteration-transcode c++26 -DCASE=1
borrowed-iteration-transcode c++26 -DCASE=2
borrowed-iteration-transcode c++26 -DCASE=3
borrowed-iteration-transcode c++26 -DCASE=4
borrowed-iteration-transcode c++26 -DCASE=5
borrowed-iteration-transcode c++26 -DCASE=6
borrowed-iteration-transcode c++26 -DCASE=7
borrowed-iteration-transcode c++26 -DCASE=8
borrowed-iteration-iconv c++26 -DCASE=1
borrowed-iteration-iconv c++26 -DCASE=2
borrowed-iteration-iconv c++26 -DCASE=3
borrowed-iteration-fingertree c++26 -DCASE=1
borrowed-iteration-fingertree c++26 -DCASE=2
borrowed-iteration-fingertree c++26 -DCASE=3
borrowed-iteration-fingertree c++26 -DCASE=4
literal-reference-expansion-temporaries c++26 -DCASE=1
literal-reference-expansion-temporaries c++26 -DCASE=2
literal-reference-expansion-temporaries c++26 -DCASE=3
literal-reference-binding-validity c++26 -DCASE=1
literal-reference-binding-validity c++26 -DCASE=2
literal-reference-binding-validity c++26 -DCASE=3
literal-reference-binding-validity c++26 -DCASE=4
literal-reference-bit-field-binding c++26 -DCASE=1
literal-reference-bit-field-binding c++26 -DCASE=2
literal-reference-rvalue-converted-lvalue c++26 -DCASE=1
literal-reference-rvalue-converted-lvalue c++26 -DCASE=2
literal-reference-temporary-cv c++26 -DCASE=1
literal-reference-temporary-cv c++26 -DCASE=2
literal-reference-extended-constant c++26 -DCASE=1
literal-reference-extended-constant c++26 -DCASE=2
literal-reference-extended-constant c++26 -DCASE=3
literal-reference-type-operand c++26
literal-reference-contract-constification c++26 -DCASE=1
literal-reference-contract-constification c++26 -DCASE=2
literal-reference-contract-constification c++26 -DCASE=3
literal-reference-copy-capture c++26
literal-reference-reference-capture c++26 -DCASE=1
literal-reference-reference-capture c++26 -DCASE=2
literal-reference-union-member c++26 -DCASE=1
literal-reference-union-member c++26 -DCASE=2
literal-reference-member-standard-layout c++26
literal-reference-member-default-construction c++26 -DCASE=1
literal-reference-member-default-construction c++26 -DCASE=2
literal-reference-member-default-construction c++26 -DCASE=3
literal-reference-rvalue-member-copy c++26 -DCASE=1
literal-reference-rvalue-member-copy c++26 -DCASE=2
literal-reference-member-trivially-copyable c++26
literal-reference-implicit-object-rvalue c++26 -DCASE=1
literal-reference-implicit-object-rvalue c++26 -DCASE=2
literal-reference-rvalue-handler c++26 -DCASE=1
literal-reference-rvalue-handler c++26 -DCASE=2
literal-reference-rvalue-template-parameter c++26 -DCASE=1
literal-reference-rvalue-template-parameter c++26 -DCASE=2
literal-reference-unknown-reference-constant c++26 -DCASE=1
literal-reference-unknown-reference-constant c++26 -DCASE=2
literal-reference-rvalue-function-reference c++26
literal-reference-rvalue-binding-preference c++26
literal-reference-partial-ordering c++26
literal-reference-structured-binding-decltype c++26
CASES
