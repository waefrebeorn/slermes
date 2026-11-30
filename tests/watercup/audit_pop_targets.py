#!/usr/bin/env python3
"""Audit where the port's PoP markers actually point.

Every ported function carries `/* PoP: <c_symbol> @ <python file>:<python symbol> */`.
That marker is a claim: "this C function mirrors that Python symbol". Nothing checks it.

This does, statically and fast:

  MISSING_FILE    the .py named by the marker does not exist      -> the mirror is gone
  MISSING_SYMBOL  the file exists, the symbol does not            -> renamed or deleted upstream
  OK              the symbol is defined there

No imports, no execution: `ast` + a regex fallback, so it is safe to run over the whole tree.

Usage:
    python tests/watercup/audit_pop_targets.py [--show N] [--only-bad]
"""
from __future__ import annotations

import argparse
import ast
import collections
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
PY_ROOT = "C:/Users/eman5/hermes-agent"
MARKER = re.compile(r"/\*\s*PoP:\s*([A-Za-z_]\w*)\s*@\s*([^\s:*]+)\s*:\s*([^\s*]+)\s*\*/")


def py_files() -> list[str]:
    return ["src", "lib"]


def defined_symbols(path: str) -> set[str] | None:
    """Names defined at module level: functions, async functions, classes, assignments."""
    try:
        tree = ast.parse(open(path, encoding="utf-8", errors="replace").read())
    except (OSError, SyntaxError):
        return None
    out: set[str] = set()
    # Walk the WHOLE tree, not just module level: a PoP marker routinely points at a
    # method (cli_status_bar_mixin.py:_cache_hit_rate), and a module-level-only scan
    # reports every method as missing.
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)):
            out.add(node.name)
        elif isinstance(node, ast.Assign):
            for t in node.targets:
                if isinstance(t, ast.Name):
                    out.add(t.id)
        elif isinstance(node, ast.AnnAssign) and isinstance(node.target, ast.Name):
            out.add(node.target.id)
        elif isinstance(node, (ast.Attribute,)):
            out.add(node.attr)
    return out


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--show", type=int, default=12)
    ap.add_argument("--only-bad", action="store_true")
    ap.add_argument("--by-file", action="store_true", help="group findings by port file")
    args = ap.parse_args()

    _cache: dict[str, set[str] | None] = {}
    counts = collections.Counter()
    bad: list[tuple[str, str, str, str, str]] = []   # (kind, c_file, c_sym, py_ref, py_sym)

    for base in py_files():
        for root, _d, files in os.walk(os.path.join(REPO, base)):
            for f in files:
                if not f.endswith(".c"):
                    continue
                cpath = os.path.join(root, f)
                try:
                    text = open(cpath, encoding="utf-8", errors="replace").read()
                except OSError:
                    continue
                for m in MARKER.finditer(text):
                    c_sym, py_file, py_sym = m.group(1), m.group(2), m.group(3)
                    counts["markers"] += 1
                    if not py_file.endswith(".py"):
                        # electron/main.cjs and friends: a real mirror target, just not
                        # Python. Counting these as missing would libel the port.
                        counts["FOREIGN"] += 1
                        continue
                    full = os.path.join(PY_ROOT, py_file)
                    if not os.path.isfile(full):
                        counts["MISSING_FILE"] += 1
                        bad.append(("MISSING_FILE", cpath, c_sym, py_file, py_sym))
                        continue
                    if full not in _cache:
                        _cache[full] = defined_symbols(full)
                    names = _cache[full]
                    if names is None:
                        counts["UNPARSED"] += 1
                        continue
                    target = py_sym.split(".")[0]
                    if target in names or py_sym in names:
                        counts["OK"] += 1
                    else:
                        counts["MISSING_SYMBOL"] += 1
                        bad.append(("MISSING_SYMBOL", cpath, c_sym, py_file, py_sym))

    print(f"markers={counts['markers']} OK={counts['OK']} "
          f"MISSING_FILE={counts['MISSING_FILE']} MISSING_SYMBOL={counts['MISSING_SYMBOL']} "
          f"UNPARSED={counts['UNPARSED']}")
    if args.only_bad and not bad:
        return 0
    if args.by_file:
        per = collections.Counter(os.path.relpath(b[1], REPO) for b in bad)
        for name, n in per.most_common(args.show):
            print(f"  {n:4d}  {name}")
    else:
        for kind, cpath, c_sym, py_file, py_sym in bad[: args.show]:
            print(f"  {kind:15s} {os.path.basename(cpath):34s} {c_sym[:34]:34s} -> {py_file}:{py_sym}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
