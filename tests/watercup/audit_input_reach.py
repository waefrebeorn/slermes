#!/usr/bin/env python3
"""audit_input_reach.py -- does the harness ever name the fields the fixture gives it?

cron_delivery_preds recorded 19 rows that all carried `in: {"is_dm": 0, "user_id": null}` while answering 0 or 1. The
answers tracked `fn`, never the arguments, because the harness read `is_dm` and `user_id` at the TOP LEVEL of the line and
bake had moved them under `in`. The port was never shown a single case; the oracle reconstructs its inputs the same way
and agrees, so the gate was green on two of the nineteen distinctions the fixture appeared to make.

Mechanical tell: take the keys inside the fixture's `in` object and look for them as string literals in the harness
source. A harness that never names them cannot be reading them. This is a reach test, not a proof -- a harness may read
an array by index, or build a name dynamically -- so the report is a worklist to open, not a verdict.

    audit_input_reach.py [--limit N] [--show N]
"""
from __future__ import annotations

import json
import os
import re
import sys
from collections import Counter

REPO = r"C:\Users\eman5\slermes"
FIX = os.path.join(REPO, "tests", "fixtures")
TESTS = os.path.join(REPO, "tests")
BIN = os.path.join(REPO, ".testbin", "bake_all")


def input_keys(area: str) -> set[str]:
    """Field names the fixture hands the harness, from the first rows that have an `in` object."""
    keys: set[str] = set()
    try:
        txt = open(os.path.join(FIX, area + ".jsonl"), encoding="utf-8", errors="replace").read()
    except OSError:
        return keys
    n = 0
    for ln in txt.replace("\r", "").split("\n"):
        ln = ln.strip()
        if not ln:
            continue
        try:
            d = json.loads(ln)
        except ValueError:
            continue
        inner = d.get("in")
        if isinstance(inner, dict):
            keys |= set(inner.keys())
            n += 1
        if n >= 3:
            break
    return keys


def main() -> int:
    args = sys.argv[1:]
    show = 15
    limit = 0
    for i, a in enumerate(args):
        if a == "--show" and i + 1 < len(args):
            show = int(args[i + 1])
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
    areas = sorted(x[:-6] for x in os.listdir(FIX) if x.endswith(".jsonl"))
    if limit:
        areas = areas[:limit]
    blind, checked, no_in = [], 0, 0
    for area in areas:
        src_path = os.path.join(TESTS, "t_port_" + area + ".c")
        if not os.path.isfile(src_path):
            continue
        keys = input_keys(area)
        if not keys:
            no_in += 1
            continue
        checked += 1
        try:
            src = open(src_path, encoding="utf-8", errors="replace").read()
        except OSError:
            continue
        named = {k for k in keys if k in src}
        if not named:
            blind.append((area, len(keys), sorted(keys)[:6]))
    blind.sort(key=lambda r: -r[1])
    print(f"{checked} harness(es) with an `in` object, {no_in} without")
    for area, n, sample in blind[:show]:
        print(f"  {area:44s} {n:3d} input field(s), none named in the harness   e.g. {', '.join(sample)}")
    print(f"\n{len(blind)} harness(es) never name a single input field their fixture provides")
    return 0


if __name__ == "__main__":
    sys.exit(main())
