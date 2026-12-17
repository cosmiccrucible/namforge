#!/bin/bash
# Build and run the NamEngine tests with clang (or gcc) on Linux / WSL.
#   run_clang.sh <build-dir> <log-dir> [san] [modes...]
# san: "none" or a -fsanitize list such as "address,undefined" (applies to ne_auto and ne_odr).
# Needs cmake, ninja and clang++ (or set CXX). The namforge-models checkout is found as a sibling of the namforge
# repo, or pass NAMFORGE_MODELS_DIR in the environment.
set -u
BUILD=$1; LOGS=$2; SAN=${3:-none}; shift 3 2>/dev/null || shift $#
MODES=("$@")
[ ${#MODES[@]} -eq 0 ] && MODES=(info front parity scale policy group nan clamp xfade alloc stress guard)
HERE=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$BUILD" "$LOGS"
EXTRA=""
[ "$SAN" != "none" ] && EXTRA="-DNE_SAN=$SAN"
[ -n "${NAMFORGE_MODELS_DIR:-}" ] && EXTRA="$EXTRA -DNAMFORGE_MODELS_DIR=$NAMFORGE_MODELS_DIR"
cmake -G Ninja -S "$HERE" -B "$BUILD" -DCMAKE_CXX_COMPILER="${CXX:-clang++}" -DCMAKE_BUILD_TYPE= $EXTRA > "$LOGS/configure.log" 2>&1 || { tail -20 "$LOGS/configure.log"; exit 1; }
if [ "$SAN" = "none" ]; then TARGETS="ne_auto ne_sse2 ne_avx ne_scalar ne_archavx2 ne_odr"; else TARGETS="ne_auto ne_odr"; fi
cmake --build "$BUILD" --target $TARGETS > "$LOGS/build.log" 2>&1 || { grep -E "error|Error" "$LOGS/build.log" | head -30; exit 1; }
export ASAN_OPTIONS=detect_leaks=1:abort_on_error=1
export UBSAN_OPTIONS=print_stacktrace=1
EXES="ne_auto"; [ "$SAN" = "none" ] && EXES="ne_auto ne_sse2 ne_avx ne_scalar ne_archavx2"
runexe() {
  exe=$1
  for m in "${MODES[@]}"; do
    L="$LOGS/$exe-$m.log"
    "$BUILD/$exe" $m all > "$L" 2>&1; rc=$?
    echo "$exe $m exit=$rc pass_lines=$(grep -E ' PASS$' "$L" | grep -vc -E 'SUMMARY|ALL PASS') fail_lines=$(grep -c -E ' FAIL$' "$L") sanitizer_reports=$(grep -c -E 'ERROR: AddressSanitizer|runtime error' "$L")"
  done
}
for exe in $EXES; do runexe $exe > "$LOGS/$exe.summary" & done   # one process chain per exe, in parallel
wait
cat $(for exe in $EXES; do echo "$LOGS/$exe.summary"; done)
L="$LOGS/ne_odr.log"; "$BUILD/ne_odr" > "$L" 2>&1; echo "ne_odr exit=$? $(tail -1 "$L")"
