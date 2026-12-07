"""twin for speech/wake_word/listener.py:_describe_input_device."""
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
    PY_FN = "_describe_input_device"
    C_FN = "_describe_input_device"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        sd = types.SimpleNamespace(query_devices=lambda sel, kind: {"name": "Mic", "max_input_channels": 2})
        r = self._fn(fx.get("selector") or 1, sd=sd)
        return str(r.get("name")) if isinstance(r, dict) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
