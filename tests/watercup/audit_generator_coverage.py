#!/usr/bin/env python3
"""audit_generator_coverage.py -- is the fixture actually built from the generator?

auxiliary_client_flow had a 1,027-line case generator emitting 292 cases across 76 functions, and a fixture containing
exactly ONE line: {"func":"_drive_ladder","case":"smoke: empty payload","in":{},"out":{...}}. The area graded green the
whole time, on 0.3% of the coverage its own generator was written to provide. That is the most comfortable kind of blind
spot -- a green area with a rich generator next to it.

This compares, for every tests/gen_<area>_cases.py, how many JSON lines the generator emits against how many the fixture
holds. A generator that emits far more than the fixture is a rail that was never connected.

Read-only; runs each generator with a hard timeout and records what it produced. Exit 0 always: the output is a list of
areas to re-bake by hand, and some generators legitimately print nothing without arguments.
"""
from __future__ import annotations

import json
import os
import subprocess
import sys


def _records(payload) -> list:
    """Split on the record terminator ONLY. str.splitlines() also splits on U+2028, U+2029, \x0b, \x0c, \x1c-\x1e and
    \x85, all legal unescaped inside a JSON string. A fixture case named "line-separator-2028" carries one on purpose;
    splitlines() cuts it in half and the tool reports records that were never missing."""
    text = payload.decode("utf-8", "replace") if isinstance(payload, (bytes, bytearray)) else payload
    return [ln[:-1] if ln.endswith("\r") else ln for ln in text.split("\n")]


REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TESTS = os.path.join(REPO, "tests")
FIXTURES = os.path.join(TESTS, "fixtures")
PYBIN = r"C:\Users\eman5\hermes-agent\.venv\Scripts\python.exe"


def fixture_lines(area: str) -> int:
    path = os.path.join(FIXTURES, area + ".jsonl")
    if not os.path.isfile(path):
        return -1
    n = 0
    with open(path, encoding="utf-8", errors="replace") as fh:
        for line in fh:
            if line.strip():
                n += 1
    return n


def generated(script: str) -> int:
    try:
        run = subprocess.run([PYBIN, script], cwd=REPO, capture_output=True, timeout=90)
    except subprocess.TimeoutExpired:
        return -2
    n = 0
    for line in _records(run.stdout):
        line = line.strip()
        if not line.startswith("{"):
            continue
        try:
            json.loads(line)
            n += 1
        except Exception:
            pass
    return n


def main() -> int:
    rows = []
    for name in sorted(os.listdir(TESTS)):
        if not (name.startswith("gen_") and name.endswith("_cases.py")):
            continue
        area = name[len("gen_"):-len("_cases.py")]
        have = fixture_lines(area)
        if have < 0:
            continue                     # generator with no fixture: a different defect, not this one
        gen = generated(os.path.join(TESTS, name))
        if gen <= 0:
            continue
        if gen > have:
            rows.append((gen - have, area, gen, have))
    rows.sort(reverse=True)
    print(f"{'area':44s} {'generated':>9s} {'fixture':>8s} {'unused':>7s}")
    for gap, area, gen, have in rows:
        print(f"{area:44s} {gen:9d} {have:8d} {gap:7d}")
    print(f"\n{len(rows)} area(s) where the generator emits more cases than the fixture holds")
    return 0


if __name__ == "__main__":
    sys.exit(main())
