#!/usr/bin/env python3
"""audit_oracle_siblings.py -- hop from a known bug to its siblings across every oracle.

The blueprint_plugins defect was not a wrong comparison, it was a comparison that never RAN: the harness emits
"family":"ph", the oracle dispatched on "placeholders", and eight cases fell through every branch while the oracle still
printed "0 mismatches". That is an EDGE between two files (the literal the oracle tests, the literal the harness emits),
and every other oracle carrying the same mismatched edge has the same hole.

This walks that edge across the whole tree, statically:

  1. for each oracle, find dispatch literals -- `c.get("family") == "lit"`, `fn == 'lit'`, `kind in ("a","b")`, and the
     dict-keyed tables `{"lit": ...}[label]`;
  2. for each harness, collect the values it actually emits for the same key (from the recorded fixture, so nothing has
     to be compiled or executed);
  3. report oracles whose literal set and harness value set do not overlap, and oracles with literals the harness never
     emits (a dead branch) or harness values no literal covers (an ungraded case).

Exit code 1 when something is found, so it can be a gate.
"""
from __future__ import annotations

import ast
import json
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TESTS = os.path.join(REPO, "tests")
FIXTURES = os.path.join(TESTS, "fixtures")
KEYS = ("family", "fn", "func", "kind", "tag", "case_type", "op")


def _lit(node):
    if isinstance(node, ast.Constant) and isinstance(node.value, str):
        return node.value
    return None


def _dispatch_literals(path):
    """String literals this oracle compares a dispatch key against."""
    src = open(path, encoding="utf-8", errors="replace").read()
    try:
        tree = ast.parse(src)
    except SyntaxError:
        return set(), True
    lits = set()
    for node in ast.walk(tree):
        if isinstance(node, ast.Compare):
            subject = node.left
            names = set()
            for sub in ast.walk(subject):
                if isinstance(sub, ast.Constant) and isinstance(sub.value, str):
                    names.add(sub.value)
                if isinstance(sub, ast.Attribute):
                    names.add(sub.attr)
            if not (names & set(KEYS)):
                continue
            for comp in node.comparators:
                for sub in ast.walk(comp):
                    v = _lit(sub)
                    if v is not None:
                        lits.add(v)
        elif isinstance(node, ast.Subscript) and isinstance(node.ctx, ast.Load):
            # {"lit": ...}[label] tables
            val = node.value
            if isinstance(val, ast.Dict):
                for k in val.keys:
                    v = _lit(k) if k is not None else None
                    if v is not None:
                        lits.add(v)
    return lits, False


def _emitted(area):
    """Values the harness emitted for the dispatch key, taken from the recorded fixture."""
    fx = os.path.join(FIXTURES, area + ".jsonl")
    if not os.path.isfile(fx):
        return None
    vals = set()
    for line in open(fx, encoding="utf-8", errors="replace").read().splitlines():
        line = line.strip()
        if not line:
            continue
        try:
            rec = json.loads(line)
        except ValueError:
            continue
        if not isinstance(rec, dict):
            continue
        for k in KEYS:
            v = rec.get(k)
            if isinstance(v, str):
                vals.add(v)
    return vals


def main() -> int:
    areas = sorted(a[7:-3] for a in os.listdir(TESTS)
                   if a.startswith("oracle_") and a.endswith(".py"))
    findings = []
    checked = 0
    for area in areas:
        oracle = os.path.join(TESTS, "oracle_" + area + ".py")
        emitted = _emitted(area)
        if emitted is None:
            continue
        lits, broken = _dispatch_literals(oracle)
        if broken:
            findings.append((area, "ORACLE SYNTAX ERROR", ""))
            continue
        if not lits or not emitted:
            continue
        checked += 1
        dead = sorted(lits - emitted)
        ungraded = sorted(emitted - lits)
        # Only a finding when the two sets MISS each other: a literal the harness never emits on its own is usually a
        # second family name the same oracle handles for another harness, but a total miss means nothing is compared.
        if not (lits & emitted):
            findings.append((area, "NO OVERLAP", f"oracle={sorted(lits)[:4]} harness={sorted(emitted)[:4]}"))
        elif len(dead) > len(lits) // 2:
            findings.append((area, "MOSTLY DEAD LITERALS", f"dead={dead[:4]} of {len(lits)}"))
        elif ungraded:
            findings.append((area, "UNGRADED VALUES", f"harness emits {ungraded[:4]} with no branch"))
    for area, kind, detail in findings:
        print(f"{kind:22s} {area:36s} {detail}")
    print(f"\nchecked {checked} oracle(s) with dispatch literals; {len(findings)} finding(s)")
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
