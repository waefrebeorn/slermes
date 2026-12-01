#!/usr/bin/env python3
"""fixture_from_selfdrive_harness.py -- give a self-driving harness a fixture, without inventing answers.

Ten areas (approval_transport, cch_ports, file_type, fuzzy_match_helpers, github_provider, input_sanitize,
model_metadata, model_picker_usage, repetition_guard, session_activity) have a harness AND an oracle and no fixture.
The census badges them HARNESS -- "harness, no expected yet" -- and nothing ever measures them, so their ports are
unverified code that looks shipped.

Their harnesses are the other shape: they do not read stdin, they call every case themselves and print
``{"fn": ..., "case": ..., "in": ..., "out": ...}``. Their oracles read exactly those lines, recompute ``want`` from the
live reference and compare -- so the ``out`` a self-driving harness prints is only a QUESTION, never an accepted answer.
That is what makes this safe: the oracle never trusts the fixture's ``out``, it recomputes it.

This runs such a harness once, captures its stdout, and writes it as ``tests/fixtures/<area>.jsonl``. Then the normal
pipeline applies (bake -> oracle compares -> mismatches are real port defects).

    python tests/fixture_from_selfdrive_harness.py cch_ports file_type ...
    python tests/fixture_from_selfdrive_harness.py --all-missing      # every HARNESS-badged area
"""
from __future__ import annotations

import argparse
import json
import os
import subprocess
import sys

TESTS = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(TESTS)
sys.path.insert(0, TESTS)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("areas", nargs="*")
    ap.add_argument("--all-missing", action="store_true", help="every area with a harness and an oracle but no fixture")
    ap.add_argument("--force", action="store_true", help="overwrite an existing fixture")
    args = ap.parse_args()

    import bake_all_oracles as baker  # heavy import on purpose: it owns the build

    areas = list(args.areas)
    if args.all_missing:
        for f in sorted(os.listdir(TESTS)):
            if not (f.startswith("t_port_") and f.endswith(".c")):
                continue
            area = f[len("t_port_"):-len(".c")]
            if os.path.isfile(os.path.join(TESTS, "oracle_%s.py" % area)) and not os.path.isfile(
                    os.path.join(TESTS, "fixtures", area + ".jsonl")):
                areas.append(area)
    if not areas:
        print("nothing to do", file=sys.stderr)
        return 2

    rc = 0
    for area in areas:
        fixture = os.path.join(TESTS, "fixtures", area + ".jsonl")
        if os.path.isfile(fixture) and not args.force:
            print("%-26s fixture already exists (use --force)" % area)
            continue
        exe, note = baker.build(area)
        if not exe:
            print("%-26s BUILD FAILED: %s" % (area, note))
            rc = 1
            continue
        run = subprocess.run([exe], stdin=subprocess.DEVNULL, capture_output=True, text=True, encoding="utf-8",
                             errors="replace", timeout=600)
        lines = [ln for ln in run.stdout.splitlines() if ln.strip().startswith("{")]
        if not lines:
            print("%-26s no JSON lines on stdout (rc=%d): %s" % (area, run.returncode, (run.stderr or "")[-160:]))
            rc = 1
            continue
        cases = []
        for ln in lines:
            try:
                obj = json.loads(ln)
            except ValueError:
                continue
            if "case" not in obj:
                # A self-driving harness need not name its cases. The fixture is only the QUESTION list
                # (the oracle recomputes `out` from the live reference), so index an unnamed case rather
                # than dropping it -- dropping them made every such area "wrote 0 cases" and left it
                # unmeasurable even though its harness was printing usable lines.
                obj["case"] = "c%d" % len(cases)
            cases.append(obj)
        with open(fixture, "w", encoding="utf-8", newline="\n") as fh:
            for obj in cases:
                fh.write(json.dumps(obj, ensure_ascii=False) + "\n")
        print("%-26s wrote %d cases from the harness's own case list" % (area, len(cases)))
    return rc


if __name__ == "__main__":
    sys.exit(main())
