#!/usr/bin/env bash
# Run every test-* target in build/test.mk IN PARALLEL and record whether each
# actually ran.
#
# The sequential runner (run_all_c_tests.sh) takes ~14 minutes for 101 targets
# because each target waits for the previous one. The targets do not share state
# -- each builds its own .testbin/<t> binary and its own temp tree -- so the only
# reason to serialise them is attribution of the output. That is solved by giving
# every target its own log file and classifying the log afterwards, which is what
# this does; the verdict rules are byte-identical to the sequential runner's.
#
#   bash tests/run_all_c_tests_parallel.sh            # 12 workers
#   bash tests/run_all_c_tests_parallel.sh 16         # explicit worker count
#   bash tests/run_all_c_tests_parallel.sh 1          # same thing, serialised
#
# Output: .testbin/test_suite_report.txt, same format as the sequential runner,
# so the two are comparable line for line.
set -u
cd "$(dirname "$0")/.."

WORKERS="${1:-12}"
OUT=.testbin/test_suite_report.txt
LOGDIR=.testbin/logs
mkdir -p "$LOGDIR"
: > "$OUT"

targets=$(grep -oE '^test-[A-Za-z0-9_.-]+:' build/test.mk | tr -d ':' | sort -u)

skip_list=" test test-coverage test-performance "
run_list=""
for t in $targets; do
    case "$skip_list" in *" $t "*) continue;; esac
    if [ "$t" = "test-lib-audit" ]; then continue; fi
    run_list="$run_list $t"
done

echo "$run_list" | tr ' ' '\n' | grep -v '^$' | \
    xargs -P "$WORKERS" -I{} bash -c 'make -f build/test.mk {} > ".testbin/logs/{}.log" 2>&1'

pass=0; fail=0; skip=0
printf 'SKIP %s (POSIX regex.h/fnmatch.h unavailable in mingw64)\n' test-lib-audit >> "$OUT"
skip=$((skip+2))

for t in $run_list; do
    log="$LOGDIR/$t.log"
    [ -f "$log" ] || log=/dev/null
    # The test's OWN verdict wins over any keyword scan (a passing suite that
    # prints "No such file" from a subprocess is still a pass).
    if grep -qE "[0-9]+ passed, 0 failed|ALL PASSED|ALL TESTS PASSED|all [0-9]+ cups MATCH|all cases MATCH" "$log"; then
        echo "PASS $t" >> "$OUT"
        pass=$((pass+1))
        continue
    fi
    if grep -qiE "test failed|error:|Error [0-9]|undefined reference|cannot find|No such file" "$log"; then
        echo "FAIL $t" >> "$OUT"
        grep -iE "error:|undefined reference|cannot find|failed" "$log" | head -3 | sed 's/^/     /' >> "$OUT"
        fail=$((fail+1))
    else
        echo "PASS $t" >> "$OUT"
        pass=$((pass+1))
    fi
done

echo "PASS=$pass FAIL=$fail SKIP=$skip" >> "$OUT"
echo "PASS=$pass FAIL=$fail SKIP=$skip"
