#!/usr/bin/env python3
"""Oracle for the `file_lint` area: json.loads vs src/tools/file_lint.c.

The reference is tools/file_operations_lint.py:_lint_json_inproc, called LIVE:

    try:    json.loads(content); return True, ""
    except json.JSONDecodeError as e:
        return False, f"JSONDecodeError: {e.msg} (line {e.lineno}, column {e.colno})"

so the verdict is (valid, error TEXT) and both halves are compared here. The
error text is the point of this area: every message class CPython can emit
("Expecting value", "Expecting ',' delimiter", "Invalid \\uXXXX escape", the
3.13+ "Illegal trailing comma before end of object/array", ...) carries its own
line/column, and a port that answers one constant string would pass a
validity-only oracle while telling the model nothing about where the document
broke.

Harness output is one row per case on stdin:
    {"i": n, "valid": true|false, "err": "<text>"}
Inputs come from the fixture (the harness does not echo them back): the same
line order it reads, so case n of the output is case n of the fixture.

Usage: python tests/oracle_file_lint.py [cases.jsonl]  < harness.out
"""
from __future__ import annotations

import json
import os
import sys

sys.stdout.reconfigure(encoding="utf-8", errors="replace")
sys.stderr.reconfigure(encoding="utf-8", errors="replace")

REFERENCE_ROOT = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
def load_cases(path: str) -> list:
    with open(path, encoding="utf-8") as fh:
        return [json.loads(ln) for ln in fh.read().split("\n") if ln.strip()]


def main() -> int:
    cases_path = "tests/fixtures/file_lint.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            cases_path = arg
    if not os.path.isfile(cases_path):
        print(f"MISMATCH file_lint: cannot read the fixture ({cases_path})", file=sys.stderr)
        return 1

    if REFERENCE_ROOT not in sys.path:
        sys.path.insert(0, REFERENCE_ROOT)
    try:
        from tools.file_operations_lint import _lint_json_inproc  # noqa: E402
    except Exception as exc:  # noqa: BLE001 -- a broken reference must be loud, not a pass
        print(f"MISMATCH file_lint: cannot import the live reference ({exc})", file=sys.stderr)
        return 1

    rows = []
    for line in sys.stdin.read().split("\n"):
        if not line.strip():
            continue
        try:
            rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH file_lint: unparseable harness row {line[:120]!r} ({exc})", file=sys.stderr)
            return 1

    cases = load_cases(cases_path)
    mism = 0
    if len(rows) != len(cases):
        mism += 1
        print(f"MISMATCH file_lint: harness answered {len(rows)} rows for {len(cases)} cases",
              file=sys.stderr)

    for i, (got, case) in enumerate(zip(rows, cases)):
        content = case.get("in")
        if not isinstance(content, str):
            mism += 1
            print(f"MISMATCH case {i}: fixture line has no string 'in' ({case!r})", file=sys.stderr)
            continue
        want_ok, want_err = _lint_json_inproc(content)
        want_valid = bool(want_ok)
        got_valid = got.get("valid")
        got_err = got.get("err")
        if got.get("i") != i:
            mism += 1
            print(f"MISMATCH case {i}: harness labelled this answer {got.get('i')!r}", file=sys.stderr)
        if got_valid != want_valid or got_err != want_err:
            mism += 1
            print(f"MISMATCH case {i}: in={content!r}", file=sys.stderr)
            print(f"  got : valid={got_valid!r} err={got_err!r}", file=sys.stderr)
            print(f"  want: valid={want_valid!r} err={want_err!r}", file=sys.stderr)

    print(f"ORACLE file_lint: {len(cases)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
