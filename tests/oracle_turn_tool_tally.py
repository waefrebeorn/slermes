#!/usr/bin/env python3
"""Differential oracle for agent/turn_tool_tally.py.

The module keeps its state on the agent object, so the harness and the oracle both mutate an agent seeded from the
fixture and then report the tally AFTER the call. `tracked_step` runs the REAL decorator (`track_attempt`) around a
stub `run` that returns the scripted state, so the wrapper's ordering is what is compared, not a re-implementation.
"""
import importlib.util
import json
import sys
import os

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
SRC = QUARRY + "/agent/turn_tool_tally.py"

spec = importlib.util.spec_from_file_location("ttt_live", SRC)
live = importlib.util.module_from_spec(spec)
sys.modules["ttt_live"] = live
spec.loader.exec_module(live)


class Agent:
    """getattr/setattr host seeded from the fixture's agent object."""

    def __init__(self, data):
        for k, v in (data or {}).items():
            setattr(self, k, v)


class State:
    def __init__(self, blocked, result):
        self.blocked = bool(blocked)
        self.result = result


def tally_of(agent):
    return getattr(agent, "_turn_tool_tally", None)


def compute(r):
    func = r.get("func")
    inp = r.get("in") or {}
    agent = Agent(inp.get("agent"))
    if func == "reset":
        live.reset(agent)
        return {"tally": tally_of(agent)}
    if func == "count_attempt":
        return {"tally": live.count_attempt(agent)}
    if func == "export":
        result = inp.get("result")
        live.export(agent, result)
        return {"result": result, "tally": tally_of(agent)}
    if func == "guard_refused":
        return {"guard": bool(live._guard_refused(inp.get("name"), inp.get("result")))}
    if func == "tracked_step":
        state = State((inp.get("state") or {}).get("blocked"), (inp.get("state") or {}).get("result"))

        def run(agent, **kwargs):
            return state

        tracked = live.track_attempt(run)
        tracked(agent, function_name=inp.get("function_name"))
        return {"tally": tally_of(agent), "blocked": state.blocked}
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
        print(f"MISMATCH turn_tool_tally {r.get('func')} case={r.get('case')} py={py!r} c={got!r}", file=sys.stderr)
print(f"ORACLE turn_tool_tally: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
