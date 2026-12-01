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


def check(path: str) -> tuple[str, str, str]:
    area = os.path.basename(path)[len("oracle_"):-len(".py")]
    try:
        run = subprocess.run([PY, path], input=b"", capture_output=True, timeout=180,
                             env=dict(os.environ, PYTHONUTF8="1", PYTHONIOENCODING="utf-8"))
    except subprocess.TimeoutExpired:
        return area, "NO_VERDICT", "timed out after 180s"
    out = (run.stdout + b"\n" + run.stderr).decode("utf-8", "replace")
    if re.search(r"^ORACLE ", out, re.M):
        return area, "OK", ""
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
    rows = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
        for area, verdict, detail in ex.map(check, paths):
            rows.append((area, verdict, detail, recorded_green(area)))

    fake = [(a, d) for a, v, d, green in rows if v != "OK" and green]
    broken = [(a, v, d) for a, v, d, green in rows if v != "OK"]

    for area, verdict, detail in broken:
        flag = "FAKE_GREEN" if any(a == area for a, _ in fake) else verdict
        print("%-14s %-42s %s" % (flag, area, detail))
    print("\n%d oracles, %d reached a verdict, %d did not, %d FAKE_GREEN"
          % (len(rows), len(rows) - len(broken), len(broken), len(fake)))
    if verbose:
        for area, verdict, detail, green in rows:
            if verdict == "OK":
                print("OK             %-42s recorded_green=%s" % (area, green))
    return 1 if fake else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
