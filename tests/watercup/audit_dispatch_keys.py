#!/usr/bin/env python3
"""Find gates whose ORACLE dispatches on a key the harness never emits -- i.e. gates that grade nothing.

turn_summary was the proof that this class exists and that no other instrument sees it. Its harness emits
{"case":"elapsed","a":true,...} while the oracle dispatches on `b.get("family")`, which no line carried: `fam` was
None for all 8 cases, no branch ran, and the oracle printed "8 cases, 0 mismatches". The ledger called it
MEASURED_MATCH, and the coverage audit called it FULL because cases_graded counted the loop, not the comparisons.

The detector: for each area, run the harness over its fixture, collect the JSON keys that appear in the emitted lines,
and compare against the keys the oracle reads with `.get("key")`. A key the oracle reads that NO emitted line carries
is a comparison that can never fire.

Reported statuses:
  DEAD_DISPATCH  the oracle's dispatch key (the key it compares against >=2 string literals) never appears
  MISSING_KEYS   the oracle reads keys absent from the output, but they are not the dispatch key
  OK             every key the oracle reads appears in the output
  SKIP           no fixture / oracle / harness, or the harness produced nothing

Usage:
  python tests/watercup/audit_dispatch_keys.py --jobs 6 --limit 100
  python tests/watercup/audit_dispatch_keys.py --only turn_summary
"""
import argparse
import glob
import json
import os
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TESTS = os.path.join(REPO, "tests")
FIXTURES = os.path.join(TESTS, "fixtures")
BAKEDIR = os.path.join(REPO, ".testbin", "bake_all")

sys.path.insert(0, TESTS)
import bake_all_oracles as bake  # noqa: E402

GETKEY = re.compile(r'(\w+(?:\.\w+)*)\s*\.get\(\s*"([A-Za-z_][A-Za-z0-9_]*)"\s*\)')
# `.get()` on these is an ENVIRONMENT lookup, not a record field: os.environ.get("KP_FORCE_IMPORT_STUBS") == "1" said
# nothing about the harness's output keys, and four ALL-CAPS "dead dispatches" were exactly that.
ENV_RECV = ("os.environ", "environ", "env", "os.getenv", "getenv")
# Markers the FIXTURE carries but the harness never echoes. `_note: "fail-closed"` exempts a case whose failure is
# expected; the branch cannot fire, so those cases are graded STRICTLY -- and they pass, so the marker is merely inert.
FIXTURE_ONLY = {"_note"}
# An `if x.get("key") == "lit"` / `elif ...` chain: the key is being used to choose a branch.
DISPATCH = re.compile(r'(\w+(?:\.\w+)*)\s*\.get\(\s*"([A-Za-z_][A-Za-z0-9_]*)"\s*\)\s*==\s*"')


ASSIGN = re.compile(r'(\w+)\s*=\s*[\w.]+\.get\(\s*"([A-Za-z_][A-Za-z0-9_]*)"\s*\)')


def oracle_reads(src: str):
    keys = {k for recv, k in GETKEY.findall(src) if recv not in ENV_RECV and k not in FIXTURE_ONLY}
    dispatch = {k for recv, k in DISPATCH.findall(src) if recv not in ENV_RECV and k not in FIXTURE_ONLY}
    # `fam = b.get("family")` followed by `if fam == "elapsed"` is the same dispatch in two steps, and it is the shape
    # the dead turn_summary oracle used. Missing it would have reported MISSING_KEYS instead of DEAD_DISPATCH.
    for var, key in ASSIGN.findall(src):
        if re.search(r'\b' + re.escape(var) + r'\s*==\s*"', src):
            if key not in FIXTURE_ONLY:
                dispatch.add(key)
    return keys, dispatch


