#!/usr/bin/env bash
#
# mayhem/build.sh — builds the Astronomy Engine C library (one file, source/c/astronomy.c) into
# five libFuzzer API harnesses + their standalone reproducers, and upstream's own unit-test
# driver (generate/ctest.c) with normal flags for mayhem/test.sh. Re-runnable and offline: no
# dependencies beyond libm.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH

: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
: "${SRC:=/mayhem}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
OBJ="$SRC/mayhem/obj"          # gitignored (mayhem/.gitignore); removed by git clean -ffdX
mkdir -p "$OBJ"

# 1) The library itself, instrumented (ASan+UBSan halting) with DWARF 3 and libFuzzer coverage
#    (-fsanitize=fuzzer-no-link). One UBSan check is relaxed for this file only: nonnull-attribute.
#    GravSimDuplicate() does memcpy(NULL, NULL, 0) whenever a simulation has zero small bodies,
#    which the API documents as valid ("zero or more small bodies"), so it fired on every such
#    input. Every other ASan/UBSan check stays on and halting.
LIB_UBSAN_RELAX=""
case "$SANITIZER_FLAGS" in *undefined*) LIB_UBSAN_RELAX="-fno-sanitize=nonnull-attribute" ;; esac
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $LIB_UBSAN_RELAX $DEBUG_FLAGS -fsanitize=fuzzer-no-link -O1 -Isource/c \
    -c source/c/astronomy.c -o "$OBJ/astronomy.o"
# shellcheck disable=SC2086
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS -c mayhem/lsan_off.cc -o "$OBJ/lsan_off.o"
# shellcheck disable=SC2086
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$OBJ/standalone_main.o"

# 2) Each harness twice: libFuzzer binary and run-once standalone reproducer.
for h in fuzz_coords fuzz_search fuzz_time fuzz_gravsim fuzz_vector; do
    # shellcheck disable=SC2086
    $CC $SANITIZER_FLAGS $DEBUG_FLAGS -fsanitize=fuzzer-no-link -O1 -Isource/c -Imayhem/harnesses \
        -c "mayhem/harnesses/$h.c" -o "$OBJ/$h.o"
    # shellcheck disable=SC2086
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE \
        "$OBJ/$h.o" "$OBJ/astronomy.o" "$OBJ/lsan_off.o" -lm -o "$SRC/$h"
    # shellcheck disable=SC2086
    $CXX $SANITIZER_FLAGS $DEBUG_FLAGS \
        "$OBJ/standalone_main.o" "$OBJ/$h.o" "$OBJ/astronomy.o" "$OBJ/lsan_off.o" -lm -o "$SRC/$h-standalone"
done

# 3) Upstream's unit-test driver, built as generate/ctbuild does (normal flags, no sanitizers).
#    Output name is gitignored upstream (generate/.gitignore: ctest).
# shellcheck disable=SC2086
$CC -O2 -ffp-contract=off $COVERAGE_FLAGS -Wall -o generate/ctest -Isource/c \
    source/c/astronomy.c generate/ctest.c -lm
echo "build.sh: built 5 harnesses + generate/ctest"
