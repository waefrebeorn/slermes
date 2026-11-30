#!/usr/bin/env python3
"""audit_noc_headers.py -- headers that declare functions nothing defines.

There are ~1,900 `include/noc_*.h` files and no matching `.c` for most of them. A header is not a port: if nothing in the
tree defines its prototypes (and it is not `static inline`), every one of them is API surface that cannot link. That is a
DEAD_PATH dressed as work -- and because the headers compile, nothing complains.

The symbol index is build/.dupes_symbols.json, which records the defined symbols of every object ("d": [[name, kind]]),
so this needs no `nm` pass over 10,000 objects.

Reports, per header: declared / defined / inline counts, and names exactly which declarations are unresolved. Read-only.
"""
from __future__ import annotations

import glob
import json
import os
import re
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
INDEX = os.path.join(REPO, "build", ".dupes_symbols.json")
INCLUDE = os.path.join(REPO, "include")

# `int foo(...)` / `const char *foo(...)` at the start of a line; skip control flow and macro lines.
PROTO = re.compile(r"^[A-Za-z_][A-Za-z0-9_ \t\*]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\([^;{]*\)\s*;", re.M)
STATIC_INLINE = re.compile(r"static\s+inline[^;{]*?\b([A-Za-z_][A-Za-z0-9_]*)\s*\(", re.S)
NOT_A_FUNC = {"if", "for", "while", "switch", "return", "sizeof"}


def defined_symbols() -> set[str]:
    with open(INDEX, encoding="utf-8") as fh:
        index = json.load(fh)
    out = set()
    for _obj, rec in index.items():
        for name, _kind in rec.get("d") or []:
            out.add(name)
    return out


def main() -> int:
    have = defined_symbols()
    rows = []
    total_decl = total_dead = 0
    for path in sorted(glob.glob(os.path.join(INCLUDE, "noc_*.h"))):
        src = open(path, encoding="utf-8", errors="replace").read()
        inline = {m.group(1) for m in STATIC_INLINE.finditer(src)}
        decls = [m.group(1) for m in PROTO.finditer(src) if m.group(1) not in NOT_A_FUNC]
        if not decls:
            continue
        # macro-defined bodies (a header may implement via #define) count as implemented
        dead = [d for d in decls if d not in have and d not in inline
                and not re.search(r"#\s*define\s+" + re.escape(d) + r"\b", src)]
        total_decl += len(decls)
        total_dead += len(dead)
        if dead:
            rows.append((len(dead), len(decls), os.path.basename(path), dead))
    rows.sort(reverse=True)
    for nd, nt, name, dead in rows[:40]:
        print(f"{name:44s} {nd:3d}/{nt:3d} unresolved  {', '.join(dead[:4])}")
    print(f"\n{len(rows)} header(s) with unresolved declarations; {total_dead} of {total_decl} prototypes have no definition")
    if len(rows) > 40:
        print(f"(showing the 40 worst of {len(rows)})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
