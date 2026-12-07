"""twin for agent/agent_runtime_helpers.py:extract_reasoning."""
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
    PY_FN = "extract_reasoning"
    C_FN = "extract_reasoning"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        msg = types.SimpleNamespace(reasoning=fx.get("reasoning") or "think1", reasoning_content=None, content="ans")
        return str(self._fn(agent, msg))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
