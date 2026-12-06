#!/usr/bin/env python3
"""Oracle for tools/tool_output_limits.py, grading t_port_tools_tool_output_limits.c.

The harness used to print a CONSTANT: its format string was
    printf("{\\"func\\":\\"cli_tools_tool_output_limits_get_max_bytes\\",\\"ret\\":0}\\n", <fn>(), ...)
with no %-specifier, so the real return value was discarded and every case reported 0. That made the area unmeasurable
rather than merely unmeasured. With the format fixed and bake's include list completed (lib/libtooloutput was missing,
so the file would not even compile), the three getters emit their real values.

This compares them with the live module, under the same environment: these functions read configuration, so the oracle
must run where the harness ran (the ledger enforces that).
"""
import json
import sys

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from tools.tool_output_limits import (  # noqa: E402
    get_max_bytes,
    get_max_line_length,
    get_max_lines,
)

DISPATCH = {
    "cli_tools_tool_output_limits_get_max_bytes": get_max_bytes,
    "cli_tools_tool_output_limits_get_max_lines": get_max_lines,
    "cli_tools_tool_output_limits_get_max_line_length": get_max_line_length,
}


def main() -> int:
    total = mism = errs = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        rec = json.loads(line)
        fn = rec.get("func")
        orig = DISPATCH.get(fn)
        total += 1
        if orig is None:
            errs += 1
            print(f"UNGRADED unknown func {fn!r}")
            continue
        want = orig()
        got = rec.get("ret")
        if got != want:
            mism += 1
            print(f"MISMATCH {fn}: C={got!r} PY={want!r}")
    if errs:
        print(f"ORACLE tool_output_limits: UNGRADED {errs} of {total}")
    print(f"ORACLE tool_output_limits: {total} cases, {mism} mismatches")
    return 1 if (mism or errs or total == 0) else 0


if __name__ == "__main__":
    sys.exit(main())
