"""twin for agent/relay_runtime.py:current_turn."""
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
    PY_FN = "current_turn"
    C_FN = "current_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        fake = types.SimpleNamespace(marker="fake")
        token = mod._CURRENT_TURN.set(fake)
        try:
            r = self._fn()
            return "fake" if r is fake else "other"
        finally:
            mod._CURRENT_TURN.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
