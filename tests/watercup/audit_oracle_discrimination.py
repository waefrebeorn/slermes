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


def _invert(v):
    """A mutation that survives coercion.

    A sentinel STRING is not enough: several oracles compare with `bool(py) != bool(got)`, so a truthy mutant "matches"
    a truthy answer. fastregion looked blind purely because of that -- bool("__MUTANT__") is True. Invert the VALUE
    class instead: booleans flip, numbers move, strings/objects become None (the opposite of a present answer).
    """
    if isinstance(v, bool):
        return not v
    if isinstance(v, (int, float)):
        return v + 1
    if v is None:
        return MUTANT
    if isinstance(v, str):
        # NOT None: oracles routinely normalise with `got = r["out"] or None`, so "" -> None collides with a None
        # answer and the wrong value "matches". Keep the type, change the value.
        return (v + "_MUT") if v else "MUT_EMPTY"
    return MUTANT          # dict/list: a different type is always a disagreement


def mutate_variants(line: str):
    """Yield several single-field corruptions. An oracle may legitimately watch a different field than `out.ret`
    (run_gaps_fix diffs the ordered SEAM TRACE, so corrupting `ret` proves nothing), therefore the area is only blind
    if NO corruption is noticed."""
    try:
        rec = json.loads(line)
    except ValueError:
        return
    out = rec.get("out")
    if isinstance(out, dict) and out:
        k = "ret" if "ret" in out else sorted(out)[0]
        r2 = json.loads(line)
        r2["out"][k] = _invert(r2["out"][k])
        yield json.dumps(r2)
        tr = out.get("trace")
        if isinstance(tr, list) and tr and isinstance(tr[0], dict):
            r3 = json.loads(line)
            e = r3["out"]["trace"][0]
            if "ret" in e:
                e["ret"] = _invert(e["ret"])
            elif "ev" in e:
                e["ev"] = "_MUTANT_EV_"
            else:
                e["args"] = {"__mutant__": True}
            yield json.dumps(r3)
            if len(tr) > 1:
                r4 = json.loads(line)
                r4["out"]["trace"][1]["ev"] = "_MUTANT_EV_"
                yield json.dumps(r4)
        return
    if out is not None or "out" in rec:
        r2 = json.loads(line)
        r2["out"] = _invert(out)
        yield json.dumps(r2)
        return
    # Older/other schema: the answer sits at top-level "ret" with the seam trace beside it (46 areas emit
    # {"func":..,"in":..,"ret":..,"trace":[..],"st":{}}). Same question, different field name.
    # Third schema seen in the tree: {"page":..,"ok":1,"err":""} (validate_page). `ok` is an int flag, so _invert's +1
    # keeps it truthy; flip the flag instead.
    if "ok" in rec and isinstance(rec["ok"], int) and not isinstance(rec["ok"], bool):
        r2 = json.loads(line)
        r2["ok"] = 1 - (1 if r2["ok"] else 0)
        yield json.dumps(r2)
        r3 = json.loads(line)
        if isinstance(r3.get("err"), str):
            r3["err"] = "MUT_ERR"
        else:
            r3["page"] = {"__mutant__": True}
        yield json.dumps(r3)
        return
    if "ret" in rec:
        r2 = json.loads(line)
        r2["ret"] = _invert(r2["ret"])
        yield json.dumps(r2)
        tr = rec.get("trace")
        if isinstance(tr, list) and tr and isinstance(tr[0], dict):
            r3 = json.loads(line)
            e = r3["trace"][0]
            if "ret" in e:
                e["ret"] = _invert(e["ret"])
            else:
                e["ev"] = "_MUTANT_EV_"
            yield json.dumps(r3)


def mutate(line: str):
    """Corrupt ONE answer in an output line. Returns None when there is nothing to corrupt."""
    try:
        rec = json.loads(line)
    except ValueError:
        return None
    out = rec.get("out")
    if isinstance(out, dict) and out:
        k = "ret" if "ret" in out else sorted(out)[0]
        out[k] = _invert(out[k])
    elif out is not None or "out" in rec:
        rec["out"] = _invert(out)
    else:
        return None
    return json.dumps(rec)


def grade_area(area, env, lines):
    """Feed a (possibly corrupted) harness stream to the oracle and classify its reaction."""
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    payload = ("\n".join(lines) + "\n").encode("utf-8")
    grade = subprocess.run([PYBIN, oracle], input=payload, capture_output=True, env=env)
    text = (grade.stdout + grade.stderr).decode("utf-8", "replace")
    if "HARNESS-ENV not isolated" in text or "needs SLERMES_HOME" in text:
        sys.path.insert(0, os.path.join(TESTS, "watercup"))
        from ledger import _sandbox_env  # noqa: E402
        env = _sandbox_env(area)
        grade = subprocess.run([PYBIN, oracle], input=payload, capture_output=True, env=env)
        text = (grade.stdout + grade.stderr).decode("utf-8", "replace")
    hits = text.count("MISMATCH")
    if hits:
        return {"area": area, "status": "DISCRIMINATING", "mismatches": hits}
    # An oracle that CRASHES on the corrupted answer has also disagreed -- loudly. Only a CLEAN grade of a wrong answer
    # is blind.
    if any(t in text for t in ("LIVE ERROR", "Traceback (most recent call last)")):
        return {"area": area, "status": "DISCRIMINATING_LOUD"}
    alive = "cases" in text and "mismatch" in text
    return {"area": area, "status": "NON_DISCRIMINATING" if alive else "ORACLE_BROKEN",
            "tail": text.strip().splitlines()[-1][:120] if text.strip() else ""}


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
    # Try each corruption in turn; an oracle may legitimately watch a different field (a trace-diffing oracle ignores
    # `ret`). The area is blind only when NOT ONE corruption is noticed.
    tried = 0
    res = {"area": area, "status": "UNMUTABLE"}
    for idx, l in enumerate(lines):
        for mutated in mutate_variants(l) or []:
            changed = list(lines)
            changed[idx] = mutated
            res = grade_area(area, env, changed)
            tried += 1
            if res["status"] != "NON_DISCRIMINATING":
                res["mutations_tried"] = tried
                return res
        if tried:
            break
    res["mutations_tried"] = tried
    return res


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
    # A partial run (--only/--limit) must NOT clobber the whole-tree artifact: doing that silently replaced a
    # 2,370-area result with one area, and the loud/non-discriminating lists were lost with it.
    name = "oracle_discrimination.json"
    if args.only:
        name = f"oracle_discrimination.{args.only}.json"
    elif args.limit and args.limit < len(areas):
        name = f"oracle_discrimination.limit{args.limit}.json"
    out = os.path.join(REPO, ".testbin", name)
    with open(out, "w", encoding="utf-8", newline="\n") as fh:
        json.dump(results, fh, indent=1)
    print(f"written {out}")
    return 1 if (blind or broken) else 0


if __name__ == "__main__":
    sys.exit(main())