def check(area: str):
    fixture = os.path.join(FIXTURES, area + ".jsonl")
    harness = os.path.join(TESTS, "t_port_" + area + ".c")
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    for p in (fixture, harness, oracle):
        if not os.path.isfile(p):
            return {"area": area, "status": "SKIP", "why": "missing " + os.path.basename(p)}
    exe = os.path.join(BAKEDIR, area + ".exe")
    if not os.path.isfile(exe):
        built, why = bake.build(area)
        if not built:
            return {"area": area, "status": "SKIP", "why": why or "build"}
        exe = built
    cases = open(fixture, "rb").read()
    try:
        run = subprocess.run([exe], input=cases, capture_output=True, timeout=120)
    except subprocess.TimeoutExpired:
        return {"area": area, "status": "SKIP", "why": "timeout"}
    emitted = set()
    nlines = 0
    for line in run.stdout.decode("utf-8", "replace").split("\n"):
        line = line.strip()
        if not line.startswith("{"):
            continue
        try:
            rec = json.loads(line)
        except ValueError:
            continue
        if isinstance(rec, dict):
            nlines += 1
            # Collect keys at EVERY depth: oracles routinely read from a nested payload
            # (`p.get("hook")` where p is in.payload), and a top-level-only set reported those as dead dispatches.
            stack = [rec]
            while stack:
                cur = stack.pop()
                if isinstance(cur, dict):
                    emitted |= set(cur.keys())
                    stack.extend(cur.values())
                elif isinstance(cur, list):
                    stack.extend(cur)
    if nlines == 0:
        return {"area": area, "status": "SKIP", "why": "harness emitted no objects"}
    reads, dispatch = oracle_reads(open(oracle, encoding="utf-8", errors="replace").read())
    # Ignore keys an oracle reads that are obviously not record fields.
    dead_dispatch = sorted(k for k in dispatch if k not in emitted)
    missing = sorted(k for k in reads if k not in emitted)
    # Is the key in the FIXTURE? If yes, the harness simply does not emit it and the gap is REAL. If no, the branch is
    # for cases this fixture does not contain -- `__raise__` and `type` dispatch only on raise/mixed cases many
    # fixtures never exercise -- which is inert rather than dead.
    fix_keys = set()
    for raw in cases.decode("utf-8", "replace").split("\n"):
        raw = raw.strip()
        if not raw.startswith("{"):
            continue
        try:
            rec0 = json.loads(raw)
        except ValueError:
            continue
        stack = [rec0]
        while stack:
            cur = stack.pop()
            if isinstance(cur, dict):
                fix_keys |= set(cur.keys())
                stack.extend(cur.values())
            elif isinstance(cur, list):
                stack.extend(cur)
    if dead_dispatch:
        in_fix = [k for k in dead_dispatch if k in fix_keys]
        return {"area": area, "status": "DEAD_DISPATCH" if in_fix else "INERT_BRANCH",
                "keys": dead_dispatch, "in_fixture": in_fix,
                "emitted_sample": sorted(emitted)[:8], "lines": nlines}
    if missing:
        in_fix_m = [k for k in missing if k in fix_keys]
        return {"area": area, "status": "ECHO_GAP" if in_fix_m else "MISSING_KEYS",
                "keys": missing[:6], "in_fixture": in_fix_m, "lines": nlines}
    return {"area": area, "status": "OK", "lines": nlines}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--only", default="")
    args = ap.parse_args()

    if args.only:
        areas = [args.only]
    else:
        areas = sorted(os.path.basename(p)[7:-2] for p in glob.glob(os.path.join(TESTS, "t_port_*.c")))
        if args.limit:
            areas = areas[: args.limit]

    results = []
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for res in pool.map(check, areas):
            results.append(res)
            if res["status"] == "DEAD_DISPATCH":
                print(f"DEAD_DISPATCH {res['area']}: oracle dispatches on {res['keys']} but the harness emits "
                      f"{res['emitted_sample']}", flush=True)

    counts = {}
    for r in results:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    print("\n" + ", ".join(f"{k}={v}" for k, v in sorted(counts.items())))
    out = os.path.join(REPO, ".testbin", "dispatch_keys.json")
    if args.only or args.limit:
        out = out[:-5] + ".only.json"
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(results, fh, indent=1)
    print(f"written {out}")
    return 1 if counts.get("DEAD_DISPATCH") else 0


if __name__ == "__main__":
    sys.exit(main())
