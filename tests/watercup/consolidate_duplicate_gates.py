#!/usr/bin/env python3
"""Collapse gate directories that bind the SAME python function.

Why: the board tallied per directory, so one (py_module, py_fn) binding could contribute a PORTED row
and a REAL_GAP row at the same time. Measured on this tree: 18,270 bindings, of which 4,303 have more
than one gate dir (8,650 dirs, 4,347 redundant), and 1,544 of those groups DISAGREE on classification.
That is not two measurements of one thing -- it is one function counted twice, once as done and once as
outstanding, and it inflates both sides of the board.

Rule for choosing the keeper, in order:
  1. a directory that is PORTED (it printed "all N cups MATCH LIVE Python" -- the only status that
     carries evidence);
  2. otherwise the `real__` binding, which is the honest gap marker for a missing port;
  3. otherwise the shortest name (stable, and the generated `port__` prefix is the longest).
Everything else is marked DUPLICATE with `superseded_by` naming the keeper, and its previous
classification + note are preserved. Nothing is deleted: a duplicate dir still runs, it just stops
being counted as an independent claim, and the decision is reversible from the recorded fields.

Usage:
  python tests/watercup/consolidate_duplicate_gates.py            report
  python tests/watercup/consolidate_duplicate_gates.py --apply
"""
from __future__ import annotations

import collections
import json
import os
import sys

GATES = os.environ.get("WATERCUP_GATES", r"C:\Users\eman5\slermes\tests\watercup\gates")


def choose_keeper(entries):
    for name, d in entries:
        if d.get("classification") == "PORTED":
            return name
    for name, _d in entries:
        if name.startswith("real__"):
            return name
    return sorted(name for name, _d in entries)[0]


def main() -> int:
    apply = "--apply" in sys.argv
    groups = collections.defaultdict(list)
    for name in sorted(os.listdir(GATES)):
        path = os.path.join(GATES, name, "gate.json")
        if not os.path.isfile(path):
            continue
        try:
            d = json.load(open(path, encoding="utf-8"))
        except Exception:
            continue
        mod, fn = d.get("py_module") or "", d.get("py_fn") or ""
        if not mod or not fn:
            continue
        groups[(mod, fn)].append((name, d, path))

    dups = {k: v for k, v in groups.items() if len(v) > 1}
    redundant = sum(len(v) - 1 for v in dups.values())
    disagree = sum(1 for v in dups.values() if len({d.get("classification") for _, d, _ in v}) > 1)
    print(f"bindings: {len(groups)} | with >1 dir: {len(dups)} | redundant dirs: {redundant} | "
          f"groups disagreeing on classification: {disagree}")
    if not apply:
        print("\n(report only; pass --apply to mark the redundant dirs DUPLICATE)")
        for k, v in list(dups.items())[:5]:
            keeper = choose_keeper([(n, d) for n, d, _ in v])
            print(f"  {k[1]}: keep {keeper}")
            for n, d, _ in v:
                if n != keeper:
                    print(f"      duplicate {n} [{d.get('classification')}]")
        return 0

    marked = 0
    for _k, entries in dups.items():
        keeper = choose_keeper([(n, d) for n, d, _ in entries])
        for name, d, path in entries:
            if name == keeper:
                d["supersedes"] = sorted(n for n, _d, _p in entries if n != keeper)
                json.dump(d, open(path, "w", encoding="utf-8"), indent=2)
                continue
            if d.get("classification") == "DUPLICATE":
                continue
            d["previous_classification"] = d.get("classification")
            if d.get("relabel_note"):
                d["previous_relabel_note"] = d["relabel_note"]
            d["classification"] = "DUPLICATE"
            d["superseded_by"] = keeper
            d["relabel_note"] = (
                f"duplicate binding: this directory and {keeper} both point at "
                f"{d.get('py_module')}:{d.get('py_fn')}. Only one claim per function may be counted, and "
                f"{keeper} is the keeper (PORTED wins, then the real__ gap marker). This dir still runs; it "
                "just no longer contributes an independent row to the board."
            )
            json.dump(d, open(path, "w", encoding="utf-8"), indent=2)
            marked += 1
    print(f"\nmarked DUPLICATE: {marked}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
