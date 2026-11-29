#!/usr/bin/env python3
"""Deterministically expose the borrow-after-free class: bake gates against a POISONING libjson.

A port that stores `const char *x = <jstr>(json_get(node, n))` and reads it after `json_free(node)` is right
whenever the allocator has not yet reused that block -- roughly nine runs in ten. That is why such a gate reads
as "flaky" instead of "broken": the defect is real but the evidence is a coin flip.

With -DJSON_POISON_FREE, libjson fills a node's own string buffers with 0xA5 immediately before freeing them.
The stale read then gets 0xA5 on every single run, so the affected case fails deterministically and the area
confesses instead of flickering.

Only json-owned buffers are poisoned. libc allocations (strdup, getline, fopen buffers) keep the real allocator,
so no ownership rule changes and nothing else can be destabilised by the instrument.

    python tests/watercup/poison_sweep.py --limit 50 [--jobs 4]

Single writer: this rebuilds each area's exe. Do not run it while the ledger is baking, and note that it DELETES
the normal-path exe after copying the poisoned one to .testbin/poison/, so a poisoned binary can never be graded
as if it were a normal one.
"""

import argparse
import concurrent.futures
import json
import os
import shutil
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
sys.path.insert(0, os.path.join(REPO, "tests"))
import bake_all_oracles as bake  # noqa: E402

PYBIN = bake.PYBIN
FIXTURES = os.path.join(REPO, "tests", "fixtures")
POISON_DIR = os.path.join(REPO, ".testbin", "poison")
LEDGER = os.path.join(REPO, ".testbin", "ledger.jsonl")


def _flat(o, p=""):
    if isinstance(o, dict):
        for k, v in o.items():
            yield from _flat(v, p + "/" + str(k))
    elif isinstance(o, list):
        for i, v in enumerate(o):
            yield from _flat(v, p + "[%d]" % i)
    else:
        yield p, o


def field_diff(area, limit=4):
    """Print WHICH FIELD a poisoned build changes, using the exe the sweep kept.

    Doing this here removes a whole manual step: previously every hit meant running poison_diff.py by hand, which
    rebuilds the area. The kept copy is already the poisoned binary, so this is two subprocesses and no build.
    """
    exe = os.path.join(POISON_DIR, area + ".exe")
    fixture = os.path.join(FIXTURES, area + ".jsonl")
    if not (os.path.isfile(exe) and os.path.isfile(fixture)):
        return []
    raw = open(fixture, "rb").read()
    env = None
    if b"$HOME" in raw:
        try:
            src = open(os.path.join(REPO, "tests", "oracle_" + area + ".py"), encoding="utf-8", errors="replace").read()
        except OSError:
            src = ""
        if "SLERMES_HOME" in src:
            from ledger import _sandbox_env  # noqa: E402
            env = _sandbox_env(area)
    out = subprocess.run([exe], input=raw, capture_output=True, env=env).stdout
    lines = [l for l in raw.split(b"\n") if l.strip()]
    prod = []
    for l in out.decode("utf-8", "replace").split("\n"):
        if l.strip().startswith("{"):
            try:
                prod.append(json.loads(l))
            except ValueError:
                prod.append(None)
    rows = []
    for idx, exp_raw in enumerate(lines):
        if idx >= len(prod) or prod[idx] is None:
            break
        try:
            exp = json.loads(exp_raw)
        except ValueError:
            continue
        got = prod[idx]
        if json.dumps(got.get("out"), sort_keys=True) == json.dumps(exp.get("out"), sort_keys=True):
            continue
        a, b = dict(_flat(got.get("out"))), dict(_flat(exp.get("out")))
        for k in sorted(set(a) | set(b)):
            if a.get(k) != b.get(k):
                rows.append((exp.get("func"), k, str(a.get(k))[:60], str(b.get(k))[:60]))
        if len(rows) >= limit:
            break
    return rows


def normal_verdicts():
    last = {}
    if os.path.isfile(LEDGER):
        for line in open(LEDGER, encoding="utf-8", errors="replace"):
            try:
                r = json.loads(line)
            except ValueError:
                continue
            if r.get("area"):
                last[r["area"]] = r.get("verdict")
    return last


