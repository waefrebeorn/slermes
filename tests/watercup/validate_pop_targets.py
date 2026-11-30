#!/usr/bin/env python3
"""Validate a sample of audit_pop_targets' MISSING_SYMBOL rows by hand-checking the target.

Anchored search only: `def X(`, `class X(`, `class X:`, `X =`, `X:` (annotated) -- a bare
substring match would repeat the mistake that made `class SkillsHub` look present when only
`SkillsHubFetchBlocked` existed.
"""
import os
import random
import re
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__))))
import audit_pop_targets as ap  # noqa: E402


def bad_rows():
    rows = []
    for base in ("src", "lib"):
        for root, _d, fs in os.walk(os.path.join(ap.REPO, base)):
            for f in fs:
                if not f.endswith(".c"):
                    continue
                cp = os.path.join(root, f)
                txt = open(cp, encoding="utf-8", errors="replace").read()
                for m in ap.MARKER.finditer(txt):
                    c_sym, pf, ps = m.group(1), m.group(2), m.group(3)
                    if not pf.endswith(".py"):
                        continue
                    full = os.path.join(ap.PY_ROOT, pf)
                    if not os.path.isfile(full):
                        rows.append(("FILE", cp, c_sym, pf, ps))
                        continue
                    names = ap.defined_symbols(full) or set()
                    if not (ps.split(".")[0] in names or ps in names):
                        rows.append(("SYM", cp, c_sym, pf, ps))
    return rows


def anchored_probable(py_path: str, sym: str) -> bool:
    tgt = sym.split(".")[0]
    if not os.path.isfile(py_path):
        return False
    txt = open(py_path, encoding="utf-8", errors="replace").read()
    pats = [
        rf"^\s*(async\s+)?def\s+{re.escape(tgt)}\s*\(",
        rf"^\s*class\s+{re.escape(tgt)}\s*[\(:]",
        rf"^{re.escape(tgt)}\s*=",
        rf"^{re.escape(tgt)}\s*:",
    ]
    return any(re.search(p, txt, re.M) for p in pats)


def main() -> int:
    rows = bad_rows()
    print(f"bad rows: {len(rows)}")
    random.seed(11)
    n = min(8, len(rows))
    agree = 0
    for kind, cp, c_sym, pf, ps in random.sample(rows, n):
        full = os.path.join(ap.PY_ROOT, pf)
        present = anchored_probable(full, ps) if kind == "SYM" else os.path.isfile(full)
        verdict = "AUDIT WRONG" if present else "confirmed"
        agree += 0 if present else 1
        print(f"  {kind:4s} {os.path.basename(cp):26s} {c_sym[:30]:30s} -> {pf}:{ps[:28]:28s} {verdict}")
    print(f"confirmed {agree}/{n}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
