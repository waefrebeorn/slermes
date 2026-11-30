#!/usr/bin/env python3
"""audit_double_encoded.py -- fields that carry JSON TEXT where the port expects a value.

cron_delivery_preds held `"cfg": "{\\"cron\\":...}"` -- a JSON string containing JSON. The harness passed the string to
the port, which saw "not an object" and answered its default; the oracle passed the string to python, whose .get() raised
and whose except clause answered the same default. Both wrong, both agreeing, so `notify: false` graded as enabled and
the whole predicate was untested.

The signal is mechanical: a field whose value is a STRING that itself parses to an object or array. That is either (a) a
deliberate text payload the port parses itself -- fine, if the harness really parses it -- or (b) a serialization mistake
that turns a structured input into an opaque one. This audit cannot tell which, so it reports the areas and the fields,
densest first, for review.

Read-only.
"""
from __future__ import annotations

import glob
import json
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
FIX = os.path.join(REPO, "tests", "fixtures")


def records(path):
    text = open(path, encoding="utf-8", errors="replace").read()
    out = []
    for ln in text.split("\n"):
        ln = ln[:-1] if ln.endswith("\r") else ln
        if ln.strip():
            try:
                out.append(json.loads(ln))
            except ValueError:
                pass
    return out


def scan_value(v, path, hits):
    if isinstance(v, str):
        s = v.strip()
        if len(s) > 1 and s[0] in "[{":
            try:
                parsed = json.loads(s)
            except ValueError:
                return
            if isinstance(parsed, (dict, list)):
                hits.append(path)
    elif isinstance(v, dict):
        for k, sub in v.items():
            scan_value(sub, f"{path}.{k}" if path else str(k), hits)
    elif isinstance(v, list):
        for i, sub in enumerate(v):
            scan_value(sub, f"{path}[{i}]", hits)


def main() -> int:
    limit = 30
    args = sys.argv[1:]
    for i, a in enumerate(args):
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
    rows = []
    for fx in sorted(glob.glob(os.path.join(FIX, "*.jsonl"))):
        area = os.path.basename(fx)[:-6]
        recs = records(fx)
        if not recs:
            continue
        fields = {}
        for rec in recs:
            hits = []
            for k, v in rec.items():
                if k in ("out", "ret", "result", "answer", "trace", "state"):
                    continue
                scan_value(v, str(k), hits)
            for h in hits:
                fields[h] = fields.get(h, 0) + 1
        if fields:
            top = max(fields.values())
            rows.append((top, len(recs), area, sorted(fields.items(), key=lambda kv: -kv[1])[:3]))
    rows.sort(reverse=True)
    for top, n, area, fields in rows[:limit]:
        desc = ", ".join(f"{f} x{c}" for f, c in fields)
        print(f"{area:46s} {top:4d}/{n:4d} rows  {desc}")
    print(f"\n{len(rows)} area(s) hold JSON text inside a field")
    return 0


if __name__ == "__main__":
    sys.exit(main())
