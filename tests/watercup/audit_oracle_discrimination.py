#!/usr/bin/env python3
"""Does each oracle actually DISAGREE when the port's answer is wrong?

An oracle that never prints MISMATCH certifies nothing, however green its area looks. This tree has already produced
that failure once at the harness level -- 1,788 areas re-emitted the fixture's own `out`, so the fixture was compared to
itself -- and a gate whose reference has drifted to always-agree is indistinguishable from a passing one.

The test needs no reference implementation: take the harness's REAL output for one case, corrupt one answer field, feed
the corrupted stream to the oracle, and require at least one MISMATCH. If a deliberately wrong answer still grades clean,
the oracle cannot fail and the area's green verdict means nothing.

    python tests/watercup/audit_oracle_discrimination.py --jobs 8 --limit 2400 [--keep]

Only RUNS existing exes and oracles: no build, no fixture writes. The mutation is deliberately crude (a sentinel string)
because the question is "can this oracle disagree at all", not "does it check every field".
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
PYBIN = os.path.join(os.path.dirname(os.path.dirname(REPO)), "hermes-agent", ".venv", "Scripts", "python.exe")
if not os.path.isfile(PYBIN):
    PYBIN = sys.executable

MUTANT = "__MUTANT_ANSWER__"


def sandbox_env(area, cases):
    if b"$HOME" not in cases:
        return None
    try:
        src = open(os.path.join(TESTS, "oracle_" + area + ".py"), encoding="utf-8", errors="replace").read()
    except OSError:
        return None
    if "SLERMES_HOME" not in src:
        return None
    sys.path.insert(0, os.path.join(TESTS, "watercup"))
    from ledger import _sandbox_env  # noqa: E402
    return _sandbox_env(area)


def mutate(line: str):
    """Corrupt ONE answer in an output line. Returns None when there is nothing to corrupt."""
    try:
        rec = json.loads(line)
    except ValueError:
        return None
    out = rec.get("out")
    if isinstance(out, dict) and out:
        k = "ret" if "ret" in out else sorted(out)[0]
        out[k] = MUTANT
    elif out is not None:
        rec["out"] = MUTANT
    else:
        return None
    return json.dumps(rec)


def check(area: str):
    exe = os.path.join(BAKE, area + ".exe")
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    fixture = os.path.join(FIXTURES, area + ".jsonl")
    if not (os.path.isfile(exe) and os.path.isfile(oracle) and os.path.isfile(fixture)):
        return {"area": area, "status": "SKIP"}
    cases = open(fixture, "rb").read()
    env = sandbox_env(area, cases)
    run = subprocess.run([exe], input=cases, capture_output=True, env=env)
    if not run.stdout.strip():
        return {"area": area, "status": "NO_OUTPUT"}
    lines = [l for l in run.stdout.decode("utf-8", "replace").split("\n") if l.strip().startswith("{")]
    if not lines:
        return {"area": area, "status": "NO_OUTPUT"}
    mutated = False
    changed = []
    for l in lines:
        m = mutate(l)
        if m is None:
            changed.append(l)
        else:
            changed.append(m)
            mutated = True
            break
    changed.extend(lines[len(changed):])
    if not mutated:
        return {"area": area, "status": "UNMUTABLE"}
    payload = ("\n".join(changed) + "\n").encode("utf-8")
    grade = subprocess.run([PYBIN, oracle], input=payload, capture_output=True, env=env)
    text = (grade.stdout + grade.stderr).decode("utf-8", "replace")
    # An oracle that REFUSES to run without an isolated home is not a blind oracle: give it the sandbox and retry,
    # exactly as the ledger does (it detects refusal by running, not by grepping).
    if "HARNESS-ENV not isolated" in text or "needs SLERMES_HOME" in text:
        sys.path.insert(0, os.path.join(TESTS, "watercup"))
        from ledger import _sandbox_env  # noqa: E402
        env2 = _sandbox_env(area)
        grade = subprocess.run([PYBIN, oracle], input=payload, capture_output=True, env=env2)
        text = (grade.stdout + grade.stderr).decode("utf-8", "replace")
    hits = text.count("MISMATCH")
    if hits:
        return {"area": area, "status": "DISCRIMINATING", "mismatches": hits}
    # An oracle that CRASHES on the corrupted answer has also disagreed -- loudly. That is not a blind gate; it is a gate
    # with a brittle oracle, which is a different (and rarer) problem. Only a CLEAN grade of a wrong answer is blind.
    loud = any(t in text for t in ("LIVE ERROR", "Traceback (most recent call last)"))
    if loud:
        return {"area": area, "status": "DISCRIMINATING_LOUD"}
    alive = "cases" in text and "mismatch" in text
    return {"area": area, "status": "NON_DISCRIMINATING" if alive else "ORACLE_BROKEN",
            "tail": text.strip().splitlines()[-1][:120] if text.strip() else ""}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=8)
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
            if res["status"] in ("NON_DISCRIMINATING", "ORACLE_BROKEN"):
                print(f"{res['status']} {res['area']}: {res.get('tail', '')}")

    blind = [r for r in results if r["status"] == "NON_DISCRIMINATING"]
    broken = [r for r in results if r["status"] == "ORACLE_BROKEN"]
    counts = {}
    for r in results:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    print("\n" + ", ".join(f"{k}={v}" for k, v in sorted(counts.items())))
    out = os.path.join(REPO, ".testbin", "oracle_discrimination.json")
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(results, fh, indent=1)
    print(f"written {out}")
    return 1 if (blind or broken) else 0


if __name__ == "__main__":
    sys.exit(main())
