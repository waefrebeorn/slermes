#!/usr/bin/env python3
"""Differential oracle for agent/context_compressor_handoff_drive.py.

`agent.context_compressor` is stubbed with a ContextCompressor whose classmethods delegate to the REAL
`session_rules/turns.py` implementation (the module imports cleanly on its own), so the reference runs its own
classifier. `_is_real_user_turn` is one of those classmethods, which is why the harness takes it as a seam.
"""
import importlib.util
import json
import sys
import types

sys.stdin.reconfigure(encoding="utf-8", errors="replace")
sys.stdout.reconfigure(encoding="utf-8", errors="replace")

QUARRY = os.environ.get("SLERMES_QUARRY", "C:/Users/eman5/hermes-agent")
SRC = QUARRY + "/agent/context_compressor_handoff_drive.py"
sys.path.insert(0, QUARRY)

import session_rules.turns as turns  # noqa: E402  (the real classifier home)
import os


class ContextCompressor:
    @classmethod
    def _strip_context_summary_handoff_message(cls, message):
        return turns._strip_context_summary_handoff_message(message)

    @classmethod
    def classify_summary_content(cls, content, paraphrased=False):
        return turns.classify_summary_content(content, paraphrased)

    @classmethod
    def _is_real_user_turn(cls, message):
        return turns._is_real_user_turn(message)


cc = types.ModuleType("agent.context_compressor")
cc.ContextCompressor = ContextCompressor
cc.is_compaction_summary_message = turns.is_compaction_summary_message
agent_pkg = sys.modules.get("agent") or types.ModuleType("agent")
agent_pkg.__path__ = []
sys.modules["agent"] = agent_pkg
sys.modules["agent.context_compressor"] = cc
agent_pkg.context_compressor = cc

spec = importlib.util.spec_from_file_location("chd_live", SRC)
live = importlib.util.module_from_spec(spec)
sys.modules["chd_live"] = live
spec.loader.exec_module(live)


def compute(r):
    func = r.get("func")
    inp = r.get("in") or {}
    if func == "classify":
        return live.ContextCompressor.classify_summary_content(inp.get("content"))
    if func == "paraphrased_head":
        return turns._is_paraphrased_handoff_head(inp.get("text") or "")
    if func == "is_summary_message":
        return bool(turns.is_compaction_summary_message(inp.get("message")))
    if func == "carries_live_user_content":
        return bool(live._handoff_carries_live_user_content(inp.get("message")))
    if func == "stripped":
        return turns._strip_context_summary_handoff_message(inp.get("message"))
    if func == "would_drive":
        return bool(live.reference_handoff_would_drive_next_model_call(inp.get("messages") or []))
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
        print(f"MISMATCH context_compressor_handoff_drive {r.get('func')} case={r.get('case')} py={py!r} c={got!r}",
              file=sys.stderr)
print(f"ORACLE context_compressor_handoff_drive: {cases} cases, {mism} mismatches")
sys.exit(1 if mism else 0)