def sweep_one(area):
    exe, why = bake.build(area)
    if not exe:
        return {"area": area, "status": "BUILD_FAIL", "why": why[:200]}
    keep = os.path.join(POISON_DIR, area + ".exe")
    os.makedirs(POISON_DIR, exist_ok=True)
    shutil.copy2(exe, keep)
    # Never leave a poisoned exe where the ledger looks for a normal one.
    try:
        os.remove(exe)
    except OSError:
        pass
    fixture = os.path.join(FIXTURES, area + ".jsonl")
    if not os.path.isfile(fixture):
        return {"area": area, "status": "NO_FIXTURE"}
    raw = open(fixture, "rb").read()
    # Same environment as the ledger, or an area whose fixture names $HOME is graded against the developer's real
    # home and the difference reads as a poison regression (w21_context_1bf504 was exactly that: a measuring-device
    # fault, not a defect). Rule reused from ledger: $HOME in the fixture AND an oracle naming SLERMES_HOME.
    env = None
    if b"$HOME" in raw:
        try:
            src = open(os.path.join(REPO, "tests", "oracle_" + area + ".py"), encoding="utf-8", errors="replace").read()
        except OSError:
            src = ""
        if "SLERMES_HOME" in src:
            from ledger import _sandbox_env  # noqa: E402
            env = _sandbox_env(area)
    out = subprocess.run([keep], input=raw, capture_output=True, env=env).stdout
    grade = subprocess.run([PYBIN, os.path.join(REPO, "tests", "oracle_" + area + ".py")],
                           input=out, capture_output=True, env=env)
    text = (grade.stdout + grade.stderr).decode("utf-8", "replace")
    bad = text.count("MISMATCH")
    funcs = [l.split("MISMATCH", 1)[1].strip()[:40] for l in text.splitlines() if "MISMATCH" in l]
    return {"area": area, "status": "POISON_DIVERGENT" if bad else "POISON_MATCH",
            "mismatches": bad, "funcs": funcs[:4]}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=4)
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--offset", type=int, default=0)
    ap.add_argument("--only", default="")
    ap.add_argument("--areas-file", default="", help="newline-separated area names, e.g. from audit_json_alias_after_free"
                                                    ".py: sweep only those (one line per area to run)")
    args = ap.parse_args()

    bake.POISON = True
    areas = sorted(f[:-6] for f in os.listdir(FIXTURES) if f.endswith(".jsonl"))
    if args.only:
        areas = [a for a in areas if a == args.only]
    if args.areas_file:
        wanted = {l.strip() for l in open(args.areas_file, encoding="utf-8") if l.strip()}
        areas = [a for a in areas if a in wanted]
    areas = areas[args.offset:]
    if args.limit:
        areas = areas[:args.limit]

    normal = normal_verdicts()
    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for res in pool.map(sweep_one, areas):
            results.append(res)
            if res["status"] == "POISON_DIVERGENT":
                was = normal.get(res["area"], "?")
                flag = "REGRESSION" if was == "MEASURED_MATCH" else "same"
                print(f"{flag:10s} {res['area']}: {res['mismatches']} mismatch(es) under poison "
                      f"(normal verdict {was}) {res['funcs']}", flush=True)

    out = os.path.join(REPO, ".testbin", "poison_sweep.json")
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(results, fh, indent=1)
    diverged = [r for r in results if r["status"] == "POISON_DIVERGENT"]
    regress = [r for r in diverged if normal.get(r["area"]) == "MEASURED_MATCH"]
    print(f"\npoisoned {len(results)} area(s): {len(diverged)} diverged, of which {len(regress)} were "
          f"MEASURED_MATCH normally -- those are borrow-after-free suspects")
    # Print the FIELD each divergence changes, so a hit is actionable without a second tool run.
    for r in regress:
        try:
            rows = field_diff(r["area"])
        except Exception as exc:  # noqa: BLE001 - a reporting aid must never fail the sweep
            rows = []
            print(f"  {r['area']}: field diff unavailable ({exc.__class__.__name__})")
        for func, field, got, exp in rows:
            print(f"  {r['area']} {func}: {field}: poison={got} | fixture={exp}")
    print(f"written {out}")
    return 1 if regress else 0


if __name__ == "__main__":
    sys.exit(main())
