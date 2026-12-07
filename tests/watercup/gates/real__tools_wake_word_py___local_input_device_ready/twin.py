"""twin for speech/wake_word/listener.py:_local_input_device_ready."""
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
    PY_FN = "_local_input_device_ready"
    C_FN = "_local_input_device_ready"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_ia = getattr(mod, "_import_audio", None)
        def _boom():
            raise ImportError("no sd")
        try:
            if saved_ia is not None:
                mod._import_audio = _boom
            return str(self._fn())
        finally:
            if saved_ia is not None:
                mod._import_audio = saved_ia

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
