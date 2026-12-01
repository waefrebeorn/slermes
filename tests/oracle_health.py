#!/usr/bin/env python3
"""oracle_health.py -- find areas that are measured by nothing while still grading green.

The native sweep (`tests/watercup/sweep.exe`) compares a harness's bytes to the bytes recorded the last time the
oracle ran. It never runs Python. So an area whose reference module MOVED, was REPLACED, or whose oracle now raises at
import time keeps grading `MATCH` from an expectation written before the break -- measured in 2026-12-01:

    async_delegation_flow2   ModuleNotFoundError: No module named 'tools.async_delegation'   (sweep: MATCH)
    discord_adapter_flow7    FATAL ... missing free def _standalone_close_response           (sweep: MATCH)

This gate answers the question the sweep cannot: can the oracle still start and reach a verdict at all? Every oracle is
run with EMPTY stdin -- no cases, so nothing is compared -- and it must still print its own `ORACLE <area>: ...` line.
An oracle that dies before that line is not measuring anything, whatever .testbin/expected/<area>.expected says.

Verdicts:
    OK           printed its ORACLE line (the case counts here are 0; this gate measures startup, not coverage)
    NO_VERDICT   exited without an ORACLE line -- the oracle's own guard, or a silent death
    SETUP_FAILED the traceback names a missing module/def/name: the reference moved or was deleted

FAKE_GREEN is the one that matters: no verdict AND a recorded expectation that says graded=green.

Usage: python tests/oracle_health.py [--only PREFIX] [--jobs N] [--verbose]
Exit: 0 when nothing is FAKE_GREEN, 1 otherwise.
"""
from __future__ import annotations

import concurrent.futures
import glob
import json
import os
import re
import subprocess
import sys

REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TESTS = os.path.join(REPO, "tests")
EXPECTED = os.path.join(REPO, ".testbin", "expected")
VENV_PY = os.path.join(os.path.dirname(REPO), "hermes-agent", ".venv", "Scripts", "python.exe")
PY = VENV_PY if os.path.isfile(VENV_PY) else sys.executable

SETUP_MARKERS = ("ModuleNotFoundError", "ImportError", "missing free def", "oracle setup failed",
                 "NameError", "AttributeError", "FileNotFoundError")


def recorded_green(area: str) -> bool:
    try:
        with open(os.path.join(EXPECTED, area + ".expected"), encoding="utf-8", errors="replace") as fh:
            for line in fh:
                if line.startswith("graded="):
                    return line.strip() == "graded=green"
    except OSError:
        pass
    return False


CACHE = os.path.join(REPO, ".testbin", "oracle_health.json")


def _load_cache() -> dict:
    try:
        with open(CACHE, encoding="utf-8") as fh:
            return json.load(fh)
    except (OSError, ValueError):
        return {}


def _save_cache(c: dict) -> None:
    try:
        os.makedirs(os.path.dirname(CACHE), exist_ok=True)
        tmp = CACHE + ".%d.tmp" % os.getpid()
        with open(tmp, "w", encoding="utf-8", newline="\n") as fh:
            json.dump(c, fh, indent=1, sort_keys=True)
        os.replace(tmp, CACHE)
    except OSError:
        pass


def _stamp(path: str) -> str:
    st = os.stat(path)
    return "%d:%d" % (st.st_size, int(st.st_mtime))


def sample_input(area: str, n: int = 12) -> bytes:
    """One real case beats an empty stdin.

    Empty stdin proves only that the oracle survives import. An oracle that answers "0 cases" to empty input (a
    deliberate guard, e.g. `VACUOUS ...: 0 cases reached the oracle`) is indistinguishable from one that died, which is
    why the first version of this gate flagged w27_adapter_878564_p1..p5 as FAKE_GREEN when those areas were baked at
    45/54 cases, 0 mismatches. Feeding one recorded case asks the question that matters: does the reference still load
    AND answer?
    """
    path = os.path.join(REPO, "tests", "fixtures", area + ".jsonl")
    # A sample, not one case: several oracles refuse fewer than 10 ("a gate needs real coverage", w27_adapter_878564_p*).
    try:
        with open(path, "rb") as fh:
            out = []
            for line in fh:
                if line.strip():
                    out.append(line if line.endswith(b"\n") else line + b"\n")
                    if len(out) >= n:
                        break
            return b"".join(out)
    except OSError:
        return b""


