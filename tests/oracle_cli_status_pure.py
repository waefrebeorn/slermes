#!/usr/bin/env python3
"""Oracle for the `cli_status_pure` area: the two pure status helpers.

  cli_status_goal_segment   <- CLIStatusBarMixin._status_bar_goal_segment
  cli_status_fmt_stash_age  <- CLIStatusBarMixin._fmt_stash_age

Fixture: one case per line, {"op": "goal", "snapshot": {...}} or {"op": "age", "delta_secs": N}.

The reference age helper reads time.monotonic() itself; the harness hands the port both ends of the interval
(now = 1000000.0, stashed_at = now - delta) and this oracle patches the module's clock to the same `now`, so
what is compared is the threshold ladder (<10s just now, <90s ago_seconds, <60min ago_minutes, else ago_hours)
and not the host clock.

The goal segment goes through `t()`; the oracle calls the reference's own `t`, so the translated strings are
compared verbatim rather than re-typed in the test.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

import hermes_cli.cli_status_bar_mixin as M  # noqa: E402
import os

NOW = 1000000.0


def main() -> int:
    # The status strings carry glyphs (the goal marker U+2299); a Windows console code page cannot encode them,
    # so a MISMATCH message would die in the encoder instead of reporting the diff.
    for stream in (sys.stdout, sys.stderr):
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")
        except Exception:  # noqa: BLE001
            pass
    rows = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH cli_status_pure: unparseable harness row {line[:120]!r} ({exc})", file=sys.stderr)
            return 1

    fx = "tests/fixtures/cli_status_pure.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        with open(fx, encoding="utf-8") as fh:
            cases = [json.loads(ln) for ln in fh.read().split(chr(10)) if ln.strip()]
    except OSError as exc:
        print(f"MISMATCH cli_status_pure: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    class Clock:
        @staticmethod
        def monotonic():
            return NOW

    real_time = M.time
    M.time = Clock

    mism = 0
    if len(rows) != len(cases):
        mism += 1
        print(f"MISMATCH cli_status_pure: harness answered {len(rows)} rows for {len(cases)} cases", file=sys.stderr)

    try:
        for i, (got, case) in enumerate(zip(rows, cases)):
            op = case.get("op")
            if op == "goal":
                want = M.CLIStatusBarMixin._status_bar_goal_segment(case.get("snapshot") or {})
            elif op == "age":
                want = M.CLIStatusBarMixin._fmt_stash_age(NOW - float(case.get("delta_secs", 60)))
            else:
                want = None
            if got.get("out") != want:
                mism += 1
                print(f"MISMATCH case {i} op={op} case={case}", file=sys.stderr)
                print(f"  got : {got.get('out')!r}", file=sys.stderr)
                print(f"  want: {want!r}", file=sys.stderr)
    finally:
        M.time = real_time

    print(f"ORACLE cli_status_pure: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
