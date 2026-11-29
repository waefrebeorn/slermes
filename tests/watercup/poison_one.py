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
    # Run in the SAME environment the ledger uses. Without this, an area whose fixture names $HOME is measured against
    # the developer's real home and reports a divergence that is the instrument's fault: w21_context_1bf504 came back
    # as a "poison regression" purely because HOME was not redirected here. Reuse the ledger's rule rather than
    # reimplementing it: $HOME in the fixture AND an oracle that names SLERMES_HOME.
    env = None
    if b"$HOME" in raw:
        try:
            src = open(os.path.join(REPO, "tests", "oracle_" + area + ".py"), encoding="utf-8", errors="replace").read()
        except OSError:
            src = ""
        if "SLERMES_HOME" in src:
            sys.path.insert(0, os.path.dirname(__file__))
            from ledger import _sandbox_env  # noqa: E402
            env = _sandbox_env(area)
    out = subprocess.run([exe], input=raw, capture_output=True, env=env)
    grade = subprocess.run([bake.PYBIN, os.path.join(REPO, "tests", "oracle_" + area + ".py")],
                           input=out.stdout, capture_output=True, env=env)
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
