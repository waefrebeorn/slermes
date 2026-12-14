#!/usr/bin/env python3
"""Rewrite a fixture's ``out`` field from the live oracle.

Why this exists
---------------
`tests/bake_all_oracles.py` validates but never writes an answer: it compares the harness against the fixture and
refuses to touch it. `tests/watercup/record_expected.py` writes expectations from the HARNESS output and marks the area
RECORDED_RED when the oracle disagrees -- so a stale `out` produces a `sweep MATCH` that means nothing, because the
expectation was captured from the side that was wrong.

That is how `tui_methods_misc_flow` sat at "MATCH" with 19 recorded answers still holding an ImportError from a
hermes_cli that came from an installed Hermes copy rather than the quarry. Fixing the oracle changed what the reference
answers, and no tool in the tree could move that answer into the fixture.

This tool does exactly that and nothing else: it imports the oracle module, calls its own ``drive(func, case_in)`` for
every case, and writes the result into ``out``. It refuses to run unless ``drive`` exists, and it reports every case
whose answer changed so the diff is reviewable instead of silent.

Usage:
    python tests/rebaseline_out.py --area tui_methods_misc_flow [--dry-run]
"""
from __future__ import annotations

import argparse
import importlib.util
import json
import os
import sys

TESTS = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(TESTS)


def load_oracle(area: str):
    path = os.path.join(TESTS, "oracle_%s.py" % area)
    if not os.path.isfile(path):
        raise SystemExit("no oracle at %s" % path)
    spec = importlib.util.spec_from_file_location("oracle_%s" % area, path)
    mod = importlib.util.module_from_spec(spec)
    sys.modules[spec.name] = mod
    spec.loader.exec_module(mod)
    if not hasattr(mod, "drive"):
        raise SystemExit("oracle_%s exposes no drive(); this tool only rebaselines drive-style oracles" % area)
    return mod


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--area", required=True)
    ap.add_argument("--dry-run", action="store_true")
    args = ap.parse_args()

    area = args.area
    fixture = os.path.join(TESTS, "fixtures", area + ".jsonl")
    oracle = load_oracle(area)

    with open(fixture, encoding="utf-8") as fh:
        rows = [json.loads(line) for line in fh if line.strip()]

    changed, kept, errored = [], 0, []
    for i, case in enumerate(rows, 1):
        try:
            new_out = oracle.drive(case["func"], case.get("in") or {})
        except BaseException as exc:  # the oracle itself blew up: report, never write a guess
            errored.append((i, case["func"], "%s: %s" % (type(exc).__name__, exc)))
            continue
        new_out = json.loads(json.dumps(new_out, default=str))
        if case.get("out") != new_out:
            changed.append((i, case["func"], case.get("out"), new_out))
            case["out"] = new_out
        else:
            kept += 1

    print("cases=%d changed=%d unchanged=%d errored=%d" % (len(rows), len(changed), kept, len(errored)))
    for i, func, old, new in changed[:20]:
        old_ret = json.dumps((old or {}).get("ret"))[:70]
        new_ret = json.dumps(new.get("ret"))[:70]
        print("  #%-4d %-34s ret %s -> %s" % (i, func, old_ret, new_ret))
    for i, func, why in errored[:20]:
        print("  ERROR #%-4d %-30s %s" % (i, func, why[:110]))

    if args.dry_run:
        print("dry run: fixture untouched")
        return 1 if errored else 0
    if errored:
        print("refusing to write: %d case(s) could not be driven" % len(errored))
        return 1

    with open(fixture, "w", encoding="utf-8", newline="\n") as fh:
        for case in rows:
            fh.write(json.dumps(case, ensure_ascii=False) + "\n")
    print("wrote %s" % fixture)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
