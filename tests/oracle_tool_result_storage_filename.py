#!/usr/bin/env python3
"""Oracle for tools/tool_result_storage.py:_safe_result_filename, grading t_port_tool_result_storage_filename.c.

The harness was unbuildable until its #include was retargeted: it included "port_tools_tool_result_storage.c", which a
merge had renamed to tool_result_storage.c, so it died with "compilation terminated" and the area never measured.

_safe_result_filename is pure and deterministic -- sanitise the id, fall back to "tool_result", and disambiguate a
degenerate result with a hash suffix -- so every case is reproducible from argv.
"""
import json
import sys

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from tools.tool_result_storage import _safe_result_filename  # noqa: E402
import os

DISPATCH = {"safe_result_filename": _safe_result_filename}


def main() -> int:
    total = mism = errs = 0
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        rec = json.loads(line)
        fn = rec.get("fn")
        total += 1
        orig = DISPATCH.get(fn)
        if orig is None:
            errs += 1
            print(f"UNGRADED unknown fn {fn!r}")
            continue
        want = orig(rec.get("id"))
        got = rec.get("out")
        if got != want:
            mism += 1
            short = (rec.get("id") or "")[:40]
            print(f"MISMATCH {fn} id={short!r} C={str(got)[:60]!r} PY={str(want)[:60]!r}")
    if errs:
        print(f"ORACLE tool_result_storage_filename: UNGRADED {errs} of {total}")
    print(f"ORACLE tool_result_storage_filename: {total} cases, {mism} mismatches")
    return 1 if (mism or errs or total == 0) else 0


if __name__ == "__main__":
    sys.exit(main())
