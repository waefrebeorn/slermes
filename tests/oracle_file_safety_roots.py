#!/usr/bin/env python3
"""Oracle for the `file_safety_roots` area: agent/file_safety.py:get_safe_write_roots vs the C port.

Each fixture line is `roots <value>`: the harness exports HERMES_WRITE_SAFE_ROOT=<value>, calls the port and
reports the resolved set. This replays the same value through the reference and compares the sets.

What the cases are for:
  * the separator. os.pathsep is ';' on Windows. A port that hardcoded ':' turns the single path
    "C:/one" into two entries ("C" and "/one") and still looks perfect on POSIX, so the drive-letter cases
    exist to catch exactly that.
  * ~ expansion and realpath normalisation ("." and ".." components collapse).
  * entries that do not exist: Python's realpath returns the path unchanged, a C realpath returns NULL, and
    a port that drops the entry is disagreeing rather than being tidy.
  * empty entries (filter(None, ...)) and a bare empty value.

Paths are compared with '\\' normalised to '/', because both sides resolve on the same host and a separator
spelling difference is not a behaviour difference.
"""
import json
import os
import sys

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from agent.file_safety import get_safe_write_roots  # noqa: E402


def norm(paths):
    return sorted(str(p).replace("\\", "/") for p in paths)


def main() -> int:
    got_rows = []
    for line in sys.stdin.read().split(chr(10)):
        line = line.strip()
        if not line:
            continue
        try:
            got_rows.append(json.loads(line))
        except json.JSONDecodeError as exc:
            print(f"MISMATCH file_safety_roots: unparseable harness row {line!r} ({exc})", file=sys.stderr)
            return 1

    fx = "tests/fixtures/file_safety_roots.jsonl"
    for arg in sys.argv[1:]:
        if arg.endswith(".jsonl"):
            fx = arg
    try:
        with open(fx, encoding="utf-8") as fh:
            values = [ln[6:] if ln.startswith("roots ") else ln[5:]
                      for ln in fh.read().split(chr(10)) if ln.startswith("roots")]
    except OSError as exc:
        print(f"MISMATCH file_safety_roots: cannot read the fixture ({exc})", file=sys.stderr)
        return 1

    mism = 0
    if len(got_rows) != len(values):
        mism += 1
        print(f"MISMATCH file_safety_roots: harness answered {len(got_rows)} rows for {len(values)} values",
              file=sys.stderr)

    saved = os.environ.get("HERMES_WRITE_SAFE_ROOT")
    try:
        for i, (row, value) in enumerate(zip(got_rows, values)):
            os.environ["HERMES_WRITE_SAFE_ROOT"] = value
            want = norm(get_safe_write_roots())
            got = norm(row.get("roots") or [])
            if got != want:
                mism += 1
                print(f"MISMATCH roots[{i}] {value!r}: got={got} want={want}", file=sys.stderr)
    finally:
        if saved is None:
            os.environ.pop("HERMES_WRITE_SAFE_ROOT", None)
        else:
            os.environ["HERMES_WRITE_SAFE_ROOT"] = saved

    print(f"ORACLE file_safety_roots: {len(values)} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
