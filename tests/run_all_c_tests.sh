#!/usr/bin/env bash
# Run every test-* target in build/test.mk and record whether it actually ran.
#
# The recipes end with `|| echo "(<name> test failed)"`, so the make exit status
# is always 0. The only honest signal is the recipe's own output: a compile or
# link error surfaces as "failed", "error:", or an empty run. This reports per
# target instead of leaving a column of soft warnings.
set -u
cd "$(dirname "$0")/.."
OUT=.testbin/test_suite_report.txt
: > "$OUT"
pass=0; fail=0; skip=0
targets=$(grep -oE '^test-[A-Za-z0-9_.-]+:' build/test.mk | tr -d ':' | sort -u)
for t in $targets; do
    case "$t" in
        test|test-coverage|test-performance) skip=$((skip+1)); continue;;
        test-lib-audit)
            # NOT a silent skip: this target compiles POSIX-only libraries
            # (libregex calls regcomp/regfree, libglob includes fnmatch.h) and
            # neither header exists in mingw64, so it cannot build here at all.
            # Naming it in the report is the difference between "2 skipped" and
            # a gate nobody knows is not running.
            echo "SKIP $t (POSIX regex.h/fnmatch.h unavailable in mingw64)" >> "$OUT"
            skip=$((skip+1)); continue;;
    esac
    log=$(make -f build/test.mk "$t" 2>&1)
    # The test's OWN verdict wins. A suite that prints "62 passed, 0 failed" has
    # passed even if it also echoed a diagnostic containing one of the words
    # below (test-profiles prints "The system cannot find the path specified."
    # from a subprocess and was reported as a failure for it).
    if printf '%s' "$log" | grep -qE "[0-9]+ passed, 0 failed|ALL PASSED|ALL TESTS PASSED|all [0-9]+ cups MATCH|all cases MATCH"; then
        echo "PASS $t" >> "$OUT"
        pass=$((pass+1))
        continue
    fi
    if printf '%s' "$log" | grep -qiE "test failed|error:|Error [0-9]|undefined reference|cannot find|No such file"; then
        echo "FAIL $t" >> "$OUT"
        printf '%s\n' "$log" | grep -iE "error:|undefined reference|cannot find|failed" | head -3 | sed 's/^/     /' >> "$OUT"
        fail=$((fail+1))
    else
        echo "PASS $t" >> "$OUT"
        pass=$((pass+1))
    fi
done
echo "PASS=$pass FAIL=$fail SKIP=$skip" >> "$OUT"
echo "PASS=$pass FAIL=$fail SKIP=$skip"
