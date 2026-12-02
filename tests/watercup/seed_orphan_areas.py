#!/usr/bin/env python3
"""Give a never-measured area its first cases.

469 harnesses in tests/ have an oracle but no fixture, and 82 of those include a source file NO fixture-backed gate
covers at all -- port code that has never had a single case run through it. The ledger cannot see such an area at all,
because it derives its AREA LIST from the fixtures.

This seeds a minimal fixture so the area becomes visible and measurable:

  1. read the func names out of the harness's dispatch (`strcmp(func, "x")` / `strcmp(func,"x")`)
  2. build one case per func with an empty payload
  3. run the harness, run the oracle on its output
  4. keep the cases ONLY if the oracle grades at least one of them and reports zero mismatches

A smoke case is not coverage -- an empty payload exercises defaults, not the decision tree. It is, however, the
difference between "invisible" and "measured, and now extendable", and any DISAGREEMENT it finds is a real divergence.
Areas the oracle refuses (it needs scripted io/state) are reported, not faked.

    python tests/watercup/seed_orphan_areas.py --jobs 4 [--only area] [--write]
"""

import argparse
import glob
import json
import os
import re
import subprocess
import sys

REPO = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
TESTS = os.path.join(REPO, "tests")
FIXTURES = os.path.join(TESTS, "fixtures")
BAKE = os.path.join(REPO, ".testbin", "bake_all")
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

FUNC_RE = re.compile(r'strcmp\s*\(\s*func\s*,\s*"([^"]+)"\s*\)')


def funcs_of(harness):
    try:
        src = open(harness, encoding="utf-8", errors="replace").read()
    except OSError:
        return []
    seen, out = set(), []
    for m in FUNC_RE.finditer(src):
        f = m.group(1)
        if f not in seen:
            seen.add(f)
            out.append(f)
    return out


