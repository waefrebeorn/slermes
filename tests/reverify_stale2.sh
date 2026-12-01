#!/usr/bin/env bash
# Re-measure the areas whose expectation hash went stale (sweep says
# "binary/oracle changed since the expectation was recorded").
#
# Order is mandatory: BAKE first, and only record when the oracle reports 0
# mismatches against the live reference.  Recording after a red bake would
# write the harness's own output down as the truth (the RECORDED_RED class of
# fake green).
#
#   usage: reverify_stale.sh <arealist.txt> <out.tsv> [start] [end]
#
# Output rows:  <status>\t<area>\t<verdict>
#   GREEN   recorded, sweep MATCH
#   RED     bake measured mismatches -- NOT recorded, needs a port fix
#   ERROR   bake/record failed (missing defs, harness crash, unbuildable)
set -u
cd /c/Users/eman5/slermes || exit 1
# the link step shells out to ccache, which refuses to run without these; a non-login bash drops them.
export USERPROFILE="${USERPROFILE:-C:\Users\eman5}"
export LOCALAPPDATA="${LOCALAPPDATA:-C:\Users\eman5\AppData\Local}"
PY=C:/Users/eman5/hermes-agent/.venv/Scripts/python.exe
LIST=${1:?arealist}
OUT=${2:?out.tsv}
START=${3:-0}
END=${4:-999999}
i=0
: > "$OUT"
while IFS=$'\t' read -r area _rest; do
  [ -z "$area" ] && continue
  i=$((i + 1))
  [ "$i" -lt "$START" ] && continue
  [ "$i" -gt "$END" ] && break
  [ -f "tests/oracle_${area}.py" ] || { printf 'ERROR\t%s\tno oracle\n' "$area" >> "$OUT"; continue; }
  [ -f "tests/fixtures/${area}.jsonl" ] || { printf 'ERROR\t%s\tno fixture\n' "$area" >> "$OUT"; continue; }
  # Force a real rebuild: an up-to-date exe makes bake_all_oracles print no ORACLE line,
  # which would read as "silent bake" instead of a verdict.
  rm -f ".testbin/bake_all/${area}.exe" ".testbin/bake_all/${area}.exe.key" \
        ".testbin/bake_all/_objcache/${area}.json"
  bake_out=$("$PY" tests/bake_all_oracles.py --only "$area" 2>&1)
  line=$(printf '%s\n' "$bake_out" | grep -E "ORACLE ${area}: [0-9]+ cases" | head -1)
  if [ -z "$line" ]; then
    printf 'ERROR\t%s\tsilent bake\n' "$area" >> "$OUT"
    printf '%s\n' "$bake_out" > ".testbin/bake_err_${area}.log"
    continue
  fi
  cases=$(printf '%s' "$line" | sed -E 's/.*ORACLE [^:]+: ([0-9]+) cases.*/\1/')
  mism=$(printf '%s' "$line" | sed -E 's/.*cases, ([0-9]+) mismatches.*/\1/')
  if [ "$mism" != "0" ]; then
    printf 'RED\t%s\t%s cases, %s mismatches\n' "$area" "$cases" "$mism" >> "$OUT"
    continue
  fi
  if ! "$PY" tests/watercup/record_expected.py --only "$area" --exact --force >/dev/null 2>&1; then
    printf 'ERROR\t%s\trecord failed (green bake)\n' "$area" >> "$OUT"
    continue
  fi
  verdict=$(./.testbin/sweep.exe --area "$area" 2>&1 | grep -E "^(MATCH|DIVERGE|NEEDS_PYTHON|NO_BINARY)" | head -1)
  printf 'GREEN\t%s\t%s\n' "$area" "${verdict:-sweep silent}" >> "$OUT"
done < "$LIST"
sort "$OUT" | uniq > "$OUT.tmp" && mv "$OUT.tmp" "$OUT"
awk -F'\t' '{c[$1]++} END {for (k in c) printf "%s=%d ", k, c[k]; print ""}' "$OUT"
