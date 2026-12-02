#!/usr/bin/env python3
"""diagnose_nondiscriminating.py -- why a gate cannot tell right from wrong.

NON_DISCRIMINATING is the water-cup's second-largest bucket and the least
actionable as a bare number: "every input produced one cup" is true of a gate
whose port is perfect, of a gate whose fixture axis is meaningless, and of a gate
whose fixtures point at files that do not exist -- and the three need different
work. This separates them mechanically.

    python tests/watercup/diagnose_nondiscriminating.py

Writes tests/watercup/build/nondiscriminating.json:
    {gate, py_module, py_fn, cause, detail}

Causes:
  PATH_FIXTURES_MISSING  every input is an absolute path, none exists -- a reader
                         takes the same not-found branch every time. (Materialising
                         the files does NOT fix this: measured, the answer usually
                         does not depend on file CONTENT, so the fixture axis
                         itself is wrong and needs a redesign per function.)
  FLAG_ONLY_AXIS         the inputs are booleans / short tokens and the target's
                         answer does not depend on them.
  CONSTANT_ANSWER        the fixtures are ordinary values, so the function really
                         does return one thing for all of them (nothing to prove).
"""
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
GATES = os.path.join(HERE, "gates")
BUILD = os.path.join(HERE, "build")
RESULTS = os.path.join(BUILD, "results.jsonl")
OUT = os.path.join(BUILD, "nondiscriminating.json")


def looks_abs_path(v):
    if not isinstance(v, str) or len(v) < 6:
        return False
    return v.startswith("/") or (len(v) > 2 and v[1] == ":" and v[2] in "/\\")


def load_nd():
    gates = []
    with open(RESULTS, encoding="utf-8") as fh:
        for line in fh:
            line = line.strip()
            if not line:
                continue
            row = json.loads(line)
            if row.get("verdict") == "NON_DISCRIMINATING":
                gates.append(row["gate"])
    return gates


def classify(meta):
    inputs = meta.get("inputs") or []
    paths = [v for v in inputs if looks_abs_path(v)]
    if paths and len(paths) == len(inputs) and not any(os.path.exists(v) for v in paths):
        return "PATH_FIXTURES_MISSING", "%d absolute path fixture(s), none exists" % len(paths)
    if all(isinstance(v, bool) or (isinstance(v, str) and len(v) <= 3) for v in inputs):
        return "FLAG_ONLY_AXIS", "inputs %r cannot move the answer" % (inputs[:3],)
    return "CONSTANT_ANSWER", "ordinary fixtures, one answer"


def main():
    rows = []
    for gate in load_nd():
        gj = os.path.join(GATES, gate, "gate.json")
        if not os.path.exists(gj):
            continue
        with open(gj, encoding="utf-8") as fh:
            meta = json.load(fh)
        cause, detail = classify(meta)
        rows.append({"gate": gate, "py_module": meta.get("py_module"),
                     "py_fn": meta.get("py_fn"), "cause": cause, "detail": detail})

    os.makedirs(BUILD, exist_ok=True)
    with open(OUT, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(rows, fh, indent=1)
        fh.write("\n")

    counts = {}
    for r in rows:
        counts[r["cause"]] = counts.get(r["cause"], 0) + 1
    print("%d non-discriminating gate(s):" % len(rows))
    for cause, n in sorted(counts.items(), key=lambda kv: -kv[1]):
        print("  %4d  %s" % (n, cause))
    print("written: tests/watercup/build/nondiscriminating.json")
    return 0


if __name__ == "__main__":
    sys.exit(main())
