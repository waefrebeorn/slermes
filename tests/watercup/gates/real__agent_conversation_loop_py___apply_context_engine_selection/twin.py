"""twin for agent/conversation_loop.py:_apply_context_engine_selection."""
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
    PY_FN = "_apply_context_engine_selection"
    C_FN = "_apply_context_engine_selection"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace()
        msgs = fx.get("messages") or [{"role": "user", "content": "hi"}]
        r = self._fn(agent, msgs, [], None, logger=None)
        return "same" if r is msgs else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
