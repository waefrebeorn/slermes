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

THIS IS A LEAD GENERATOR, NOT A GATE, and it says so because it earned that: three findings sampled at random
(w30_messages_29cf8f_p2, w7_webdeps_8ac7d6, web_server_flow, w34_egress_308cfb) were ALL false positives, each for a
different reason -- dispatch through a twelve-branch `if f == ...` chain on a local, dispatch on a local `op`, dispatch
through a module-level dict table, and dispatch through an INLINE dict of handlers. Static literal extraction has to model
all of those before it can distinguish "no branch" from "branch I could not see". It always exits 0: a finding here is a
place to LOOK, and treating it as a failure would burn fixing budget on ghosts -- which is the failure mode this whole
file exists to prevent.
"""
from __future__ import annotations

import ast
import json
import os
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
KEYS = ("family", "fn", "func", "kind", "tag", "case_type", "op")


def _lit(node):
    if isinstance(node, ast.Constant) and isinstance(node.value, str):
        return node.value
    return None


def _key_of(node):
    """If `node` reads a dispatch key -- c.get("func"), c["func"], rec.get('family') -- return that key."""
    if isinstance(node, ast.Call):
        f = node.func
        if isinstance(f, ast.Attribute) and f.attr == "get" and node.args:
            k = node.args[0]
            if isinstance(k, ast.Constant) and isinstance(k.value, str) and k.value in KEYS:
                return k.value
    if isinstance(node, ast.Subscript):
        sl = node.slice
        if isinstance(sl, ast.Constant) and isinstance(sl.value, str) and sl.value in KEYS:
            return sl.value
    # A LOCAL copy of the key: `op = r.get("op")` then `if op == "contains":`. Ignoring bare names reported
    # w7_webdeps_8ac7d6 as leaving four ops ungraded when the oracle handles every one of them at lines 43-53, which is
    # the same false-positive class the previous version produced for twelve-family dispatch on `func`.
    if isinstance(node, ast.Name) and node.id in KEYS:
        return node.id
    return None


def _dispatch_literals(path):
    """{key: {literals}} for comparisons against a dispatch key, and {key: {...}} for dict tables keyed by it.

    The first version collected every string literal from any comparison that MENTIONED a key name anywhere, and pooled
    all keys' emitted values together. It reported w30_messages_29cf8f_p2 as NO OVERLAP while the oracle dispatches on
    `func` for twelve families -- a false positive of exactly the kind this file exists to find. Only a literal compared
    directly against a dispatch key counts.
    """
    src = open(path, encoding="utf-8", errors="replace").read()
    try:
        tree = ast.parse(src)
    except SyntaxError:
        return {}, True
    # Module-level tables the oracle dispatches through: `PY = {"host_header_middleware": ...}` then `if func not in PY`.
    tables = {}
    for node in tree.body:
        if isinstance(node, ast.Assign) and isinstance(node.value, ast.Dict):
            names = [t.id for t in node.targets if isinstance(t, ast.Name)]
            keys = {k.value for k in node.value.keys
                    if isinstance(k, ast.Constant) and isinstance(k.value, str)}
            if keys:
                for nm in names:
                    tables[nm] = keys
    out = {}
    for node in ast.walk(tree):
        if isinstance(node, ast.Compare):
            key = _key_of(node.left)
            if key is None:
                for sub in ast.walk(node.left):
                    key = _key_of(sub)
                    if key:
                        break
            if key is not None and len(node.ops) == 1 and isinstance(node.ops[0], (ast.In, ast.NotIn)):
                rhs = node.comparators[0]
                tbl = tables.get(rhs.id) if isinstance(rhs, ast.Name) else None
                if tbl:
                    out.setdefault(key, set()).update(tbl)
        continue
    for node in ast.walk(tree):
        if isinstance(node, ast.Compare):
            key = _key_of(node.left)
            if key is None:
                for sub in ast.walk(node.left):
                    key = _key_of(sub)
                    if key:
                        break
            if key is None:
                continue
            for comp in node.comparators:
                for sub in ast.walk(comp):
                    if isinstance(sub, ast.Constant) and isinstance(sub.value, str):
                        out.setdefault(key, set()).add(sub.value)
                    elif isinstance(sub, (ast.Tuple, ast.List, ast.Set)):
                        for elt in sub.elts:
                            if isinstance(elt, ast.Constant) and isinstance(elt.value, str):
                                out.setdefault(key, set()).add(elt.value)
    return out, False


def _emitted(area):
    """{key: values} the harness emitted, taken from the recorded fixture."""
    fx = os.path.join(FIXTURES, area + ".jsonl")
    if not os.path.isfile(fx):
        return None
    vals = {}
    for line in _records(open(fx, encoding="utf-8", errors="replace").read()):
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
                vals.setdefault(k, set()).add(v)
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
        lits_by_key, broken = _dispatch_literals(oracle)
        if broken:
            findings.append((area, "ORACLE SYNTAX ERROR", ""))
            continue
        if not lits_by_key or not emitted:
            continue
        checked += 1
        for key, lits in sorted(lits_by_key.items()):
            have = emitted.get(key) or set()
            if not have:
                continue                      # this oracle handles a key its harness does not emit
            dead = sorted(lits - have)
            ungraded = sorted(have - lits)
            if not (lits & have):
                findings.append((area, "NO OVERLAP", f"{key}: oracle={sorted(lits)[:4]} harness={sorted(have)[:4]}"))
            elif ungraded:
                findings.append((area, "UNGRADED VALUES", f"{key}: harness emits {ungraded[:4]} with no branch"))
    for area, kind, detail in findings:
        print(f"{kind:22s} {area:36s} {detail}")
    print(f"\nchecked {checked} oracle(s) with dispatch literals; {len(findings)} lead(s) to inspect by hand")
    return 0


if __name__ == "__main__":
    sys.exit(main())
