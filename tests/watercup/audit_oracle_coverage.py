#!/usr/bin/env python3
"""Does each oracle actually GRADE every case the harness produced?

Found the hard way: w18_freetierb_22d217 printed "ORACLE ...: 10 cases, 0 mismatches" while the harness emitted 14 lines
and 4 cases raised inside the LIVE reference (a stale `SetupRecord(...)` call). The except branch did `continue`, the
count only counted graded cases, and the exit code only looked at `mism`. The area was green with 40% of its cases
never compared -- and nothing in the ledger could see it, because it compares newline counts between FIXTURE and HARNESS,
not between harness and oracle.

So the invariant is: cases_graded == harness_output_lines. Anything less is coverage the suite is silently not getting.

    python tests/watercup/audit_oracle_coverage.py --jobs 6 --limit 2400

Runs existing exes and oracles only: no build, no fixture writes.
"""

import argparse
import concurrent.futures
import json
import os
import re
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
TESTS = os.path.join(REPO, "tests")
BAKE = os.path.join(REPO, ".testbin", "bake_all")
FIXTURES = os.path.join(TESTS, "fixtures")
# The quarry (live Python reference) is a SIBLING of this repo: dirname(REPO)
# is C:/Users/eman5, so dirname(dirname(REPO)) pointed at C:/Users/hermes-agent,
# which never exists. Every oracle then ran on the FALLBACK interpreter, which
# lacks the quarry's own deps (ruamel, fastapi), so hundreds of areas reported
# NO_COUNT (ModuleNotFoundError) and read as ungradeable. Probe every venv
# layout and say so out loud when the fallback is taken.
_QUARRY = os.path.join(os.path.dirname(REPO), "hermes-agent")
_PYBIN_CANDIDATES = (
    os.path.join(_QUARRY, ".venv", "Scripts", "python.exe"),
    os.path.join(_QUARRY, ".venv", "bin", "python3"),
    os.path.join(_QUARRY, ".venv", "bin", "python"),
)
PYBIN = next((p for p in _PYBIN_CANDIDATES if os.path.isfile(p)), None)
if not PYBIN:
    PYBIN = sys.executable
    print("WARNING: quarry venv interpreter not found under %s; using %s -- oracles that import "
          "quarry-only dependencies will report NO_COUNT instead of a verdict." % (_QUARRY, PYBIN),
          file=sys.stderr)

CASES_RE = re.compile(r"(\d+)\s+cases")


def sandbox_env(area, cases, oracle_src):
    if b"$HOME" not in cases or "SLERMES_HOME" not in oracle_src:
        return None
    sys.path.insert(0, os.path.join(TESTS, "watercup"))
    from ledger import _sandbox_env  # noqa: E402
    return _sandbox_env(area)


def check(area):
    exe = os.path.join(BAKE, area + ".exe")
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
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
    if not (os.path.isfile(exe) and os.path.isfile(oracle) and os.path.isfile(fixture)):
        return {"area": area, "status": "SKIP"}
    cases = open(fixture, "rb").read()
    try:
        osrc = open(oracle, encoding="utf-8", errors="replace").read()
    except OSError:
        osrc = ""
    env = sandbox_env(area, cases, osrc)
    run = subprocess.run([exe], input=cases, capture_output=True, env=env)
    lines = [l for l in run.stdout.decode("utf-8", "replace").split("\n") if l.strip()]
    payload = run.stdout
    g = subprocess.run([PYBIN, oracle], input=payload, capture_output=True, env=env)
    text = (g.stdout + g.stderr).decode("utf-8", "replace")
    if "HARNESS-ENV not isolated" in text or "needs SLERMES_HOME" in text:
        sys.path.insert(0, os.path.join(TESTS, "watercup"))
        from ledger import _sandbox_env  # noqa: E402
        env = _sandbox_env(area)
        g = subprocess.run([PYBIN, oracle], input=payload, capture_output=True, env=env)
        text = (g.stdout + g.stderr).decode("utf-8", "replace")
    m = None
    for line in text.splitlines():
        if "ORACLE" in line:
            mm = CASES_RE.search(line)
            if mm:
                m = int(mm.group(1))
    if m is None:
        return {"area": area, "status": "NO_COUNT", "tail": text.strip().splitlines()[-1][:110] if text.strip() else ""}
    graded, emitted = m, len(lines)
    loud = text.count("LIVE ERROR")
    if graded < emitted:
        return {"area": area, "status": "UNGRADED", "graded": graded, "emitted": emitted, "loud": loud}
    return {"area": area, "status": "FULL", "graded": graded, "emitted": emitted}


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
            if res["status"] in ("UNGRADED", "NO_COUNT"):
                extra = f"{res.get('graded')}/{res.get('emitted')} graded, {res.get('loud')} live errors" \
                    if res["status"] == "UNGRADED" else res.get("tail", "")
                print(f"{res['status']} {res['area']}: {extra}", flush=True)

    counts = {}
    for r in results:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    print("\n" + ", ".join(f"{k}={v}" for k, v in sorted(counts.items())))
    out = os.path.join(REPO, ".testbin", "oracle_coverage.json")
    # A --only run must never overwrite the full-tree artifact: I ran sensitivity on one area to verify a fix and
    # destroyed the 2,489-area record, losing the TOO_FEW list I had just been reading.
    if getattr(args, "only", None):
        out = out[:-5] + ".only.json"
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(results, fh, indent=1)
    print(f"written {out}")
    return 1 if counts.get("UNGRADED") else 0


if __name__ == "__main__":
    sys.exit(main())
