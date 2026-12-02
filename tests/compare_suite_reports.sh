#!/usr/bin/env bash
# Compare two suite reports line by line.
#
# The parallel runner is only trustworthy if it agrees with the sequential one on
# WHICH targets passed, not just on how many. A count that matches while the sets
# differ is the classic lying-detector failure: it looks green and names the wrong
# things green.
#
#   bash tests/compare_suite_reports.sh <sequential.txt> <parallel.txt>
#
# Exits non-zero when the per-target verdicts differ, and prints every difference.
set -u
A="${1:?usage: compare_suite_reports.sh <a.txt> <b.txt>}"
B="${2:?usage: compare_suite_reports.sh <a.txt> <b.txt>}"

verdicts() { grep -E '^(PASS|FAIL|SKIP) ' "$1" | awk '{print $1" "$2}' | sort; }

tmpA=$(mktemp) || exit 2
tmpB=$(mktemp) || exit 2
verdicts "$A" > "$tmpA"
verdicts "$B" > "$tmpB"

nA=$(wc -l < "$tmpA")
nB=$(wc -l < "$tmpB")
echo "targets: A=$nA  B=$nB"

if diff -u "$tmpA" "$tmpB" > /tmp/_suite_diff.txt; then
    echo "IDENTICAL: every target carries the same verdict in both reports"
    rm -f "$tmpA" "$tmpB"
    exit 0
fi

echo "DIFFERENCES (lines prefixed - are only in A, + only in B):"
cat /tmp/_suite_diff.txt
rm -f "$tmpA" "$tmpB"
exit 1
