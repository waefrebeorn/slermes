#!/usr/bin/env python3
"""Differential oracle for cron/scheduler_turn_verdict.py.

The module is pure (logging + typing only), so the live file is exec'd directly and both predicates are called on the
same inputs the C harness saw. A reference raise is captured as {"__raise__": Type, "message": str} so the port must
reproduce the exception kind, not merely "none".
"""
import importlib.util
import json
import sys
import os

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
SRC = QUARRY + "/cron/scheduler_turn_verdict.py"

spec = importlib.util.spec_from_file_location("stv_live", SRC)
live = importlib.util.module_from_spec(spec)
sys.modules["stv_live"] = live
spec.loader.exec_module(live)


def compute(r):
    func = r.get("func")
    inp = r.get("in") or {}
    if func == "marker_error":
        return live._cron_failure_marker_error(inp.get("text"))
    if func == "refused_turn_error":
        return live.refused_turn_error(inp.get("result") or {}, inp.get("final_response") or "")
    raise SystemExit("unknown func: %r" % (func,))


cases = mism = 0
for line in sys.stdin:
    line = line.strip()
    if not line:
        continue
    try:
        r = json.loads(line)
    except Exception:
        continue
    if r.get("func") is None:
        continue
    cases += 1
    try:
        py = compute(r)
    except Exception as exc:
        py = {"__raise__": type(exc).__name__, "message": str(exc)}
    got = r.get("out")
    if py != got:
        mism += 1
        print(f"MISMATCH scheduler_turn_verdict {r.get('func')} case={r.get('case')} py={py!r} c={got!r}",
              file=sys.stderr)
print(f"ORACLE scheduler_turn_verdict: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
