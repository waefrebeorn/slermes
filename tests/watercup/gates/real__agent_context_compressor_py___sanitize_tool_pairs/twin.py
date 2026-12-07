"""twin for agent/context_compressor.py:_sanitize_tool_pairs."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/context_compressor.py"
    PY_FN = "_sanitize_tool_pairs"
    C_FN = "gw_restart_pending_core"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        class _Sub(mod.ContextCompressor):
            pass
        R = object.__new__(_Sub)
        R.quiet_mode = True
        msgs = [dict(m) for m in (fx.get("messages") or [])]
        orphan_ids = set(fx.get("orphan_result_ids") or [])
        orphan_msgs = [m for m in msgs if m.get("role") == "tool" and m.get("tool_call_id") in orphan_ids]
        stub = types.ModuleType("agent.agent_runtime_helpers")
        stub._classify_tool_call_orphans = lambda messages: (None, set(), list(orphan_msgs), [])
        saved = sys.modules.get("agent.agent_runtime_helpers")
        try:
            sys.modules["agent.agent_runtime_helpers"] = stub
            r = R._sanitize_tool_pairs(list(msgs))
            return "|".join(str(m.get("role")) for m in r)
        finally:
            if saved is None:
                sys.modules.pop("agent.agent_runtime_helpers", None)
            else:
                sys.modules["agent.agent_runtime_helpers"] = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
