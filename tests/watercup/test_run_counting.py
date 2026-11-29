#!/usr/bin/env python3
"""Every selected gate must land in exactly one bucket of the shard summary.

This exists because it did not: the verdict dict was initialised with a HYPHENATED "NON-DISCRIMINATING" while the
branches incremented the UNDERSCORE key. Gates whose first branch used .get() created the underscore key, so later
plain non-discriminating gates incremented it happily, the hyphen key stayed at 0, and the printed total read the
underscore one. Net effect on a real shard: 28 gates correctly classified in the log, 10 in the total, and nothing
in the output said so.

Run: python tests/watercup/test_run_counting.py
"""
import contextlib
import importlib.util
import io
import os
import sys
import types

HERE = os.path.dirname(os.path.abspath(__file__))
WC = os.path.join(HERE, "wc_run.py")

OUTS = {
    "green": "  -> all 3 cups MATCH LIVE Python\n",
    "nondisc": "  NON-DISCRIMINATING: every input produced one cup\n",
    "excluded": "  ERROR (untraceable): a/b.py:c \u2014 excluded from tracing (reason)\n",
    "mismatch": "  -> 1 cup MISMATCH\n",
    "build": "BUILD FAIL: nope\n",
    "nothing": "something with no status at all\n",
    "timeout": "  TIMEOUT after 5s (gate blocked)\n",
}


class _R:
    def __init__(self, out):
        self.stdout, self.stderr, self.returncode = out, "", 0


def _load():
    sys.path.insert(0, HERE)
    spec = importlib.util.spec_from_file_location("wc_counting", WC)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def _run(names):
    wc = _load()
    fake = types.ModuleType("subprocess")
    fake.run = lambda cmd, **k: _R(OUTS[cmd[2]])
    fake.TimeoutExpired = Exception
    saved = sys.modules["subprocess"]
    sys.modules["subprocess"] = fake
    buf = io.StringIO()
    try:
        with contextlib.redirect_stdout(buf):
            wc._run_each_isolated(list(names), types.SimpleNamespace(timeout=5))
    finally:
        sys.modules["subprocess"] = saved
    return buf.getvalue()


def main() -> int:
    cases = [
        ["green", "nondisc", "mismatch", "build", "nothing"],
        ["nondisc", "nondisc", "nondisc"],
        ["excluded", "nondisc", "green"],
        ["green"], ["nothing"],
    ]
    bad = 0
    for names in cases:
        out = _run(names)
        summary = [l for l in out.splitlines() if "gate(s):" in l]
        if not summary:
            print("NO SUMMARY for", names); bad += 1; continue
        s = summary[-1]
        # "N gate(s): G green, M mismatch, D non-discriminating, B build fail, C crash/timeout, O NO VERDICT"
        parts = s.replace(",", " ").split()
        total = int(parts[0])
        nums = [int(p) for p in parts if p.isdigit()][1:]
        if sum(nums) != total:
            print(f"  ACCOUNTING: {s}  -> buckets sum to {sum(nums)}, selected {total}"); bad += 1
        if "ACCOUNTING MISMATCH" in out:
            print("  reported its own accounting mismatch:", s); bad += 1
        # specifically: two non-discriminating gates plus an exclusion must total three
        if names.count("nondisc") == 3 and " 3 non-discriminating" not in s:
            print("  hyphen/underscore regression:", s); bad += 1
    print("RUN COUNTING:", "OK" if not bad else f"{bad} FAILURE(S)")
    return 0 if not bad else 1


if __name__ == "__main__":
    raise SystemExit(main())
