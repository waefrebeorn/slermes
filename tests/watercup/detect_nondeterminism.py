#!/usr/bin/env python3
"""Find gates that are non-deterministic: same exe, same fixture bytes, different output.

A gate that answers differently on identical input cannot certify parity. The ledger records one verdict per
area and has no way to say "this area answered twice" -- so an unstable area is indistinguishable from a
stable one, and a red that appears once in twenty runs reads as a port defect while the port never changed.

This is cheap: it only RUNS existing exes (no build, no oracle) and compares stdout across repetitions.

    python tests/watercup/detect_nondeterminism.py --jobs 8 --limit 200 [--repeat 3]

Known finding (file_operations_flow, 2026-11-29): identical fixture bytes produced two different outputs when
delivered through a PIPE (2 distinct hashes in 12 runs) but exactly one via a file redirect. The two variants
differ in the ORDER of two seam calls -- normalize_line_endings and has_bom swap places -- so the scripted
per-seam queue is consumed at a different offset, the written content gains its BOM in a different position,
and the post-write hash then fails. Which variant you get depends on nothing in the fixture, so the area grades
1/185 red roughly one run in ten.
"""

import argparse
import concurrent.futures
import hashlib
import json
import os
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
BAKE = os.path.join(REPO, ".testbin", "bake_all")
FIXTURES = os.path.join(REPO, "tests", "fixtures")


def probe(area, repeat):
    exe = os.path.join(BAKE, area + ".exe")
    fixture = os.path.join(FIXTURES, area + ".jsonl")
    if not (os.path.isfile(exe) and os.path.isfile(fixture)):
        return None
    raw = open(fixture, "rb").read()
    seen = {}
    for _ in range(repeat):
        out = subprocess.run([exe], input=raw, capture_output=True).stdout
        seen.setdefault(hashlib.sha256(out).hexdigest()[:12], out)
        if len(seen) > 1:
            break
    if len(seen) == 1:
        return {"area": area, "stable": True, "variants": 1}
    # Which case differs? Compare the two variants line by line.
    a, b = list(seen.values())[:2]
    la, lb = a.decode("utf-8", "replace").splitlines(), b.decode("utf-8", "replace").splitlines()
    idx = [i for i, (x, y) in enumerate(zip(la, lb)) if x != y]
    funcs = []
    for i in idx[:3]:
        try:
            funcs.append(json.loads(la[i]).get("func"))
        except ValueError:
            funcs.append("?")
    # NOT every difference is a defect. An encrypt function with a random IV produces a different ciphertext on every
    # run BY DESIGN, and the oracle decrypts and compares plaintext, so all variants grade clean. The question that
    # matters is therefore not "do two runs differ" but "does any run FAIL to grade": a variant that grades red is a
    # real instability (allocator-dependent branch, stale pointer); one that grades clean is tolerated nondeterminism.
    tolerated = True
    red_variants = 0
    oracle = os.path.join(REPO, "tests", "oracle_" + area + ".py")
    if os.path.isfile(oracle):
        env = None
        try:
            osrc = open(oracle, encoding="utf-8", errors="replace").read()
        except OSError:
            osrc = ""
        if b"$HOME" in raw and "SLERMES_HOME" in osrc:
            sys.path.insert(0, os.path.join(os.path.dirname(__file__)))
            from ledger import _sandbox_env  # noqa: E402
            env = _sandbox_env(area)
        for variant in seen.values():
            g = subprocess.run([sys.executable, oracle], input=variant, capture_output=True, env=env)
            text = (g.stdout + g.stderr).decode("utf-8", "replace")
            if "MISMATCH" in text or g.returncode != 0:
                red_variants += 1
                tolerated = False
    return {"area": area, "stable": False, "variants": len(seen),
            "differing_lines": idx[:8], "funcs": funcs,
            "line_count_differs": len(la) != len(lb),
            "tolerated": tolerated, "red_variants": red_variants}


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--offset", type=int, default=0)
    ap.add_argument("--repeat", type=int, default=3)
    ap.add_argument("--only", default="")
    args = ap.parse_args()

    areas = sorted(f[:-6] for f in os.listdir(FIXTURES) if f.endswith(".jsonl"))
    if args.only:
        areas = [a for a in areas if a == args.only]
    areas = areas[args.offset:]
    if args.limit:
        areas = areas[:args.limit]

    unstable = []
    done = 0
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for res in pool.map(lambda a: probe(a, args.repeat), areas):
            if res is None:
                continue
            done += 1
            if not res["stable"]:
                unstable.append(res)
                kind = "UNSTABLE" if not res.get("tolerated", True) else "TOLERATED"
                print(f"{kind} {res['area']}: {res['variants']} variants"
                      f"{'' if res.get('tolerated', True) else ' (a variant grades RED)'}, differing case funcs "
                      f"{res.get('funcs')} at lines {res.get('differing_lines')}", flush=True)

        out = os.path.join(REPO, ".testbin", "nondeterminism.json")
    # A --only run must never overwrite the full-tree artifact: I ran sensitivity on one area to verify a fix and
    # destroyed the 2,489-area record, losing the TOO_FEW list I had just been reading.
    if getattr(args, "only", None):
        out = out[:-5] + ".only.json"
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(unstable, fh, indent=1)
    real = [r for r in unstable if not r.get("tolerated", True)]
    print(f"\nchecked {done} area(s): {done - len(unstable)} stable, {len(unstable) - len(real)} tolerated "
          f"(all variants grade clean), {len(real)} UNSTABLE (a variant grades red)")
    print(f"written {out}")
    return 1 if real else 0


if __name__ == "__main__":
    sys.exit(main())