def check(path: str) -> tuple[str, str, str]:
    area = os.path.basename(path)[len("oracle_"):-len(".py")]
    try:
        run = subprocess.run([PY, path], input=sample_input(area), capture_output=True, timeout=180,
                             env=dict(os.environ, PYTHONUTF8="1", PYTHONIOENCODING="utf-8"))
    except subprocess.TimeoutExpired:
        return area, "NO_VERDICT", "timed out after 180s"
    out = (run.stdout + b"\n" + run.stderr).decode("utf-8", "replace")
    m = re.search(r"^ORACLE .*?: (\d+) cases", out, re.M)
    if m:
        if int(m.group(1)) > 0:
            return area, "OK", ""
        # A full run can still answer "0 cases" -- but the sample was non-empty and the fixture exists, so this is the
        # oracle's own coverage policy talking, not a dead reference. GUARD, not FAKE_GREEN.
        if sample_input(area):
            return area, "GUARD", "reports 0 cases on a non-empty fixture"
        return area, "NO_VERDICT", "verdict line reports 0 cases (fixture empty or unreadable)"
    # Oracles with a cohort/coverage guard abort with a FATAL when the run did not touch every ported name
    # (executions_worker_flow: "FATAL func set mismatch absent=[...]"). With a 12-case sample that is expected: the
    # reference started, answered, and policed itself. A guard is evidence of life, not of death.
    if "func set mismatch" in out and sample_input(area):
        return area, "GUARD", "cohort guard fired on the sample"
    # JSON-mode oracles (turn_retry_state) answer per case and print no summary line: their verdict IS the corrected
    # case stream. One parseable object is a verdict; zero is not.
    json_lines = 0
    for line in out.splitlines():
        s = line.strip()
        if s.startswith("{") and s.endswith("}"):
            try:
                json.loads(s)
                json_lines += 1
            except ValueError:
                pass
    if json_lines:
        return area, "OK", "json-mode (%d lines)" % json_lines
    tail = [l for l in out.strip().splitlines() if l.strip()]
    last = tail[-1][:160] if tail else "<no output>"
    verdict = "SETUP_FAILED" if any(m in out for m in SETUP_MARKERS) else "NO_VERDICT"
    return area, verdict, last


def main(argv: list[str]) -> int:
    only = None
    jobs = 8
    verbose = "--verbose" in argv
    for i, a in enumerate(argv):
        if a == "--only" and i + 1 < len(argv):
            only = argv[i + 1]
        if a == "--jobs" and i + 1 < len(argv):
            jobs = int(argv[i + 1])

    paths = sorted(glob.glob(os.path.join(TESTS, "oracle_*.py")))
    if only:
        paths = [p for p in paths if os.path.basename(p).startswith("oracle_" + only)]
    # Cache on the oracle's own size+mtime: this gate costs about one interpreter per area, which is fine after an
    # upstream pull and far too slow for every edit. --force re-runs everything.
    force = "--force" in argv
    cache = _load_cache()
    todo, rows = [], []
    for p in paths:
        area = os.path.basename(p)[len("oracle_"):-len(".py")]
        hit = cache.get(area)
        if not force and isinstance(hit, dict) and hit.get("stamp") == _stamp(p):
            rows.append((area, hit.get("verdict", "NO_VERDICT"), hit.get("detail", ""), recorded_green(area)))
        else:
            todo.append(p)
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        for area, verdict, detail in ex.map(check, todo):
            rows.append((area, verdict, detail, recorded_green(area)))
            cache[area] = {"stamp": _stamp(os.path.join(TESTS, "oracle_" + area + ".py")),
                           "verdict": verdict, "detail": detail}
    if todo:
        _save_cache(cache)

    # An oracle with neither a fixture nor a recorded expectation is a tool (tests/oracle_drift.py, oracle_health.py
    # itself), not an area: it has no C harness and the sweep never grades it. Counting it as broken would bury the real
    # findings in noise.
    def _is_area(a: str) -> bool:
        return (os.path.isfile(os.path.join(TESTS, "fixtures", a + ".jsonl"))
                or os.path.isfile(os.path.join(EXPECTED, a + ".expected")))

    nonarea = [(a, d) for a, v, d, g in rows if v != "OK" and not _is_area(a)]
    rows = [r for r in rows if _is_area(r[0]) or r[1] == "OK"]
    dead = ("SETUP_FAILED", "NO_VERDICT", "NO_OUTPUT")
    fake = [(a, d) for a, v, d, green in rows if v in dead and green]
    broken = [(a, v, d) for a, v, d, green in rows if v in dead]

    for area, verdict, detail in broken:
        flag = "FAKE_GREEN" if any(a == area for a, _ in fake) else verdict
        print("%-14s %-42s %s" % (flag, area, detail))
    print("\n%d oracles, %d reached a verdict, %d did not, %d FAKE_GREEN%s"
          % (len(rows), len(rows) - len(broken), len(broken), len(fake),
             ("  (%d non-area oracles skipped: %s)" % (len(nonarea), ", ".join(a for a, _ in nonarea)))
             if nonarea else ""))
    if verbose:
        for area, verdict, detail, green in rows:
            if verdict == "OK":
                print("OK             %-42s recorded_green=%s" % (area, green))
    return 1 if fake else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
