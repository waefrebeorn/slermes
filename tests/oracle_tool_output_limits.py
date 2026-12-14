#!/usr/bin/env python3
"""Oracle for the `tool_output_limits` area: tools/results.py vs the C port.

tools/tool_output_limits.py is a shim that forwards to tools.results, so the reference is imported from
tools.results. Two things are graded:

  coerce -> _coerce_positive_int(value, default)   int(value), then `default` when the result is below 1
  limits -> get_max_bytes() / get_max_lines() / get_max_line_length()

The limits are read with HERMES_HOME pointed at an empty directory: the point of the case is the DEFAULTS the
port reports when no config asks for anything else, and a machine-wide config would otherwise leak in and
make the comparison meaningless.
"""
import json
import os
import shutil
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))


def main() -> int:
    home = Path(tempfile.mkdtemp(prefix="tol_home_"))
    os.environ["HERMES_HOME"] = str(home)
    try:
        import tools.results as R

        rows = []
        for line in sys.stdin.read().split(chr(10)):
            line = line.strip()
            if not line:
                continue
            try:
                rows.append(json.loads(line))
            except json.JSONDecodeError as exc:
                print(f"MISMATCH tool_output_limits: unparseable line {line!r} ({exc})", file=sys.stderr)
                return 1

        mism = 0
        graded = 0
        limits_checked = False
        for row in rows:
            op = row.get("op")
            graded += 1
            if op == "coerce":
                value, default = int(row.get("in", 0)), int(row.get("default", 0))
                want = R._coerce_positive_int(value, default)
                got = int(row.get("out", 0))
                if got != want:
                    mism += 1
                    print(f"MISMATCH coerce value={value} default={default}: got={got} want={want}",
                          file=sys.stderr)
            elif op == "limits":
                if limits_checked:
                    # a second `limits` row: the reference caches per home, so the answer must be identical
                    pass
                R._reset_tool_output_limits_cache()
                want = {"max_bytes": R.get_max_bytes(), "max_lines": R.get_max_lines(),
                        "max_line_length": R.get_max_line_length()}
                got = {k: row.get(k) for k in want}
                if got != want:
                    mism += 1
                    print(f"MISMATCH limits: got={got!r} want={want!r} (HERMES_HOME={home})", file=sys.stderr)
                if want["max_bytes"] != R.DEFAULT_MAX_BYTES or want["max_lines"] != R.DEFAULT_MAX_LINES:
                    mism += 1
                    print(f"MISMATCH limits: reference did not fall back to its defaults; "
                          f"got={want!r} defaults=({R.DEFAULT_MAX_BYTES}, {R.DEFAULT_MAX_LINES}, "
                          f"{R.DEFAULT_MAX_LINE_LENGTH})", file=sys.stderr)
                limits_checked = True
            else:
                mism += 1
                print(f"MISMATCH tool_output_limits: unknown op {op!r}", file=sys.stderr)

        print(f"ORACLE tool_output_limits: {graded} cases, {mism} mismatches")
        return 1 if mism else 0
    finally:
        shutil.rmtree(home, ignore_errors=True)


if __name__ == "__main__":
    sys.exit(main())
