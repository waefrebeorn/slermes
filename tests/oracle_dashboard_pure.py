#!/usr/bin/env python3
"""Oracle: dashboard_pure — the Desktop-local serve predicate and the backend.lock.json contract.

Grades hermes_cli/dashboard_procs.py's own functions:
  _is_desktop_local_serve_cmdline  (a kill decision: canonical subcommand token, --host, --port)
  _valid_lockfile_payload          (schema/protocol/ownership/nonce/fingerprint/pid/port/logPath)

The module imports cleanly here, so this runs the reference functions themselves rather than an AST copy.
The fixture is the same file the harness read (argv[1]); answers arrive on stdin in case order.

`hermes_home` is not graded: it returns the process home, which differs between this oracle and the C
harness by construction (both inherit their caller's environment).
"""
from __future__ import annotations

import json
import os
import sys

Q = os.environ.get("SLERMES_QUARRY") or os.path.expanduser("~/hermes-agent")
sys.path.insert(0, Q)

from hermes_cli.dashboard_procs import (  # noqa: E402
    _is_desktop_local_serve_cmdline,
    _valid_lockfile_payload,
)


def main() -> int:
    # bake runs oracles with the fixture on stdin, not as an argument, so locate the case list next to us and
    # keep an argv override for hand runs.
    fixture = sys.argv[1] if len(sys.argv) > 1 else os.path.join(
        os.path.dirname(os.path.abspath(__file__)), "fixtures", "dashboard_pure.jsonl")
    with open(fixture, encoding="utf-8") as fh:
        raw = fh.read()
    # The case list is JSONL (one case per line) or a single JSON array; accept both so the fixture format
    # cannot decide whether the area is measurable.
    stripped = raw.lstrip()
    if stripped.startswith("["):
        cases = json.loads(stripped)
    else:
        cases = [json.loads(ln) for ln in raw.splitlines() if ln.strip() and not ln.lstrip().startswith("#")]
    outs = []
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if line.startswith("{"):
            outs.append(json.loads(line))

    cases_graded = mism = 0
    for idx, case in enumerate(cases):
        op = case.get("op")
        if op not in ("is_desktop_serve", "valid_lockfile"):
            continue
        if op == "is_desktop_serve":
            want = bool(_is_desktop_local_serve_cmdline(case.get("cmd", "")))
        else:
            try:
                parsed = json.loads(case.get("json", "{}"))
            except Exception:  # noqa: BLE001 -- an unparseable body is simply invalid
                parsed = None
            want = bool(_valid_lockfile_payload(parsed, case.get("ownership", "")))
        # The harness emits one line per case, in order, with the op echoed.
        got_rec = outs[idx] if idx < len(outs) else {}
        if got_rec.get("op") != op:
            print(f"MISMATCH case {idx}: op echo {got_rec.get('op')!r} != {op!r}", file=sys.stderr)
            mism += 1
            cases_graded += 1
            continue
        got = got_rec.get("out")
        cases_graded += 1
        if bool(got) != want:
            mism += 1
            print(f"MISMATCH case {idx} {op} {case!r}: got={got!r} want={want!r}", file=sys.stderr)

    print("NOTE dashboard_pure: coverage=is_desktop_serve,valid_lockfile (hermes_home env-coupled, not graded)",
          file=sys.stderr)
    print(f"ORACLE dashboard_pure: {cases_graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
