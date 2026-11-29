#!/usr/bin/env python3
"""Compare every harness's stdin buffer with its own fixture's longest line.

A harness that reads with `fgets(line, sizeof line, stdin)` splits a case longer than the buffer. The head fails
`json_parse`, the tail fails the '{' check, and the case simply vanishes -- reported by the ledger as
`case count changed: N -> N-1`, which reads like fixture corruption and sends the investigation to the fixture instead
of the harness. 2,045 harnesses were in this state once and a whole wave was spent on it.

Buffers differ per harness (4 KB .. 1 MB), and a fixture can grow after the fact, so the invariant is a per-area fact,
not a one-time cleanup: headroom = buffer - longest fixture line. This tool states it for all of them.

    python tests/watercup/audit_harness_buffers.py            # report, exit 1 if any harness truncates
    python tests/watercup/audit_harness_buffers.py --limit 10 # also list the tightest margins

Exit 1 only when a case ALREADY cannot fit; thin margins are printed as warnings because a fixture edit one day will
make them real.
"""

import argparse
import glob
import os
import re
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
TESTS = os.path.join(REPO, "tests")
FIXTURES = os.path.join(TESTS, "fixtures")

BUF_RE = re.compile(r"char\s+line\s*\[\s*([^\]]+)\]")
WARN_HEADROOM = 2048


def buffer_size(expr: str):
    e = expr.strip()
    m = re.match(r"1\s*<<\s*(\d+)", e)
    if m:
        return 1 << int(m.group(1))
    if re.match(r"^\d+$", e):
        return int(e)
    if re.match(r"^[A-Z_][A-Z0-9_]*$", e):   # a named constant: cannot evaluate textually
        return None
    return None


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--limit", type=int, default=6)
    args = ap.parse_args()

    rows, truncating = [], []
    for hp in glob.glob(os.path.join(TESTS, "t_port_*.c")):
        area = os.path.basename(hp)[len("t_port_"):-2]
        fx = os.path.join(FIXTURES, area + ".jsonl")
        if not os.path.isfile(fx):
            continue
        try:
            txt = open(hp, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        if "fgets" not in txt:
            continue          # already getline: unbounded, nothing to check
        m = BUF_RE.search(txt)
        if not m:
            continue
        size = buffer_size(m.group(1))
        if not size:
            continue
        longest = max((len(l) for l in open(fx, "rb").read().split(b"\n")), default=0)
        rows.append((size - longest, size, longest, area))
        if longest >= size:
            truncating.append((area, size, longest))

    rows.sort()
    print(f"harnesses with fgets+literal buffer: {len(rows)}")
    print(f"TRUNCATING now: {len(truncating)}")
    for a, s, l in truncating:
        print(f"  {a}: buffer={s} longest_line={l}  -- cases are being lost")
    thin = [r for r in rows if 0 < r[0] < WARN_HEADROOM]
    print(f"thin margins (< {WARN_HEADROOM} bytes): {len(thin)}")
    for h, s, l, a in thin[: args.limit]:
        print(f"  {a}: headroom={h} (buffer={s}, longest={l})")
    return 1 if truncating else 0


if __name__ == "__main__":
    sys.exit(main())
