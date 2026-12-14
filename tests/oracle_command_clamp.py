#!/usr/bin/env python3
"""Oracle for the `command_clamp` area: hermes_cli/commands_platforms.py:_clamp_command_names vs the C port
(commands_clamp_names in src/cli/gateway_command_sanitize.c).

Fixture: one case per line, {"entries": [[name, desc, key], ...], "reserved": [name, ...]}. The harness used to
read a blank-line block format that the baker cannot discover (it joins on *.jsonl), which is why this area sat
in NOORACLE behind a harness that worked.

The rules the cases exist to pin down:
  * a name at the 32-char limit is untouched; an over-long one is truncated to 32;
  * a truncation that collides with a reserved name or an earlier entry falls back to a 31-char prefix plus a
    digit 0-9, trying the digits in order;
  * when all ten digit variants are taken the entry is silently DROPPED, not kept under a duplicate name;
  * a short name that collides is dropped, its neighbours survive;
  * an empty name is not "reserved", so it passes through verbatim;
  * the extra tuple elements (the key) survive the clamp unchanged.

`dropped` is not compared: the reference reports nothing equivalent, and a truncation is not a drop.
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from hermes_cli.commands_platforms import _clamp_command_names  # noqa: E402
import os


def load_cases(path: str):
    with open(path, encoding="utf-8") as fh:
        return [json.loads(ln) for ln in fh.read().split(chr(10)) if ln.strip()]


def main() -> int:
    rows = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH command_clamp: unparseable harness row {line[:120]!r} ({exc})", file=sys.stderr)
            return 1

    fx = "tests/fixtures/command_clamp.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        cases = load_cases(fx)
    except OSError as exc:
        print(f"MISMATCH command_clamp: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    mism = 0
    if len(rows) != len(cases):
        mism += 1
        print(f"MISMATCH command_clamp: harness answered {len(rows)} rows for {len(cases)} cases", file=sys.stderr)

    for i, (got, case) in enumerate(zip(rows, cases)):
        entries = case.get("entries")
        if not isinstance(entries, list):
            want = []
        else:
            want = [{"name": n, "desc": d, "key": k}
                    for n, d, k in _clamp_command_names([tuple(e) for e in entries],
                                                        set(case.get("reserved") or []))]
        if got.get("kept") != want:
            mism += 1
            print(f"MISMATCH case {i} entries={entries} reserved={case.get('reserved')}", file=sys.stderr)
            print(f"  got : {got.get('kept')}", file=sys.stderr)
            print(f"  want: {want}", file=sys.stderr)

    print(f"ORACLE command_clamp: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
