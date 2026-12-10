#!/usr/bin/env bash
# rebaseline.sh -- re-target every gate at the CURRENT upstream Python.
#
# The order is not a suggestion. Each step consumes the previous one's output:
#
#   1. bake_all_oracles.py --write   fixtures[*].out  <- live Python   (the only step that reads Python)
#   2. record_expected.py --force     .expected        <- fixtures
#   3. sweep.exe                      C               <- .expected
#
# Run them in any other order and you measure a frozen reference:
#   * record before bake  -> expectations from the OLD fixtures (green, meaningless)
#   * sweep before record -> sweep prints NEEDS_PYTHON=2505 in about a second
#
# Measured 2026-11-30: after a 12-day upstream pull, step 1 alone moved 22 areas / 268 cases into disagreement, while
# sweep-before-rebake reported MATCH=2504 DIVERGE=0 three times running.
#
# Usage:
#   bash scripts/rebaseline.sh            # bake + record + sweep
#   bash scripts/rebaseline.sh --sweep-only
set -uo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$HERE"
PY="${WATERCUP_PYTHON:-}"
if [ -z "$PY" ] || [ ! -x "$PY" ]; then
  for cand in "$(dirname "$HERE")/hermes-agent/.venv/Scripts/python.exe" \
              "${USERPROFILE:-}/hermes-agent/.venv/Scripts/python.exe"; do
    if [ -x "$cand" ]; then PY="$cand"; break; fi
  done
fi
[ -n "$PY" ] && [ -x "$PY" ] || { echo "ERROR: no quarry venv python (set WATERCUP_PYTHON)" >&2; exit 2; }
SWEEP="./.testbin/sweep.exe"

say() { printf '\n=== %s\n' "$*"; }

# Guard: never re-bake while gates are executing -- it moves the Python under them.
# NOTE: filter to python.exe. An unfiltered CommandLine match also matches the shell
# running this very query, which made the old sync guard refuse every time.
if powershell -NoProfile -Command \
    "Get-CimInstance Win32_Process | Where-Object { \$_.Name -match '^(python|python3|pythonw)(\.exe)?$' -and \$_.ProcessId -ne \$PID -and \$_.CommandLine -match 'record_expected|bake_all_oracles|run_one_oracle|wc_run' } | Select-Object -First 1 -ExpandProperty ProcessId" \
    2>/dev/null | grep -q '[0-9]'; then
  echo "ERROR: a bake/record/oracle process is already running; re-baselining now would race it." >&2
  exit 3
fi

if [ "${1:-}" = "--sweep-only" ]; then
  say "sweep"
  "$SWEEP" --jobs 8 > .testbin/sweep_rebaseline.txt 2>&1
  tail -1 .testbin/sweep_rebaseline.txt
  exit 0
fi

say "1/3 bake fixtures from live upstream Python"
"$PY" tests/bake_all_oracles.py --write 2>&1 | tail -6
BAKE_RC=${PIPESTATUS[0]}

say "2/3 record expectations from those fixtures"
"$PY" tests/watercup/record_expected.py --all --jobs 8 --force 2>&1 | tail -3

say "3/3 sweep the C against them"
"$SWEEP" --jobs 8 > .testbin/sweep_rebaseline.txt 2>&1
tail -1 .testbin/sweep_rebaseline.txt

say "done (bake rc=$BAKE_RC; non-zero only means some oracles disagree, which is the finding)"
echo "Per-area detail: .testbin/sweep_rebaseline.txt, .testbin/bake_write.txt"