def try_area(area):
    harness = os.path.join(TESTS, "t_port_" + area + ".c")
    oracle = os.path.join(TESTS, "oracle_" + area + ".py")
    exe = os.path.join(BAKE, area + ".exe")
    if not os.path.isfile(oracle):
        return {"area": area, "status": "NO_ORACLE"}
    if not os.path.isfile(exe):
        # No fixture means the baker has never been asked for this area; build it the same way the ledger does.
        sys.path.insert(0, TESTS)
        import bake_all_oracles as bake  # noqa: E402
        built, why = bake.build(area)
        if not built:
            return {"area": area, "status": "BUILD_FAIL", "why": (why or "")[:90]}
        exe = built
    # Most orphans are SELF-CONTAINED: the case matrix lives in the C source and the harness needs no stdin, so its
    # output already carries the inputs beside the answers and the oracle just recomputes. Record that as the fixture.
    empty = subprocess.run([exe], input=b"", capture_output=True)
    if empty.stdout.strip():
        g0 = subprocess.run([PYBIN, oracle], input=empty.stdout, capture_output=True)
        t0 = (g0.stdout + g0.stderr).decode("utf-8", "replace")
        m0 = re.search(r"(\d+)\s+cases,\s*(\d+)\s+mismatch", t0)
        if m0 and int(m0.group(1)) > 0 and int(m0.group(2)) == 0:
            # Record EVERY line the harness emits, verbatim. Its output is the case matrix, and only part of it is
            # strict JSON: aux_outcome_event emits 40 lines of which 19 parse, and keeping only the parsable ones wrote
            # a 19-line fixture against a 40-line run -- "case count changed: 19 -> 40" forever. The harness ignores
            # stdin, so the fixture's job here is only to carry the right NUMBER of cases and let the oracle recompute.
            # Keep EVERY line, including whitespace-only ones: the ledger compares fixture newlines with the harness's
            # output newlines, and dropping a blank line turned a 40-line run into a 39-line fixture that could never
            # match. Only the empty element after the final newline is dropped.
            _body = empty.stdout.decode("utf-8", "replace")
            raw_lines = [l.rstrip("\r") for l in _body.split("\n")]
            if raw_lines and raw_lines[-1] == "":
                raw_lines.pop()
            rows = raw_lines
            return {"area": area, "status": "SEEDED_STATIC", "graded": int(m0.group(1)), "rows": rows}
        if m0 and int(m0.group(2)) > 0:
            return {"area": area, "status": "DIVERGENT_STATIC", "graded": int(m0.group(1)),
                    "mismatches": int(m0.group(2))}
    fs = funcs_of(harness)
    if not fs:
        return {"area": area, "status": "NO_FUNCS"}
    cases = [{"func": f, "in": {}, "case": "smoke: empty payload"} for f in fs]
    payload = ("\n".join(json.dumps(c, separators=(",", ":")) for c in cases) + "\n").encode()
    run = subprocess.run([exe], input=payload, capture_output=True)
    lines = [l for l in run.stdout.decode("utf-8", "replace").split("\n") if l.strip().startswith("{")]
    if not lines:
        return {"area": area, "status": "NO_OUTPUT", "funcs": fs}
    g = subprocess.run([PYBIN, oracle], input=run.stdout, capture_output=True)
    text = (g.stdout + g.stderr).decode("utf-8", "replace")
    m = re.search(r"(\d+)\s+cases,\s*(\d+)\s+mismatch", text)
    if not m:
        return {"area": area, "status": "ORACLE_SILENT", "funcs": fs, "tail": text.strip()[-100:]}
    graded, mism = int(m.group(1)), int(m.group(2))
    if graded == 0:
        return {"area": area, "status": "NEEDS_SCRIPTS", "funcs": fs}
    if mism:
        return {"area": area, "status": "DIVERGENT", "graded": graded, "mismatches": mism, "funcs": fs}
    rows = []
    for c, l in zip(cases, lines):
        try:
            rec = json.loads(l)
        except ValueError:
            continue
        rows.append({"func": c["func"], "case": c["case"], "in": c["in"],
                     "out": rec.get("out", rec.get("ret"))})
    return {"area": area, "status": "SEEDED", "graded": graded, "rows": rows}


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--only", default="")
    ap.add_argument("--limit", type=int, default=0)
    ap.add_argument("--write", action="store_true", help="write fixtures for SEEDED areas")
    args = ap.parse_args()

    have = {os.path.basename(p)[:-6] for p in glob.glob(os.path.join(FIXTURES, "*.jsonl"))}
    areas = sorted(os.path.basename(p)[7:-2] for p in glob.glob(os.path.join(TESTS, "t_port_*.c")))
    areas = [a for a in areas if a not in have and os.path.isfile(os.path.join(TESTS, "oracle_" + a + ".py"))]
    if args.only:
        areas = [a for a in areas if a == args.only]
    if args.limit:
        areas = areas[: args.limit]

    counts = {}
    seeded = []
    for a in areas:
        res = try_area(a)
        counts[res["status"]] = counts.get(res["status"], 0) + 1
        if res["status"] in ("SEEDED", "SEEDED_STATIC", "DIVERGENT", "DIVERGENT_STATIC"):
            print(f"{res['status']} {a}: {res.get('graded')} graded"
                  f"{', ' + str(res.get('mismatches')) + ' mismatches' if res.get('mismatches') else ''}"
                  f" ({len(res.get('funcs', []))} funcs)", flush=True)
        if res["status"] in ("SEEDED", "SEEDED_STATIC"):
            seeded.append(res)
            if args.write:
                path = os.path.join(FIXTURES, a + ".jsonl")
                with open(path, "w", encoding="utf-8", newline="\n") as fh:
                    for row in res["rows"]:
                        fh.write((row if isinstance(row, str)
                                  else json.dumps(row, separators=(",", ":"))) + "\n")
                # A seeded fixture must actually GRADE. Some harnesses are part stdin-driven, so recording their
                # empty-stdin output writes a fixture whose line count the real run can never match ("case count
                # changed: 19 -> 40") and the area reports BUILD_FAIL. Twelve areas did exactly that in wave 21.
                # Verify through the ledger and roll the fixture back rather than leaving a broken area behind.
                led = subprocess.run([PYBIN, os.path.join(TESTS, "watercup", "ledger.py"),
                                      "--only", a, "--force"], capture_output=True, text=True, cwd=REPO)
                out = led.stdout + led.stderr
                if "MEASURED_MATCH" not in out:
                    verdict = next((l.strip() for l in out.splitlines()
                                    if "BUILD_FAIL" in l or "DIVERGENT" in l), "no verdict")
                    try:
                        os.remove(path)
                    except OSError:
                        pass
                    print(f"ROLLED_BACK {a}: seeded fixture does not grade ({verdict[:80]}) -- needs hand-written cases",
                          flush=True)
    print("\n" + ", ".join(f"{k}={v}" for k, v in sorted(counts.items())))
    if args.write:
        print(f"fixtures written for {len(seeded)} area(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
