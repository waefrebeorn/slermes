#!/usr/bin/env python3
"""Bake one area against a poisoning libjson, grade it, and print the divergences.

    python tests/watercup/poison_one.py <area> [<area> ...]

Then rebuild the area normally (or just delete its exe) -- this leaves a POISONED exe at the normal path on purpose,
so that a poisoned binary can never be mistaken for a normal one by the ledger.
"""

import json
import os
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tests"))
import bake_all_oracles as bake  # noqa: E402


def run(area):
    bake.POISON = True
    exe, why = bake.build(area)
    if not exe:
        print(f"{area}: BUILD_FAIL {why[:160]}")
        return
    fixture = os.path.join(REPO, "tests", "fixtures", area + ".jsonl")
    raw = open(fixture, "rb").read()
    out = subprocess.run([exe], input=raw, capture_output=True)
    grade = subprocess.run([bake.PYBIN, os.path.join(REPO, "tests", "oracle_" + area + ".py")],
                           input=out.stdout, capture_output=True)
    text = (grade.stdout + grade.stderr).decode("utf-8", "replace")
    bad = [l for l in text.splitlines() if "MISMATCH" in l]
    print(f"{area}: {len(bad)} mismatch(es) under poison, rc={out.returncode}")
    for line in bad[:3]:
        print("   ", line[:260])
    # leave nothing poisoned at the normal path
    for f in (exe, exe.replace(".exe", "_stubs.c")):
        try:
            os.remove(f)
        except OSError:
            pass


if __name__ == "__main__":
    for a in sys.argv[1:]:
        run(a)
