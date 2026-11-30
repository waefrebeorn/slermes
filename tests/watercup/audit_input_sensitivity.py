#!/usr/bin/env python3
"""Does the gate's output actually depend on its input?

Every other audit assumes the harness computes something from each case. This one checks the cheapest possible version
of that assumption: if an area's cases carry DIFFERENT inputs but the harness produces the SAME answer every time, the
gate cannot be measuring the port's behaviour on those inputs -- it is measuring a constant, and both sides agreeing on a
constant proves nothing.

Not a defect in itself: a function like a constants table legitimately answers identically. That is why this reports a
LIST to read rather than a verdict, with the numbers that make each row judgeable (distinct inputs, distinct answers).

    python tests/watercup/audit_input_sensitivity.py --jobs 6 --limit 2400

Reads exes and fixtures only; run it on a quiet tree, never during a wave.
"""

import argparse
import concurrent.futures
import json
import os
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
TESTS = os.path.join(REPO, "tests")
BAKE = os.path.join(REPO, ".testbin", "bake_all")
FIXTURES = os.path.join(TESTS, "fixtures")


def sandbox_env(area, cases, osrc):
    if b"$HOME" not in cases or "SLERMES_HOME" not in osrc:
        return None
    sys.path.insert(0, os.path.join(TESTS, "watercup"))
    from ledger import _sandbox_env  # noqa: E402
    return _sandbox_env(area)


def check(area):
    exe = os.path.join(BAKE, area + ".exe")
    fixture = os.path.join(FIXTURES, area + ".jsonl")
    if not os.path.isfile(exe):
        # The poison sweep DELETES the normal exe after copying it aside, so any audit that runs after a sweep found
        # nothing and reported SKIP for all 2,484 areas. Build on demand instead of silently skipping the tree.
        sys.path.insert(0, TESTS)
        import bake_all_oracles as bake  # noqa: E402
        built, _why = bake.build(area)
        if not built:
            return {"area": area, "status": "SKIP"}
        exe = built
    if not (os.path.isfile(exe) and os.path.isfile(fixture)):
        return {"area": area, "status": "SKIP"}
    cases = open(fixture, "rb").read()
    try:
        osrc = open(os.path.join(TESTS, "oracle_" + area + ".py"), encoding="utf-8", errors="replace").read()
    except OSError:
        osrc = ""
    env = sandbox_env(area, cases, osrc)
    run = subprocess.run([exe], input=cases, capture_output=True, env=env)
    lines = [l for l in run.stdout.decode("utf-8", "replace").split("\n") if l.strip().startswith("{")]
    if len(lines) < 2:
        # A single case is only a weakness when the ported function takes something. 73 of the 74 single-case areas are
        # zero-argument constants ports (cn_*: `{"func":"constants","out":{...}}`) where one case IS the whole contract,
        # and calling them TOO_FEW buried the one area that really was under-covered (auxiliary_client_flow, one smoke
        # case next to a generator that emits 292 cases across 76 functions). Say which is which.
        try:
            only = json.loads(lines[0]) if lines else {}
        except ValueError:
            only = {}
        takes_input = any(k in only for k in ("in", "args", "input", "req"))
        return {"area": area, "status": "TOO_FEW" if takes_input else "CONSTANT_CONTRACT"}
    ins, outs = set(), set()
    for l in lines:
        try:
            rec = json.loads(l)
        except ValueError:
            continue
        ins.add(json.dumps(rec.get("in"), sort_keys=True))
        # The answer is not always called "out": image_token_cost emits {"count":..,"cost100":..}. Taking only
        # out/ret made every line look identical and reported a constant answer that was not one.
        if "out" in rec or "ret" in rec:
            ans = rec.get("out", rec.get("ret"))
        else:
            ans = {k: v for k, v in rec.items()
                   if k not in ("func", "in", "case", "spec", "family", "tag")}
        outs.add(json.dumps(ans, sort_keys=True))
    if not ins:
        return {"area": area, "status": "UNPARSABLE"}
    if len(ins) > 1 and len(outs) == 1:
        return {"area": area, "status": "CONSTANT_ANSWER", "inputs": len(ins), "answers": 1}
    return {"area": area, "status": "SENSITIVE", "inputs": len(ins), "answers": len(outs)}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--only", default="")
    args = ap.parse_args()

    areas = sorted(f[:-6] for f in os.listdir(FIXTURES) if f.endswith(".jsonl"))
    if args.only:
        areas = [a for a in areas if a == args.only]
    if args.limit:
        areas = areas[: args.limit]

    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for res in pool.map(check, areas):
            results.append(res)
            if res["status"] == "CONSTANT_ANSWER":
                print(f"CONSTANT_ANSWER {res['area']}: {res['inputs']} distinct inputs, 1 answer", flush=True)
    counts = {}
    for r in results:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    print("\n" + ", ".join(f"{k}={v}" for k, v in sorted(counts.items())))
    out = os.path.join(REPO, ".testbin", "input_sensitivity.json")
    # A --only run must never overwrite the full-tree artifact: I ran sensitivity on one area to verify a fix and
    # destroyed the 2,489-area record, losing the TOO_FEW list I had just been reading.
    if getattr(args, "only", None):
        out = out[:-5] + ".only.json"
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(results, fh, indent=1)
    print(f"written {out}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
