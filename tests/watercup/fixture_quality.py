#!/usr/bin/env python3
"""fixture_quality.py -- can this gate's fixture tell a correct port from a wrong one?

A gate whose every input is a generator placeholder ("hello", "world", "",
"test123", "NULL") cannot discriminate: whatever the port answers, the twin
answers something else for reasons that have nothing to do with parity. Those
gates are real harnesses over empty evidence, and they dominate the fleet --
measured 2026-12-02: 5,702 of 6,231 port gates (91.5%) carry placeholder-only
inputs, so a raw "ported match N/M" line is 91% noise in either direction.

This classifies each gate's INPUT SET (never its verdict) into:

  placeholder   -- every input is in the generator's placeholder vocabulary
  substantive   -- at least one input is anything else (a real value, a JSON
                   document, a tab-encoded record, an edge case)

Usage:
    python tests/watercup/fixture_quality.py                # table + totals
    python tests/watercup/fixture_quality.py --json         # machine-readable
    python tests/watercup/fixture_quality.py --by-class     # split per classification
"""
from __future__ import annotations

import argparse
import collections
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GATES = os.path.join(HERE, "gates")

# The generator's placeholder vocabulary. Kept as an explicit set, not a
# heuristic: a gate that feeds a real status string ("reset") must NOT be
# classified placeholder just because the string is short.
PLACEHOLDER_INPUTS = frozenset({
    "hello", "world", "", "test123", "null",
})


def gate_inputs(gate_dir):
    path = os.path.join(GATES, gate_dir, "gate.json")
    try:
        with open(path, encoding="utf-8") as f:
            g = json.load(f)
    except Exception:
        return None, {}
    return g.get("inputs") or [], g


def is_placeholder(inputs):
    if not inputs:
        return True
    for x in inputs:
        s = str(x).strip()
        if s.lower() not in PLACEHOLDER_INPUTS:
            return False
    return True


def classify_all():
    """gate -> dict(inputs, quality, classification, subsystem)."""
    out = {}
    for name in sorted(os.listdir(GATES)):
        if not os.path.isfile(os.path.join(GATES, name, "gate.json")):
            continue
        inputs, g = gate_inputs(name)
        if inputs is None:
            out[name] = {"quality": "unreadable", "classification": "?",
                         "subsystem": "?", "inputs": 0}
            continue
        out[name] = {
            "quality": "placeholder" if is_placeholder(inputs) else "substantive",
            "classification": g.get("classification", "legacy"),
            "subsystem": g.get("subsystem", "?"),
            "inputs": len(inputs),
        }
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--by-class", action="store_true")
    ap.add_argument("--prefix", default="port__",
                    help="gate-name prefix to report (default port__; '' for all)")
    args = ap.parse_args()

    data = classify_all()
    if args.prefix:
        data = {k: v for k, v in data.items() if k.startswith(args.prefix)}

    quality = collections.Counter(v["quality"] for v in data.values())
    by_class = collections.defaultdict(collections.Counter)
    for v in data.values():
        by_class[v["classification"]][v["quality"]] += 1

    if args.json:
        print(json.dumps({"prefix": args.prefix, "gates": len(data),
                          "quality": dict(quality),
                          "by_classification": {k: dict(c) for k, c in by_class.items()}},
                         indent=1))
        return 0

    print(f"gates: {len(data)} (prefix {args.prefix!r})")
    for k in ("substantive", "placeholder", "unreadable"):
        if quality.get(k):
            print(f"  {k:12s} {quality[k]:6d}")
    if args.by_class:
        print()
        print(f"  {'classification':16s} {'substantive':>12s} {'placeholder':>12s}")
        for cls in sorted(by_class):
            c = by_class[cls]
            print(f"  {cls:16s} {c.get('substantive', 0):12d} {c.get('placeholder', 0):12d}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
