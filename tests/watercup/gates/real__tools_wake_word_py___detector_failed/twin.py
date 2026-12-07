"""twin for speech/wake_word/listener.py:_detector_failed."""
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
    PY_FN = "_detector_failed"
    C_FN = "_detector_failed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_det = getattr(mod, "_detector", None)
        try:
            if hasattr(mod, "_detector"):
                mod._detector = object()
            r = self._fn(types.SimpleNamespace(engine=types.SimpleNamespace(close=lambda: None)))
            return "returned" if r is None else "value"
        finally:
            if hasattr(mod, "_detector"):
                mod._detector = saved_det

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
