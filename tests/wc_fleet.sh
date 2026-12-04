#!/usr/bin/env bash
# Drive the whole water-cup fleet as N independent shards.
#
# 22610 gates at roughly a third of a second each is hours sequentially. The runner has --shard K/N for
# exactly this, and each shard is its own process, so N of them use N cores and write N logs that are
# aggregated afterwards. Each gate is still its own subprocess with a wall clock, so one blocked gate
# costs one gate.
#
#   bash tests/wc_fleet.sh [shards] [per-gate seconds] [outdir] [classifications]
#
# 13334 of the 22610 gates cannot produce a parity signal at all -- DEAD_PATH (the reference path is
# unreachable), DUPLICATE (superseded), STUB_GATE (the harness never calls the real function) -- and
# running them buries the 9230 that can. CLASSES defaults to the measurable set; pass ALL for a census.
#
set -u

SHARDS="${1:-10}"
GATE_TIMEOUT="${2:-45}"
OUT="${3:-${TMPDIR:-/tmp}/wc-fleet}"
CLASSES="${4:-PORTED,REAL_GAP,UNMEASURED}"
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

mkdir -p "$OUT"
export PATH="/c/Users/eman5/hermes-agent/.venv/Scripts:/c/winlibs/mingw64/bin:/c/msys64/usr/bin:/usr/bin:/bin"
export LIBRARY_PATH="C:/winlibs/extra-libs"
export PYTHONIOENCODING=utf-8

FILTER=""
if [ "$CLASSES" != "ALL" ]; then
    FILTER="--classification $CLASSES"
fi

echo "shards=$SHARDS gate_timeout=${GATE_TIMEOUT}s classes=$CLASSES out=$OUT"
for i in $(seq 1 "$SHARDS"); do
    (
        cd "$ROOT" || exit 1
        python -u tests/watercup/wc_run.py --each-isolated --timeout "$GATE_TIMEOUT" $FILTER \
            --shard "$i/$SHARDS" > "$OUT/shard_$i.log" 2>&1
        echo "exit=$?" >> "$OUT/shard_$i.log"
    ) &
done
wait

python - "$OUT" <<'PY'
import os
import re
import sys

out = sys.argv[1]
green = mismatch = nodisc = build = crash = other = 0
gates = 0
for name in sorted(os.listdir(out)):
    if not name.startswith("shard_"):
        continue
    path = os.path.join(out, name)
    text = open(path, encoding="utf-8", errors="replace").read()
    gates += len(re.findall(r"^-- ", text, re.M))
    green += text.count("cups MATCH LIVE Python")
    mismatch += text.count("CUP MISMATCH")
    nodisc += text.count("NON-DISCRIMINATING")
    build += text.count("BUILD FAIL")
    crash += text.count("TIMEOUT after")
print("gates seen: %d" % gates)
print("green: %d  mismatch: %d  non-discriminating: %d  build: %d  crash/timeout: %d"
      % (green, mismatch, nodisc, build, crash))
PY
