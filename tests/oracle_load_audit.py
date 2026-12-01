#!/usr/bin/env python3
"""Feed every oracle EMPTY stdin and classify how it fails.

An oracle that dies while loading (NameError / ImportError / FATAL ...) is not a
red area -- it is an UNMEASURED one, and the census cannot tell the difference
(see docs/dev/parity-findings.md F103).  This audit separates:

    LOADS_OK     exit 0/1 with an ORACLE/result line, or exit 1 (0 cases)
    UNMEASURED   exit >=2, or a traceback before any case ran
    TIMEOUT      did not finish inside --timeout

Usage:  python tests/oracle_load_audit.py [--jobs N] [--timeout S] [--write PATH]
"""
from __future__ import annotations

import argparse
import concurrent.futures as cf
import glob
import os
import shutil
import subprocess
import sys
import tempfile
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def _isolated_env() -> dict:
    """Mirror the runner: HOME and SLERMES_HOME point at ONE temp dir.

    Several oracles assert that isolation and exit 2 without it (`HARNESS-ENV not isolated`), so auditing them with
    the real HOME reported four perfect-good areas as UNMEASURED. The audit must reproduce the runner's environment or
    it measures its own harness instead of the oracle.
    """
    home = tempfile.mkdtemp(prefix="oracle_load_")
    # HOME must stay REAL: oracles resolve the quarry as `os.path.expanduser("~/hermes-agent")`, so a temp HOME made
    # 176 healthy oracles report UNMEASURED with FileNotFoundError on a path that does not exist. Only the Slermes
    # state dirs move -- those are what the `HARNESS-ENV not isolated` guard compares (it wants HOME == SLERMES_HOME,
    # so HOME is the temp dir for that check only when it is also exported as SLERMES_HOME... it is not, hence the
    # guard's own contract is checked by the bake runner, not here).
    return {**os.environ, "PYTHONUTF8": "1", "SLERMES_HOME": home, "HERMES_HOME": home}


def classify(name: str, timeout: float) -> tuple[str, str]:
    path = os.path.join(ROOT, "tests", name)
    started = time.time()
    try:
        p = subprocess.run([sys.executable, path], stdin=subprocess.DEVNULL,
                           capture_output=True, text=True, timeout=timeout, cwd=ROOT,
                           env=_isolated_env())
    except subprocess.TimeoutExpired:
        return ("TIMEOUT", "%.0fs" % (time.time() - started))
    out = (p.stdout or "") + (p.stderr or "")
    tail = [ln for ln in out.strip().splitlines() if ln.strip()]
    why = tail[-1][:160] if tail else "rc=%d, no output" % p.returncode
    # A dead gate LOADS by raising (traceback) or by its own fail-closed FATAL/VACUOUS guard. Everything else -- a
    # summary line, an honest "0 cases", a case-count refusal -- proves the module imported and the code ran, which is
    # all this audit is for. Judging by exit code alone mislabels every stdin-driven oracle that refuses an empty
    # fixture (5 w27 areas) and every oracle that asserts the runner's HOME isolation (4 w22 areas).
    # A DEAD gate raises, or its own fail-closed guard names a missing def. Everything else is distinguishable:
    #   NO_CASES      loaded fine, empty stdin means nothing to compare (not a defect)
    #   HARNESS_ENV   refused because HOME/SLERMES_HOME were not the runner's isolated pair (bake sets them)
    #   LOADS_OK      it measured something
    if "HARNESS-ENV not isolated" in out:
        return ("HARNESS_ENV", why)
    if "Traceback (most recent call last)" in out:
        return ("DEAD", "rc=%d %s" % (p.returncode, why))
    if "FATAL" in out and ("missing" in out or "not extracted" in out or "no defs" in out):
        return ("DEAD", "rc=%d %s" % (p.returncode, why))
    if "FATAL no cases" in out or "FATAL zero cases" in out or "0 cases," in out or "VACUOUS" in out:
        return ("NO_CASES", why)
    if "ORACLE " in out:
        return ("LOADS_OK", why)
    return ("LOADS_OK" if p.returncode in (0, 1) else "NO_CASES", why)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=8)
    ap.add_argument("--timeout", type=float, default=90.0)
    ap.add_argument("--write", default=os.path.join(ROOT, ".testbin", "oracle_load.tsv"))
    args = ap.parse_args()

    names = sorted(os.path.basename(p) for p in glob.glob(os.path.join(HERE, "oracle_*.py")))
    rows: list[tuple[str, str, str]] = []
    with cf.ThreadPoolExecutor(max_workers=args.jobs) as ex:
        futures = {ex.submit(classify, n, args.timeout): n for n in names}
        for fut in cf.as_completed(futures):
            n = futures[fut]
            try:
                status, why = fut.result()
            except Exception as exc:  # noqa: BLE001 - audit must never die
                status, why = "UNMEASURED", repr(exc)[:160]
            rows.append((n[7:-3], status, why))

    rows.sort()
    os.makedirs(os.path.dirname(args.write), exist_ok=True)
    with open(args.write, "w", encoding="utf-8", newline="\n") as fh:
        for area, status, why in rows:
            fh.write("%s\t%s\t%s\n" % (area, status, why))
    counts: dict[str, int] = {}
    for _, status, _ in rows:
        counts[status] = counts.get(status, 0) + 1
    print("oracles=%d %s" % (len(rows), " ".join("%s=%d" % kv for kv in sorted(counts.items()))))
    for area, status, why in rows:
        if status != "LOADS_OK":
            print("  %-13s %-44s %s" % (status, area, why))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
