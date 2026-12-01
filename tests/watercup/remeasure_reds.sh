#!/usr/bin/env bash
# re-measure every area the census calls RED.
#
# A RED census entry is not always a wrong port: the sweep refuses to grade when the oracle's stamp changed
# ("oracle changed since the expectation was recorded") and the census counts that as red. So the honest order is
# bake (which diffs the harness against the LIVE reference) -> record ONLY at 0 mismatches -> sweep -> say what happened.
#
# Usage: bash tests/watercup/remeasure_reds.sh [area-list-file]
set -u
cd "$(dirname "$0")/../.." || exit 1
PY="C:/Users/eman5/hermes-agent/.venv/Scripts/python.exe"
LIST="${1:-.testbin/reds.txt}"
OUT=".testbin/remeasure_reds.tsv"
: > "$OUT"
t0=$(date +%s)
while read -r a; do
  [ -z "$a" ] && continue
  rm -f ".testbin/bake_all/$a.exe" ".testbin/bake_all/$a.exe.key" ".testbin/bake_all/_objcache/$a.json"
  line=$(timeout 900 "$PY" tests/bake_all_oracles.py --only "$a" 2>&1 | grep -oE "ORACLE $a: [0-9]+ cases, [0-9]+ mismatches" | head -1)
  if [ -z "$line" ]; then
    printf '%s\tNO_BASELINE\t%s\n' "$a" "$(timeout 60 "$PY" tests/bake_all_oracles.py --only "$a" 2>&1 | grep -oE 'FATAL[^\r]*|no output[^\r]*|Error[^\r]*' | head -1 | cut -c1-120)" >> "$OUT"
    echo "NO_BASELINE $a"
    continue
  fi
  mism=$(printf '%s' "$line" | sed -E 's/.* ([0-9]+) mismatches/\1/')
  cases=$(printf '%s' "$line" | sed -E 's/.*: ([0-9]+) cases.*/\1/')
  if [ "$mism" = "0" ] && [ "$cases" != "0" ]; then
    "$PY" tests/watercup/record_expected.py --only "$a" --exact --force >/dev/null 2>&1
    st=$(./.testbin/sweep.exe --area "$a" 2>/dev/null | head -1 | cut -f1)
    printf '%s\tMATCH\t%s cases\n' "$a" "$cases" >> "$OUT"
    echo "MATCH $a ($cases cases)"
  else
    printf '%s\tSTILL_RED\t%s\n' "$a" "$line" >> "$OUT"
    echo "STILL_RED $a -- $line"
  fi
done < "$LIST"
echo "elapsed $(( $(date +%s) - t0 ))s"
awk -F'\t' '{print $2}' "$OUT" | sort | uniq -c
