"""twin for speech/wake_word/listener.py:_sensitivity."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "_sensitivity"
    C_FN = "_sensitivity"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn(fx.get("cfg") or {"sensitivity": 0.7}))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
