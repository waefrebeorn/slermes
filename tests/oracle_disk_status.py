#!/usr/bin/env python3
"""Oracle: disk_status — the pressure classifier.

Grades src/gateway/disk_status.c:classify_disk_pressure against
gateway/disk_status.py:classify_disk_pressure, which the module imports straight from
gateway.memory_status._nonneg_int: an int (bools rejected, floats rejected, negatives rejected) or the sample
is "unknown" — "could not read it" must never read as "fine".

Coverage note: only `classify` ops are graded. `collect` samples statvfs in the reference (shutil.disk_usage),
so the harness's injected-bytes seam has no reference counterpart to compare against; the oracle says so on
every run rather than counting those lines as measured.

DELIBERATE BLIND SPOT: json_t stores every number as a double, so a fixture cannot express "100" vs "100.0".
The reference rejects a float; the port cannot see the difference. Float-typed samples are therefore not in the
fixture — the case is unmeasurable through JSON, not passing.
"""
from __future__ import annotations

import json
import os
import sys

Q = os.environ.get("SLERMES_QUARRY") or os.path.expanduser("~/hermes-agent")
sys.path.insert(0, Q)


def main() -> int:
    from gateway.disk_status import classify_disk_pressure

    fixture = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "disk_status.jsonl")
    with open(fixture, encoding="utf-8") as fh:
        raw = fh.read()
    # One op per line, or a single {"ops":[...]} document; the harness accepts both and so does the oracle.
    if raw.lstrip().startswith("{"):
        try:
            doc = json.loads(raw)
            ops = doc.get("ops") if isinstance(doc, dict) and "ops" in doc else [doc]
        except json.JSONDecodeError:
            ops = [json.loads(ln) for ln in raw.splitlines() if ln.strip()]
    else:
        ops = [json.loads(ln) for ln in raw.splitlines() if ln.strip()]

    got = []
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if line.startswith("{"):
            got.append(json.loads(line))

    graded = mism = 0
    for idx, op in enumerate(ops):
        if op.get("kind") != "classify":
            continue
        want = classify_disk_pressure(op.get("free"), op.get("total"))
        graded += 1
        if idx >= len(got):
            mism += 1
            print(f"MISMATCH op {idx}: harness emitted no line", file=sys.stderr)
            continue
        out = got[idx].get("out")
        if out != want:
            mism += 1
            print(f"MISMATCH op {idx} free={op.get('free')!r} total={op.get('total')!r}: "
                  f"got={out!r} want={want!r}", file=sys.stderr)

    print("NOTE disk_status: coverage=classify only (collect samples statvfs; no reference counterpart)",
          file=sys.stderr)
    print(f"ORACLE disk_status: {graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
