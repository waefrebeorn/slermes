"""twin for agent/agent_runtime_helpers.py:note_turn_start."""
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
    PY_FN = "note_turn_start"
    C_FN = "note_turn_start"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        r = self._fn(agent, fx.get("turn_id") or "t1")
        return "%s|%s" % (r, agent._inflight_turn_id)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
