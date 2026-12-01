#!/usr/bin/env bash
# Re-verify the areas the last full sweep could not judge (stale expectation hashes) and record the ones that are green.
# Writes one TSV row per area: area, oracle summary, verdict. Never records a red area.
set -u
cd /c/Users/eman5/slermes || exit 1
PY=C:/Users/eman5/hermes-agent/.venv/Scripts/python.exe
OUT=.testbin/resa_$(date +%Y%m%dT%H%M%S).tsv
: > "$OUT"
for a in "$@"; do
  # record_expected calls bake.build(); a stale exe/key/objcache triple answers NO_BINARY while an older exe still runs
  rm -f .testbin/bake_all/$a.exe .testbin/bake_all/$a.exe.key .testbin/bake_all/_objcache/$a.json
  fx=tests/fixtures/$a.jsonl
  orc=tests/oracle_$a.py
  if [ ! -f "$fx" ]; then echo -e "$a\tNO_FIXTURE\t-" >> "$OUT"; continue; fi
  if [ ! -f "$orc" ]; then echo -e "$a\tNO_ORACLE\t-" >> "$OUT"; continue; fi
  line=$(PYTHONUTF8=1 "$PY" tests/bake_all_oracles.py --only "$a" 2>&1 | grep -E "ORACLE $a:|error:" | head -1 | tr -d '\r')
  case "$line" in
    *"0 mismatches"*)
      rec=$(PYTHONUTF8=1 "$PY" tests/watercup/record_expected.py --only "$a" --exact --force 2>&1 | tail -1 | tr -d '\r')
      echo -e "$a\t$line\t$rec" >> "$OUT" ;;
    *) echo -e "$a\t$line\tRED" >> "$OUT" ;;
  esac
done
echo "WROTE $OUT"
awk -F'\t' '{print $3}' "$OUT" | sort | uniq -c
