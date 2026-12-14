#!/usr/bin/env python3
"""Oracle for the `markdown_tables` area: agent/markdown_tables.py vs the C port.

Each fixture line is one case {"md": "...", "width": n}. The harness realigns and answers one row per case;
this replays the same text through the live reference and compares the whole realigned block, which is the
point -- the port's job is byte-identical padding, so a trimmed or "equivalent" comparison would hide
exactly the defects this area can have (cell widths, wcwidth of CJK, code spans holding a pipe, escaped
pipes, the divider's alignment colons, the narrow-width key-value fallback).

width is passed as None when the case omits it, which is what realign_markdown_tables expects; the harness
sends -1 for that case, so the two sides agree on "no limit".
"""
import json
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from agent.markdown_tables import realign_markdown_tables  # noqa: E402
import os


def main() -> int:
    got_rows = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            got_rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH markdown_tables: unparseable harness row {line[:120]!r} ({exc})", file=sys.stderr)
            return 1

    fx = "tests/fixtures/markdown_tables.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        with open(fx, encoding="utf-8") as fh:
            cases = [json.loads(ln) for ln in fh.read().split(chr(10)) if ln.strip()]
    except OSError as exc:
        print(f"MISMATCH markdown_tables: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    mism = 0
    if len(got_rows) != len(cases):
        mism += 1
        print(f"MISMATCH markdown_tables: harness answered {len(got_rows)} rows for {len(cases)} cases",
              file=sys.stderr)

    for i, (row, case) in enumerate(zip(got_rows, cases)):
        want = realign_markdown_tables(case.get("md", ""), case.get("width"))
        got = row.get("out")
        if got != want:
            mism += 1
            print(f"MISMATCH case {i} width={case.get('width')} md={case.get('md')!r}", file=sys.stderr)
            print(f"  got : {got!r}", file=sys.stderr)
            print(f"  want: {want!r}", file=sys.stderr)

    print(f"ORACLE markdown_tables: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
