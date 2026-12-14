#!/usr/bin/env python3
"""Classify the NOEXE areas: does the harness build at all?

bake.discover() is fixtures ∩ harnesses, so an area with a harness and no fixture never
gets built or measured. This calls the builder directly for every NOORACLE area with no
binary and records what it says, so the 260 become a work list instead of a number.
"""
import json
import os
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "tests"))
os.chdir(REPO)
import bake_all_oracles as bake  # noqa: E402

rows = [l.split("\t") for l in open(".testbin/areas.tsv", encoding="utf-8").read().splitlines()[1:]]
targets = [r[0] for r in rows if len(r) > 1 and r[1] == "NOORACLE"
           and not os.path.isfile(os.path.join(".testbin", "bake_all", r[0] + ".exe"))]
print(f"targets: {len(targets)}", flush=True)
res = {"built": [], "failed": []}
for i, a in enumerate(targets):
    try:
        exe, why = bake.build(a)
    except Exception as exc:  # noqa: BLE001
        res["failed"].append((a, f"exception {exc!r}"))
        continue
    (res["built"] if exe else res["failed"]).append(a if exe else (a, str(why)[:200]))
    if (i + 1) % 20 == 0:
        print(f"  {i+1}/{len(targets)} built={len(res['built'])} failed={len(res['failed'])}", flush=True)
with open(".testbin/noexe_census.json", "w", encoding="utf-8") as fh:
    json.dump(res, fh, indent=1)
print(f"built={len(res['built'])} failed={len(res['failed'])}", flush=True)
for a, why in res["failed"][:25]:
    print(f"  FAIL {a:38s} {why}", flush=True)
