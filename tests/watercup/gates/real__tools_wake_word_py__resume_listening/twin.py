"""twin for speech/wake_word/listener.py:resume_listening."""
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
    PY_FN = "resume_listening"
    C_FN = "resume_listening"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_det = getattr(mod, "_detector", None)
        try:
            if hasattr(mod, "_detector"):
                mod._detector = None
            return str(self._fn(owner=object()))
        finally:
            if hasattr(mod, "_detector"):
                mod._detector = saved_det

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
