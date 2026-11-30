#!/usr/bin/env python3
"""audit_case_breadth.py -- how many DISTINCT inputs does each fixture actually contain?

A fixture with 40 cases and 1 distinct input grades one behaviour 40 times. The mutation audit cannot see this: corrupting
a field in the single input still gets caught, so the area reports ALL_FIELDS and looks strong. Coverage of the INPUT space
is a different question from sensitivity to a corrupted field, and only the fixture can answer it.

Reads fixtures only -- no binaries, no oracles -- so it is safe to run while a sweep or a bake is in flight.
Exit 0 always; the numbers are the product.
"""
from __future__ import annotations

import json
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FIXTURES = os.path.join(REPO, "tests", "fixtures")


def main() -> int:
    rows = []
    for name in sorted(os.listdir(FIXTURES)):
        if not name.endswith(".jsonl"):
            continue
        area = name[:-6]
        cases = 0
        ins = set()
        funcs = set()
        for line in open(os.path.join(FIXTURES, name), encoding="utf-8", errors="replace"):
            line = line.strip()
            if not line:
                continue
            try:
                rec = json.loads(line)
            except Exception:
                continue
            cases += 1
            funcs.add(rec.get("func"))
            # The input is NOT always "in": cfgturn varies `limit`, file_operations_native varies `path`, many harnesses
            # carry the case in `tag`/`type`/`mode`. Fingerprint everything except the answer, which is the only honest
            # definition of "what was asked".
            payload = {k: v for k, v in rec.items() if k not in ("out", "ret", "result", "answer")}
            ins.add(json.dumps(payload, sort_keys=True))
        if cases >= 5 and len(ins) < cases * 0.5:
            rows.append((cases - len(ins), area, len(ins), len(funcs)))
    rows.sort(reverse=True)
    print(f"{'area':46s} {'cases':>6s} {'distinct_in':>12s} {'funcs':>6s}")
    for cases, area, nin, nfuncs in rows:
        print(f"{area:46s} {cases:6d} {nin:12d} {nfuncs:6d}")
    print(f"\n{len(rows)} area(s) where fewer than half the cases are distinct inputs")
    return 0


if __name__ == "__main__":
    sys.exit(main())
