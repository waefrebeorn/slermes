#!/usr/bin/env python3
"""Oracle for agent/model_metadata.py:is_output_cap_error, grading t_port_model_metadata_output_cap.c.

The harness was unbuildable until bake's include list was completed (it inclusion-compiles model_metadata.c, which needs
a header from a lib directory the list did not have), and it emits real values -- `out` is 1/0, not a hardcoded constant.

Compared as ints: CPython returns a bool, the port returns 1/0, and `bool(1) == True` would let a port returning 2 pass.
"""
import json
import sys

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))

from agent.model_metadata import is_output_cap_error  # noqa: E402
import os

DISPATCH = {"is_output_cap_error": is_output_cap_error}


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
        want = int(bool(orig(rec.get("msg") or "")))
        got = rec.get("out")
        if got != want:
            mism += 1
            print(f"MISMATCH {fn} msg={rec.get('msg')!r} C={got!r} PY={want!r}")
    if errs:
        print(f"ORACLE model_metadata_output_cap: UNGRADED {errs} of {total}")
    print(f"ORACLE model_metadata_output_cap: {total} cases, {mism} mismatches")
    return 1 if (mism or errs or total == 0) else 0


if __name__ == "__main__":
    sys.exit(main())
