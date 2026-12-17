#!/usr/bin/env bash
#
# mayhem/test.sh — RUNS upstream's C unit tests (generate/ctest, built by mayhem/build.sh).
# exit 0 = pass. EDIT per repo. PATCH-grade oracle: after an agent patches the source, the grader
# rebuilds (build.sh) then runs this. DELETE this file if the repo has no meaningful tests.
#
# IMPORTANT:
#  * Must assert BEHAVIOR/OUTPUT, not just exit status. The oracle has to check asserted values /
#    golden-output diffs / known-answer results — so a PATCH that "fixes" a bug by making the program
#    exit(0) (or any no-op) FAILS here. Running inputs and checking only "exit 0 / didn't crash" is
#    NOT a functional test (it's trivially reward-hackable) — use the project's real assertion suite.
#  * Do NOT build here — mayhem/build.sh already compiled the test suite (with the project's normal
#    flags). This script only RUNS the pre-built tests and reports counts. If the test runner is
#    missing, that's a build.sh bug — fail loudly rather than silently rebuilding.
#  * REQUIRED OUTPUT — a CTRF (https://ctrf.io) summary so Mayhem/the PATCH grader reads the counts:
#      - writes a CTRF JSON report to ${CTRF_REPORT:-$SRC/ctrf-report.json}, and
#      - prints a one-line `CTRF {...}` marker to stdout (same JSON, compact).
#    Only `results.summary` (with tests/passed/failed/pending/skipped/other) is required.
#    Use the emit_ctrf helper below; it computes tests = passed+failed+skipped and sets the exit
#    code (0 iff failed==0). Map your framework's output to passed/failed/skipped.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${MAYHEM_JOBS:=$(nproc)}"   # build parallelism; env-overridable, falls back to nproc (use -j"$MAYHEM_JOBS")
: "${SRC:=/mayhem}"
cd "$SRC"

# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

# Upstream's unit_test_c runs `ctest all`; these are the same known-answer tests, one per run so each
# is counted. They compare the library's results against reference data committed in generate/
# (JPL Horizons, NOVAS, published eclipse/rise-set tables) and fail on any deviation past tolerance.
# Left out: the tests whose reference files are not committed upstream (they are produced by other
# generate/ tools): constellation, global_solar_eclipse, local_solar_eclipse, lunar_eclipse,
# planet_apsis, rotation, transit; and `check`, whose output upstream verifies with the separate
# `generate check` tool.
TESTS="aberration atmosphere axis barystate dates250 de405 earth_apsis ecliptic elongation geoid
gravsim heliostate hour_angle issue_103 jupiter_moons lagrange lagrange_jpl libration lunar_eclipse_78
lunar_fraction magnitude moon moon_apsis moon_ecm moon_nodes moon_phase moon_reverse moon_vector pluto
refraction riseset riseset_elevation riseset_reverse seasons seasons187 sidereal solar_fraction
star_risesetculm time topostate twilight"

CTEST="$SRC/generate/ctest"
[ -x "$CTEST" ] || { echo "test.sh: $CTEST missing — mayhem/build.sh must build it" >&2; emit_ctrf ctest 0 1 0; exit 1; }

cd "$SRC/generate"
mkdir -p temp          # gitignored upstream; ctest writes its output files here
passed=0; failed=0
for t in $TESTS; do
    out=$("$CTEST" "$t" 2>&1); rc=$?
    # A test passes only if ctest exits 0 AND prints its results (a neutered binary prints nothing).
    if [ $rc -eq 0 ] && [ -n "$out" ]; then
        passed=$((passed+1))
    else
        failed=$((failed+1)); echo "FAIL: ctest $t (rc=$rc)"; printf '%s\n' "$out" | tail -5
    fi
done

# Golden-output diff, as upstream's unit_test_c does after the geoid test.
if [ -f temp/c_geoid.txt ] && diff -q temp/c_geoid.txt topostate/geoid.txt >/dev/null; then
    passed=$((passed+1))
else
    failed=$((failed+1)); echo "FAIL: temp/c_geoid.txt differs from topostate/geoid.txt"
fi
rm -f temp/c_geoid.txt
emit_ctrf ctest "$passed" "$failed" 0
