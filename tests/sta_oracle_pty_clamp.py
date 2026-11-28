"""
sta_oracle_pty_clamp.py — oracle for pty bridge clamps.
Mirrors the Python int() coercion: non-int -> _MIN_DIMENSION(1), else clamp.
"""
import os
import sys, json, os
sys.path.insert(0, os.path.expanduser("~/hermes-agent-dev"))

lines = [l for l in sys.stdin if l.strip().startswith("{")]
mism = 0
n = 0
for ln in lines:
    rec = json.loads(ln)
    fn, value, maximum, got = rec["fn"], rec["value"], rec["maximum"], rec["out"]
    # Replicate int(value) with TypeError/ValueError/OverflowError -> 1, then clamp.
    try:
        v = int(value)
    except (TypeError, ValueError, OverflowError):
        v = 1
    # LIVE Python is max(_MIN_DIMENSION, min(n, maximum)) -- the floor applies to the RESULT of the
    # upper clamp. Writing this as the two sequential ifs below (floor first, then cap) reproduces the
    # C port's old bug instead of Python's behaviour: with maximum < 1 it answers `maximum` where
    # Python answers 1. An oracle that mirrors the C is not an oracle, it is a second copy of the bug.
    v = max(1, min(v, maximum))
    if got != v:
        mism += 1
        print(f"MISMATCH fn={fn} value={value} max={maximum} got={got} exp={v}")
    n += 1
print(f"PTY_CLAMP oracle: {n} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
