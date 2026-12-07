"""twin for agent/relay_runtime.py:active_turn."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "active_turn"
    C_FN = "active_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fake_turn = types.SimpleNamespace(relay_enabled=False, closed=False, lease=types.SimpleNamespace(profile_key="k", session_id="s", released=False, host=None, session=None))
        token = mod._CURRENT_TURN.set(fake_turn)
        try:
            r = self._fn(fx.get("session_id"))
            return "None" if r is None else "turn"
        finally:
            mod._CURRENT_TURN.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
