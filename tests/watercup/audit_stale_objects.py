#!/usr/bin/env python3
"""audit_stale_objects.py -- sources newer than the .o a harness links.

bake_all_oracles links prebuilt objects. When src/x.c is edited and src/x.o is not rebuilt, every harness that links it
keeps grading the OLD code while the tree shows the new source -- and a fix looks inert. That happened today with
port_update_pause_record.c (.c at 03:19, .o at 18:33 the day before): three bakes reported the old behaviour.

The tree has no header-dependency tracking, so this only compares mtimes of the .c/.o pair; a header edit is invisible to
it (rebuild everything after a header change, as the Makefile always required).

Read-only. Exit 0; the list is the product, worst gap first.
"""
from __future__ import annotations

import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ROOTS = ("src", "lib")


def main() -> int:
    rows = []
    for root in ROOTS:
        for dirpath, _dirs, files in os.walk(os.path.join(REPO, root)):
            for f in files:
                if not f.endswith(".o"):
                    continue
                obj = os.path.join(dirpath, f)
                src = obj[:-2] + ".c"
                if not os.path.isfile(src):
                    continue
                so, oo = os.stat(src).st_mtime, os.stat(obj).st_mtime
                if so > oo:
                    rows.append((so - oo, os.path.relpath(src, REPO), so, oo))
    rows.sort(reverse=True)
    print(f"{'source':58s} {'stale_by_s':>11s}")
    for gap, rel, _so, _oo in rows:
        print(f"{rel:58s} {gap:11.0f}")
    print(f"\n{len(rows)} object(s) older than their source; rebuild before trusting a verdict from them")
    return 0


if __name__ == "__main__":
    sys.exit(main())
