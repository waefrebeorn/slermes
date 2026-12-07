"""twin for agent/agent_runtime_helpers.py:note_turn_persisted."""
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
    PY_FN = "note_turn_persisted"
    C_FN = "note_turn_persisted"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(_inflight_turn_id="t1", _persist_disabled=True)
        self._fn(agent)
        return str(agent._inflight_turn_id)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
