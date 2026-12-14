#!/usr/bin/env python3
"""classify_harnessonly.py -- for every NOORACLE area, does the harness ask any questions at all?

243 areas carry a harness and no fixture and no oracle. bake.discover() is fixtures & harnesses, so nothing ever
builds them and the census only says "NOORACLE". The useful split is by harness SHAPE, because it decides the work:

  SELFDRIVE  the harness prints its own cases ({"...","in":...,"out":...}) with no stdin. Its `out` is only a
             QUESTION -- an oracle recomputes it from the live reference -- so a fixture can be derived from one
             run and the remaining work is the oracle alone.
  EMPTY      ran fine, printed nothing without input: the cases live in a fixture that does not exist yet, so the
             case list has to be authored before anything can be measured.
  ARGV       needs argv[1] (fixture path or a home dir) -- bake already retries those in argv mode.
  CRASH      built but died (rc != 0 / access violation); a defect in the harness or the port it drives.
  NOBUILD    does not compile or link; a defect, not a missing case list.
"""
import json
import os
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(REPO, "tests"))
os.chdir(REPO)
import bake_all_oracles as bake  # noqa: E402

areas = [l.strip() for l in open(os.path.join(REPO, ".testbin", "noarea.txt"), encoding="utf-8") if l.strip()]
print(f"targets: {len(areas)}", flush=True)
res = {}
for i, a in enumerate(areas):
    exe, why = bake.build(a)
    if not exe:
        res[a] = ("NOBUILD", str(why)[:120])
        continue
    try:
        p = subprocess.run([exe], input=b"", capture_output=True, timeout=20)
    except subprocess.TimeoutExpired:
        res[a] = ("CRASH", "timeout")
        continue
    body = p.stdout.decode("utf-8", "replace")
    lines = [l for l in body.splitlines() if l.strip().startswith("{")]
    good = 0
    for l in lines:
        try:
            json.loads(l)
            good += 1
        except ValueError:
            pass
    if p.returncode != 0:
        res[a] = ("CRASH", f"rc={p.returncode} lines={good}")
    elif good:
        res[a] = ("SELFDRIVE", f"{good} case lines")
    elif body.strip():
        res[a] = ("SELFDRIVE", f"{len(lines)} unparsed lines")
    else:
        res[a] = ("EMPTY", "no output without stdin")
    if (i + 1) % 20 == 0:
        print(f"  {i+1}/{len(areas)}", flush=True)

counts = {}
for a, (k, _d) in res.items():
    counts[k] = counts.get(k, 0) + 1
print(" ".join(f"{k}={v}" for k, v in sorted(counts.items(), key=lambda kv: -kv[1])), flush=True)
with open(os.path.join(REPO, ".testbin", "harnessonly.json"), "w", encoding="utf-8") as fh:
    json.dump(res, fh, indent=1)
for k in ("SELFDRIVE", "EMPTY", "CRASH", "NOBUILD"):
    names = [a for a, (kk, _d) in res.items() if kk == k]
    print(f"{k}: {len(names)} {names[:12]}", flush=True)
