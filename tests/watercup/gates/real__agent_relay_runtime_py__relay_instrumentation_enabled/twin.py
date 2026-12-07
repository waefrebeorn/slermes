"""twin for agent/relay_runtime.py:relay_instrumentation_enabled."""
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
    PY_FN = "relay_instrumentation_enabled"
    C_FN = "relay_instrumentation_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        token = mod._CURRENT_TURN.set(None)
        try:
            return str(self._fn())
        finally:
            mod._CURRENT_TURN.reset(token)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
