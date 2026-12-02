#!/usr/bin/env python3
"""Oracle: cron_monitor — hash, unified diff and the has-monitor predicate.

Grades src/cron/monitor.c against cron/monitor.py's own functions:
  hash_monitor_output  (sha256 of the exact UTF-8 bytes, errors="replace")
  build_monitor_diff   (difflib.unified_diff with lineterm="", capped at 4000 chars + truncation notice)
  job_has_monitor      (monitor_script or monitor_url, whitespace does not count)

Stdin: the harness's {"in": <case>, "out": <c result>} lines, in fixture order.
"""
from __future__ import annotations

import json
import os
import sys

Q = os.environ.get("SLERMES_QUARRY") or os.path.expanduser("~/hermes-agent")
sys.path.insert(0, Q)


def main() -> int:
    from cron.monitor import build_monitor_diff, hash_monitor_output, job_has_monitor

    fixture = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fixtures", "cron_monitor.jsonl")
    with open(fixture, encoding="utf-8") as fh:
        cases = [json.loads(ln) for ln in fh if ln.strip()]

    got = []
    for line in sys.stdin.buffer.read().decode("utf-8", "replace").splitlines():
        line = line.strip()
        if line.startswith("{"):
            got.append(json.loads(line))

    graded = mism = 0
    for idx, case in enumerate(cases):
        fn = case.get("fn")
        if fn == "hash":
            want = hash_monitor_output(case.get("in", ""))
        elif fn == "diff":
            want = build_monitor_diff(case.get("old", ""), case.get("new", ""))
        elif fn == "has":
            want = job_has_monitor({"monitor_script": case.get("script", ""),
                                    "monitor_url": case.get("url", "")})
        else:
            continue
        if idx >= len(got):
            mism += 1
            graded += 1
            print(f"MISMATCH case {idx} {fn}: harness emitted no line", file=sys.stderr)
            continue
        rec = got[idx]
        # The harness echoes the case it answered; a shifted answer is a mismatch even if the values agree.
        if fn == "hash" and rec.get("in") != case.get("in", ""):
            mism += 1
            graded += 1
            print(f"MISMATCH case {idx}: harness answered {rec.get('in')!r}, asked {case.get('in')!r}",
                  file=sys.stderr)
            continue
        out = rec.get("out")
        graded += 1
        if fn == "has":
            # The harness prints JSON true/false as a STRING ("true"/"false"); bool("false") is True, which
            # graded three correct answers as mismatches until it was parsed.
            if isinstance(out, str):
                out = out.strip().lower() == "true"
            out = bool(out)
            want = bool(want)
        if out != want:
            mism += 1
            print(f"MISMATCH case {idx} {fn} {case!r}", file=sys.stderr)
            print(f"  got ={out!r}", file=sys.stderr)
            print(f"  want={want!r}", file=sys.stderr)

    print(f"ORACLE cron_monitor: {graded} cases, {mism} mismatches")
    return 1 if mism else 0


if __name__ == "__main__":
    sys.exit(main())
