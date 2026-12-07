"""twin for agent/agent_runtime_helpers.py:apply_pending_steer_to_tool_results."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/agent_runtime_helpers.py"
    PY_FN = "apply_pending_steer_to_tool_results"
    C_FN = "apply_pending_steer_to_tool_results"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_drain_pending_steer=lambda: [])
        msgs = list(fx.get("messages") or [{"role": "tool", "content": "r"}])
        r = self._fn(agent, msgs, 1)
        return "len:%d" % len(msgs)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
