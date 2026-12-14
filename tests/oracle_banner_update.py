#!/usr/bin/env python3
"""Oracle for the `banner_update` area: hermes_cli/banner.py:_format_update_notice vs the C port.

Fixture: one case per line, {"behind": N}.

Nothing is seamed: the reference function resolves its own command (`recommended_update_command()` for a counted
update, `get_managed_update_command()` for an uncounted one) and the port resolves the same values through its
own config layer, so both sides read the same $HERMES_HOME and a difference in that resolution is a difference
worth seeing rather than something to paper over.

The cases that matter:
  * behind > 0 -> the plural ladder (1 commit / 2 commits) and the yellow markup the caller renders;
  * behind == 0 and behind < 0 -> the uncounted branch, whose suffix exists only when a managed update command
    is configured (None on a bare home, which is what both processes see here).
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from hermes_cli.banner import _format_update_notice  # noqa: E402
import os


def main() -> int:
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
            print(f"MISMATCH banner_update: unparseable harness row {line[:120]!r} ({exc})", file=sys.stderr)
            return 1

    fx = "tests/fixtures/banner_update.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        with open(fx, encoding="utf-8") as fh:
            cases = [json.loads(ln) for ln in fh.read().split(chr(10)) if ln.strip()]
    except OSError as exc:
        print(f"MISMATCH banner_update: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    mism = 0
    if len(rows) != len(cases):
        mism += 1
        print(f"MISMATCH banner_update: harness answered {len(rows)} rows for {len(cases)} cases", file=sys.stderr)

    for i, (got, case) in enumerate(zip(rows, cases)):
        behind = int(case.get("behind", 0))
        want = _format_update_notice(behind)
        if got.get("out") != want:
            mism += 1
            print(f"MISMATCH case {i} behind={behind}", file=sys.stderr)
            print(f"  got : {got.get('out')!r}", file=sys.stderr)
            print(f"  want: {want!r}", file=sys.stderr)

    print(f"ORACLE banner_update: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
