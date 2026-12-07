"""twin for agent/conversation_loop.py:_notify_context_engine_turn_complete."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/conversation_loop.py"
    PY_FN = "_notify_context_engine_turn_complete"
    C_FN = "_notify_context_engine_turn_complete"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        r = self._fn(agent, fx.get("messages") or [], logger=types.SimpleNamespace())
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
