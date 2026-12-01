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
import subprocess
import sys
import time

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)


def classify(name: str, timeout: float) -> tuple[str, str]:
    path = os.path.join(ROOT, "tests", name)
    started = time.time()
    try:
        p = subprocess.run([sys.executable, path], stdin=subprocess.DEVNULL,
                           capture_output=True, text=True, timeout=timeout, cwd=ROOT,
                           env={**os.environ, "PYTHONUTF8": "1"})
    except subprocess.TimeoutExpired:
        return ("TIMEOUT", "%.0fs" % (time.time() - started))
    out = (p.stdout or "") + (p.stderr or "")
    if "ORACLE " in p.stdout or p.returncode in (0, 1) and "Traceback" not in out:
        return ("LOADS_OK", out.strip().splitlines()[-1][:160] if out.strip() else "no output")
    tail = [ln for ln in out.strip().splitlines() if ln.strip()]
    why = tail[-1][:160] if tail else "rc=%d, no output" % p.returncode
    if p.returncode in (0, 1) and "Traceback" not in out:
        return ("LOADS_OK", why)
    return ("UNMEASURED", "rc=%d %s" % (p.returncode, why))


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
