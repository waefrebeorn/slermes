#!/usr/bin/env python3
"""mismatch_report.py -- read an area's mismatches the way the oracle defines them.

`bake_all_oracles.py` says "N cases, M mismatches" and truncates the detail; `grade.exe` says "answer differs". Neither
tells you WHICH case differs and on WHICH field, so every fix starts by hand-piping a fixture into an oracle and parsing
its stderr. This does that, and nothing else:

    python tests/mismatch_report.py w21_authdeclar_1a88fd
    python tests/mismatch_report.py w21_authdeclar_1a88fd --limit 5 --full

It runs `tests/oracle_<area>.py` with `tests/fixtures/<area>.jsonl` on stdin (the same contract the bake uses), takes the
`ORACLE ...: N cases, M mismatches` line as the verdict, and prints each MISMATCH block. Values are shown as Python
reprs exactly as the oracle emitted them -- no normalisation here, or the difference disappears.

Exit 0 when the area is clean, 1 when it is not, 2 when the oracle could not be read.
"""
from __future__ import annotations

import argparse
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PY = sys.executable
VERDICT = re.compile(r"^ORACLE (\S+): (\d+) cases, (\d+) mismatches", re.M)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("area")
    ap.add_argument("--limit", type=int, default=3, help="mismatch blocks to print (default 3)")
    ap.add_argument("--full", action="store_true", help="print the whole block instead of clipping values")
    args = ap.parse_args()
    oracle = os.path.join(REPO, "tests", "oracle_%s.py" % args.area)
    fixture = os.path.join(REPO, "tests", "fixtures", "%s.jsonl" % args.area)
    if not os.path.isfile(oracle):
        print("no such oracle: %s" % oracle, file=sys.stderr)
        return 2
    if not os.path.isfile(fixture):
        print("no fixture: %s (an area with no fixture has no measured cases)" % fixture, file=sys.stderr)
        return 2
    with open(fixture, encoding="utf-8") as fh:
        cases = fh.read()
    run = subprocess.run([PY, oracle], input=cases, capture_output=True, text=True, encoding="utf-8", timeout=1800)
    m = VERDICT.search(run.stdout)
    if not m:
        print("the oracle printed no verdict; stdout tail:", file=sys.stderr)
        print(run.stdout[-600:], file=sys.stderr)
        print("stderr tail:", file=sys.stderr)
        print(run.stderr[-600:], file=sys.stderr)
        return 2
    area, cases_n, mism = m.group(1), int(m.group(2)), int(m.group(3))
    print("%s: %d cases, %d mismatches" % (area, cases_n, mism))
    blocks = [b for b in re.split(r"(?m)^MISMATCH ", run.stderr) if b.strip()]
    for b in blocks[: args.limit]:
        text = "MISMATCH " + b.rstrip()
        if not args.full:
            text = "\n".join(line[:220] for line in text.splitlines())
        print(text)
    if len(blocks) > args.limit:
        print("... %d more mismatch block(s); raise --limit" % (len(blocks) - args.limit))
    return 0 if mism == 0 else 1


if __name__ == "__main__":
    sys.exit(main())
