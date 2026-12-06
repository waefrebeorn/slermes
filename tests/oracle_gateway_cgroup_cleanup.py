#!/usr/bin/env python3
"""Oracle for gateway_cgroup_cleanup: retargeted harness, compared field by field against the live module."""

import json
import sys
import os

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")
sys.path.insert(0, os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent"))


def grade_fuzzy() -> int:
    from tools.fuzzy_match import _map_normalized_positions

    total = mism = 0
    for line in sys.stdin:
        if not line.strip():
            continue
        rec = json.loads(line)
        total += 1
        want = _map_normalized_positions(rec.get("original"), rec.get("normalized"),
                                         [tuple(s) for s in (rec.get("matches") or [])])
        want = [[a, b] for a, b in want]
        if rec.get("out") != want:
            mism += 1
            print(f"MISMATCH {rec.get('original')!r}: C={rec.get('out')} PY={want}")
    print(f"ORACLE fuzzy_match: {total} cases, {mism} mismatches")
    return 1 if (mism or total == 0) else 0


def grade_cgroup() -> int:
    # The port takes the /proc/self/cgroup TEXT as an argument -- a faithful seam. The live function reads the file
    # itself, so inject the same text through Path.read_text: without that, `_own_cgroup_path()` takes 0 arguments and
    # every case is ungraded, which is not the same thing as a divergence.
    import pathlib
    from unittest.mock import patch

    from gateway.cgroup_cleanup import _own_cgroup_path

    total = mism = errs = 0
    for line in sys.stdin:
        if not line.strip():
            continue
        rec = json.loads(line)
        total += 1
        try:
            with patch.object(pathlib.Path, "read_text", return_value=rec.get("in") or ""):
                want = _own_cgroup_path()
        except Exception as exc:
            errs += 1
            print(f"UNGRADED {rec.get('in')!r}: {type(exc).__name__}: {exc}")
            continue
        if rec.get("out") != want:
            mism += 1
            print(f"MISMATCH {rec.get('in')!r}: C={rec.get('out')!r} PY={want!r}")
    print(f"ORACLE gateway_cgroup_cleanup: {total} cases, {mism} mismatches, {errs} ungraded")
    return 1 if (mism or errs or total == 0) else 0


if __name__ == "__main__":
    sys.exit(grade_cgroup())
