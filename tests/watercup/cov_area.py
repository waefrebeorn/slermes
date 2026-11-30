#!/usr/bin/env python3
"""cov_area.py -- which port branches does an area's fixture actually reach?

The gate says the answers match. It does not say how much of the port those answers touched: gateway_windows_flow2 has
312 cases and still only takes 65.5% of the 1,841 branches in src/cli/gateway_windows_flow2.c. Green and shallow is
still shallow, and the only way to see it is to count.

Method: rebuild the area with --coverage (SLERMES_COV=1 makes bake skip its object cache -- those .o files carry no
counters), run the fixture through the fresh exe once, then read gcov's JSON.

    cov_area.py <area> [<area> ...]            per-area coverage + the first uncovered lines
    cov_area.py --rank --limit 20              biggest uncovered branch counts across every area

Read-only apart from the coverage build artefacts in .testbin/bake_all.

LIMIT: it measures the areas whose harness `#include`s the port source (one translation unit), which is where the biggest
ports live -- gateway_windows_flow2 65.5% of 1,841 branches, session_policy_flow2 74.6% of 920. For an area that links
prebuilt objects it reports "no gcov" rather than pretending: those .o files carry no counters, and rebuilding the whole
object tree with --coverage to measure one area is not worth the churn yet.
"""
from __future__ import annotations

import gzip
import json
import os
import subprocess
import sys

REPO = r"C:\Users\eman5\slermes"
BIN = os.path.join(REPO, ".testbin", "bake_all")
PY = r"C:\Users\eman5\hermes-agent\.venv\Scripts\python.exe"
BASH = r"C:\msys64\usr\bin\bash.exe"


def sh(script: str, cwd: str = REPO, timeout: int = 900):
    return subprocess.run(
        [BASH, "-lc", 'export PATH=/mingw64/bin:$PATH; export USERPROFILE="C:\\Users\\eman5"; '
                      'export LOCALAPPDATA="C:\\Users\\eman5\\AppData\\Local"; ' + script],
        cwd=cwd, capture_output=True, text=True, timeout=timeout)


def build_cov(area: str) -> str:
    env_script = (f'export SLERMES_COV=1; cd /c/Users/eman5/slermes && '
                  f'rm -f .testbin/bake_all/{area}*.gcda; '
                  f'{PY} tests/bake_all_oracles.py --only {area} --force')
    r = sh(env_script)
    if "build_failed=1" in r.stdout:
        line = next((l for l in r.stdout.splitlines() if "link:" in l or "compile:" in l), "build failed")
        return line.strip()[:120]
    return ""


def run_fixture(area: str) -> int:
    exe = os.path.join(BIN, area + ".exe")
    fx = os.path.join(REPO, "tests", "fixtures", area + ".jsonl")
    if not (os.path.isfile(exe) and os.path.isfile(fx)):
        return -1
    with open(fx, "rb") as fh:
        data = fh.read()
    return subprocess.run([exe], input=data, capture_output=True, timeout=300).returncode


def gcov_json(area: str):
    tu = os.path.join(BIN, f"t_port_{area}.gcno")
    if not os.path.isfile(tu):
        return None
    sh(f'cd /c/Users/eman5/slermes/.testbin/bake_all && rm -f *.gcov.json.gz && gcov -b -c -j t_port_{area}.gcno')
    out = []
    for fn in sorted(os.listdir(BIN)):
        if not fn.endswith(".gcov.json.gz"):
            continue
        try:
            with gzip.open(os.path.join(BIN, fn), "rt", encoding="utf-8", errors="replace") as fh:
                out.append(json.load(fh))
        except (OSError, ValueError):
            pass
    return out or None


def restore_build(area: str) -> None:
    """Put the ordinary build back.

    The coverage build is instrumented and does not come out of the shared object cache, so it REPLACES the area's exe
    with one whose bytes differ from the recorded key -- and the very next sweep reports "binary changed since the
    expectation was recorded". Measuring an area must not cost it its key.
    """
    sh(f'cd /c/Users/eman5/slermes && {PY} tests/bake_all_oracles.py --only {area} --force')


