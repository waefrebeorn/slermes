#!/usr/bin/env python3
"""oracle_drift.py -- which green areas are green against a reference that has since moved.

The sweep compares a harness's stdout with `.testbin/expected/<area>.expected`. That is a real comparison, but it
compares the BINARY with a RECORDED ANSWER: if upstream changed the Python the oracle reads and nobody re-baked, both
sides still agree with each other and with nothing else. An area can stay `MATCH` while its oracle has been DEAD for
days (measured: ws_revive2, 210 cases, oracle crashed on a moved regex constant).

This tool answers "what should be re-baked" without guessing: for every area it resolves the quarry files its oracle
actually loads, takes the newest of them, and compares that mtime with the one on the recorded expectation.

    python tests/oracle_drift.py            # list stale areas, newest drift first
    python tests/oracle_drift.py --limit 20 # just the worst

Exit code is 0 always: this is a work queue, not a gate.
"""

from __future__ import annotations

import argparse
import glob
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
QUARRY = os.path.join(os.path.dirname(REPO), "hermes-agent")
FIXTURES = os.path.join(REPO, "tests", "fixtures")
EXPECTED = os.path.join(REPO, ".testbin", "expected")
ORACLES = os.path.join(REPO, "tests")

sys.path.insert(0, ORACLES)
try:  # the same rename table the oracles use, so a moved module is not reported as a missing one
    from quarry_paths import RENAMES  # type: ignore
except Exception:  # pragma: no cover - a checkout without the helper still works
    RENAMES = {}

JOIN = re.compile(r'QUARRY\s*/\s*"([^"]+)"(?:\s*/\s*"([^"]+)")?')
SRC = re.compile(r'quarry_src\(\s*"([^"]+)"\s*\)')
LOAD = re.compile(r'load_ns\(\s*"([^"]+)"')


def targets(src: str) -> set[str]:
    """Quarry-relative paths this oracle reads."""
    out: set[str] = set()
    for m in JOIN.finditer(src):
        out.add(m.group(1) + ("/" + m.group(2) if m.group(2) else ""))
    for pat in (SRC, LOAD):
        for m in pat.finditer(src):
            out.add(m.group(1))
    return {RENAMES.get(p, p) for p in out if not p.startswith("/")}


def newest(paths: set[str]) -> tuple[float, str]:
    best, which = 0.0, ""
    for p in paths:
        full = os.path.join(QUARRY, p)
        try:
            m = os.path.getmtime(full)
        except OSError:
            continue
        if m > best:
            best, which = m, p
    return best, which


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("--limit", type=int, default=40)
    args = ap.parse_args()

    rows = []
    for fixture in glob.glob(os.path.join(FIXTURES, "*.jsonl")):
        area = os.path.basename(fixture)[:-6]
        oracle = os.path.join(ORACLES, f"oracle_{area}.py")
        if not os.path.exists(oracle):
            continue
        exp = os.path.join(EXPECTED, area + ".expected")
        try:
            exp_m = os.path.getmtime(exp)
        except OSError:
            rows.append((float("inf"), area, "<never recorded>", 0))
            continue
        with open(oracle, encoding="utf-8", errors="replace") as fh:
            src = fh.read()
        ref_m, which = newest(targets(src))
        if ref_m > exp_m + 1.0:  # 1s of slack: a bake and its record land in the same second
            rows.append((ref_m - exp_m, area, which, int(ref_m)))

    rows.sort(reverse=True)
    print(f"{len(rows)} area(s) with a reference newer than their recorded answer")
    for drift, area, which, _ in rows[: args.limit]:
        print(f"  {drift / 3600:8.2f}h  {area:44s} {which}")


if __name__ == "__main__":
    main()
