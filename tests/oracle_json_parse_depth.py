#!/usr/bin/env python3
"""Oracle for the libjson depth gate.

The reference is CPython's own json scanner, so this area needs no quarry module: `json.loads` IS the behaviour the port
must match. Read the harness's claim for each case and say whether CPython agrees.

Deliberately NOT compared: the window between the port's cap and CPython's recursion limit (5,121 .. 19,999). CPython
parses those and libjson refuses by design -- 10,000 levels crash the recursive descent, so accepting everything CPython
accepts lazily would trade a clean refusal for a stack overflow. That window is a documented divergence, not a bug, and
those depths are left out of the fixture rather than asserted either way.

CPython's limit is not a constant to hardcode: 20,000 raised RecursionError on this box, 5,000 parsed. The oracle asks
CPython for the answer instead of predicting it.
"""

import json
import sys

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")


def parse_depth(d: int):
    s = "[" * d + "]" * d
    try:
        json.loads(s)
        return True
    except RecursionError:
        return False
    except ValueError:
        return False


def main() -> int:
    cases = 0
    bad = 0
    for line in sys.stdin:
        line = line.strip()
        if not line.startswith("{"):
            continue
        try:
            rec = json.loads(line)
        except ValueError:
            continue
        cases += 1
        depth = (rec.get("in") or {}).get("depth", 0)
        got = (rec.get("out") or {}).get("parsed")
        want = parse_depth(int(depth))
        if got != want:
            bad += 1
            print(f"MISMATCH parse_depth depth={depth}: harness={got} py={want}")
    print(f"ORACLE json_parse_depth: {cases} cases, {bad} mismatches")
    return 0


if __name__ == "__main__":
    sys.exit(main())