def summarize(area: str):
    # The restore MUST happen on every path, including the early exits: a coverage-instrumented exe left behind has
    # different bytes from the recorded key, so the next sweep reports "binary changed since the expectation was
    # recorded" and the area silently loses its verdict.
    try:
        return _summarize(area)
    finally:
        restore_build(area)


def _summarize(area: str):
    if build_cov(area):
        return None, "build"
    if run_fixture(area) < 0:
        return None, "no fixture"
    docs = gcov_json(area)
    if not docs:
        return None, "no gcov"
    rows = []
    for doc in docs:
      for fd in doc.get("files", []):
        f = fd.get("file", "")
        doc = fd
        lines = doc.get("lines", [])
        live = [ln for ln in lines if ln.get("count") is not None and ln.get("line_number")]
        covered = [ln for ln in live if ln["count"] > 0]
        branches = 0
        taken = 0
        dead = []
        for ln in lines:
            for br in ln.get("branches", []) or []:
                if br.get("count") is None:
                    continue
                branches += 1
                if br["count"] > 0:
                    taken += 1
                elif ln.get("count", 0) > 0:
                    # line ran but this arm never did: the interesting case
                    if ln["line_number"] not in dead:
                        dead.append(ln["line_number"])
        if "/src/" in ("/" + f.replace("\\", "/")) and branches:
            rows.append({
                "file": f.replace("\\", "/").split("/slermes/")[-1],
                "lines": len(live), "lines_hit": len(covered),
                "branches": branches, "branches_hit": taken,
                "dead": sorted(dead),
            })
    rows.sort(key=lambda r: -(r["branches"] - r["branches_hit"]))
    return rows, ""


def fmt(path: str) -> str:
    return path.replace("C:/Users/eman5/slermes/", "")


def main() -> int:
    args = sys.argv[1:]
    rank = "--rank" in args
    limit = 12
    for i, a in enumerate(args):
        if a == "--limit" and i + 1 < len(args):
            limit = int(args[i + 1])
    areas = [a for a in args if not a.startswith("--") and not a.isdigit()]
    if not areas:
        areas = sorted(x[:-6] for x in os.listdir(os.path.join(REPO, "tests", "fixtures")) if x.endswith(".jsonl"))
        areas.sort(key=lambda a: -os.path.getsize(os.path.join(REPO, "src", "..", "tests", "fixtures", a + ".jsonl")))
    if rank:
        areas = areas[:60]
    results = []
    for area in areas:
        rows, err = summarize(area)
        if err:
            print(f"{area:44s} {err}", flush=True)
            continue
        lines = sum(r["lines"] for r in rows)
        lh = sum(r["lines_hit"] for r in rows)
        br = sum(r["branches"] for r in rows)
        bh = sum(r["branches_hit"] for r in rows)
        miss = br - bh
        pct = (100.0 * bh / br) if br else 100.0
        results.append((miss, area, lines, lh, br, bh, pct, rows))
        print(f"{area:44s} lines {100.0*lh/lines if lines else 100:5.1f}%  "
              f"branches {pct:5.1f}% of {br:5d}  untaken {miss:4d}", flush=True)
        if not rank and rows:
            top = rows[0]
            print(f"    {fmt(top['file'])}: {len(top['dead'])} branch arms never taken", flush=True)
            print(f"      lines {top['dead'][:14]}", flush=True)
    results.sort(reverse=True)
    if results:
        tot_br = sum(r[4] for r in results)
        tot_bh = sum(r[5] for r in results)
        print(f"\n{len(results)} area(s): branches taken {100.0*tot_bh/tot_br if tot_br else 100:.1f}% of {tot_br}")
        if rank:
            print("\ndensest unmet coverage:")
            for miss, area, lines, lh, br, bh, pct, rows in results[:limit]:
                print(f"  {area:44s} {miss:4d} untaken of {br:5d} ({pct:5.1f}%)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
