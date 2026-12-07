"""twin for agent/conversation_loop.py:_stored_prompt_matches_runtime."""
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
    PY_FN = "_stored_prompt_matches_runtime"
    C_FN = "_stored_prompt_matches_runtime"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        agent = types.SimpleNamespace(model=fx.get("model") or "m1", provider=fx.get("provider") or "p1")
        return str(self._fn(agent, fx.get("prompt") or "Model: m1\nProvider: p1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
