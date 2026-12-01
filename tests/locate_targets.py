#!/usr/bin/env python3
"""locate_targets.py -- for an oracle whose target path no longer exists, find the file that DEFINES its symbols.

The alternative was guessing ("tools/delegate_tool_continue.py probably became agent/subagents/continuation.py") and
checking afterwards. Three of ten guesses had a symbol overlap of zero, which is the same as no evidence: a wrong path
that exists is worse than a missing path, because the area bakes and measures the wrong file.

So this goes the other way: collect the names the oracle drives, index every `def` in the quarry once, and report which
files define them. A file that defines most of them is the moved home -- add it to RENAMES. If nothing defines them, the
code was deleted, and the area belongs in tests/oracle_quarantine (Class D), not in RENAMES.

Usage:
    python tests/locate_targets.py --area transcription_flow
    python tests/locate_targets.py --from-reds .testbin/reds8.tsv --min-cover 0.6
"""
from __future__ import annotations

import argparse
import ast
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)

import quarry_paths as qp  # noqa: E402
import audit_stub_coverage as A  # noqa: E402

INDEX_CACHE = os.path.join(os.path.dirname(HERE), ".testbin", "def_index.json")


def build_index(force: bool = False) -> dict[str, list[str]]:
    """{def name: [quarry-relative file, ...]} for every .py in the quarry. Cached; ~13k files."""
    if not force and os.path.isfile(INDEX_CACHE):
        try:
            return json.load(open(INDEX_CACHE, encoding="utf-8"))
        except Exception:
            pass
    idx: dict[str, list[str]] = {}
    for rel in qp._tracked():
        if not rel.endswith(".py"):
            continue
        full = os.path.join(qp.QUARRY, rel.replace("/", os.sep))
        try:
            tree = ast.parse(open(full, encoding="utf-8", errors="replace").read())
        except Exception:
            continue
        for n in ast.walk(tree):
            if isinstance(n, (ast.FunctionDef, ast.AsyncFunctionDef)):
                idx.setdefault(n.name, []).append(rel)
    os.makedirs(os.path.dirname(INDEX_CACHE), exist_ok=True)
    json.dump(idx, open(INDEX_CACHE, "w", encoding="utf-8"))
    return idx


def driven(area: str) -> set[str]:
    f = os.path.join(HERE, f"oracle_{area}.py")
    if not os.path.isfile(f):
        return set()
    text = open(f, encoding="utf-8", errors="replace").read()
    tree = ast.parse(text)
    return {n.value for n in ast.walk(tree) if isinstance(n, ast.Constant) and isinstance(n.value, str)}


def locate(area: str, idx: dict[str, list[str]]) -> list[tuple[str, int, int, list[str]]]:
    # Only constants that are ALSO defs in the quarry: an oracle carries hundreds of strings (seam names, fixture
    # keys, log text), and scoring against all of them produced 176 "symbols" for a 12-function area -- 5% coverage
    # everywhere, which reads like "everywhere is a bad match" instead of "the scorer is counting noise".
    names = {n for n in driven(area) if n in idx}
    if not names:
        return []
    # A file can define the same name twice (nested defs), so collect into a SET; and tests/ files define
    # same-named helpers constantly, so they are not candidate homes for production code.
    scored: dict[str, set[str]] = {}
    for n in names:
        for rel in idx.get(n, []):
            if rel.startswith("tests/"):
                continue
            scored.setdefault(rel, set()).add(n)
    out = []
    for rel, hit in scored.items():
        out.append((rel, len(hit), len(names), sorted(hit)))
    out.sort(key=lambda r: -r[1])
    return out[:6]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--area")
    ap.add_argument("--from-reds")
    ap.add_argument("--min-cover", type=float, default=0.6)
    ap.add_argument("--rebuild", action="store_true")
    a = ap.parse_args()
    idx = build_index(a.rebuild)

    areas: list[str] = []
    if a.area:
        areas = [a.area]
    elif a.from_reds:
        for line in open(a.from_reds, encoding="utf-8", errors="replace"):
            p = line.rstrip("\n").split("\t")
            if len(p) > 2 and p[2] == "SILENT":
                areas.append(p[0])
    else:
        ap.error("--area or --from-reds required")

    for area in areas:
        rows = locate(area, idx)
        if not rows:
            print(f"{area}: no driven names could be read")
            continue
        best = rows[0]
        cover = best[1] / best[2] if best[2] else 0
        verdict = "MOVE" if cover >= a.min_cover else "REMOVED?"
        print(f"{area}: {verdict} cover={cover:.0%} ({best[1]}/{best[2]}) -> {best[0]}")
        for rel, hit, total, names in rows[1:4]:
            print(f"      alt {hit}/{total} {rel}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
