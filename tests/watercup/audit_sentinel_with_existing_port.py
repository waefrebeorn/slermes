#!/usr/bin/env python3
"""Find gates that declare a GAP sentinel while a C definition of the same function exists.

Three separate cases turned up the same way: unquote_dotenv_value, looks_like_opaque_credential and
_path_is_within all had a gate printing a sentinel, and two of the three had a working port sitting in the tree
(unquote_dotenv_value measured 16/16, looks_like_opaque_credential 20/20). A sentinel gate cannot distinguish
"not ported" from "ported but unwired" -- it returns its own name either way -- so those gates were reporting
mismatches against code that already agreed with Python.

This tool lists the population. It does NOT decide that each hit is a free win: a name match is not a port, and
some entries are generic names (ok, __getattr__) that match by coincidence. Each hit still has to be measured
against live Python before its gate is rewired -- that measurement is what separates "unwired port" from
"same-named but different function".

Output: counts by subsystem, plus a JSON list (--json PATH) of {gate, py_fn, c_file} for triage.

Usage: python tests/watercup/audit_sentinel_with_existing_port.py [--json PATH] [--list]
"""
from __future__ import annotations

import glob
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# Names too generic to mean anything on a match.
GENERIC = {"ok", "run", "main", "setup", "send", "close", "get", "set", "__getattr__", "handle", "init"}

DEF = re.compile(r"^\s*(?:[A-Za-z_][A-Za-z0-9_ \*]*?)\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;]*\)\s*\{", re.M)


def sentinel_gates() -> list[tuple[str, str]]:
    out = []
    for gj in glob.glob(os.path.join(REPO, "tests", "watercup", "gates", "*", "gate.json")):
        h = os.path.join(os.path.dirname(gj), "harness.c")
        if not os.path.isfile(h):
            continue
        try:
            if "gap_sentinel" not in open(h, encoding="utf-8", errors="replace").read():
                continue
            j = json.load(open(gj, encoding="utf-8"))
        except Exception:
            continue
        out.append((os.path.basename(os.path.dirname(gj)), j.get("py_fn") or j.get("c_fn") or ""))
    return out


def c_definitions(names: set[str]) -> dict[str, str]:
    idx: dict[str, str] = {}
    for f in glob.glob(os.path.join(REPO, "src", "**", "*.c"), recursive=True):
        text = open(f, encoding="utf-8", errors="replace").read()
        if not any(n in text for n in names):
            continue
        for m in DEF.finditer(text):
            name = m.group(1)
            if name in names and name not in idx:
                idx[name] = os.path.relpath(f, REPO)
    return idx


def main() -> int:
    gates = sentinel_gates()
    names = {p for _, p in gates if p and p not in GENERIC}
    idx = c_definitions(names)
    hits = [(g, p, idx[p]) for g, p in gates if p in idx]

    by_sub = {}
    for g, _p, f in hits:
        key = f.split(os.sep)[1] if os.sep in f else f
        by_sub[key] = by_sub.get(key, 0) + 1

    print(f"sentinel gates: {len(gates)}")
    print(f"  with a same-named C definition: {len(hits)}  (generic names excluded: {len(GENERIC)})")
    for k, v in sorted(by_sub.items(), key=lambda kv: -kv[1])[:12]:
        print(f"    {v:5}  src/{k}")
    if "--list" in sys.argv:
        for g, p, f in sorted(hits)[:80]:
            print(f"    {p:46} {f}")
    out = sys.argv[sys.argv.index("--json") + 1] if "--json" in sys.argv else None
    if out:
        json.dump([{"gate": g, "py_fn": p, "c_file": f} for g, p, f in hits],
                  open(out, "w", encoding="utf-8"), indent=1)
        print("wrote", out)
    print("\nA name match is not a port: measure each against live Python before rewiring its gate.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
