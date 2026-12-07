"""twin for speech/voice/mode.py:_voice_capture_install_hint."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "_voice_capture_install_hint"
    C_FN = "_voice_capture_install_hint"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_is_termux_environment", None)
        try:
            if saved is not None:
                mod._is_termux_environment = lambda: False
            return str(self._fn(RuntimeError("boom")))
        finally:
            if saved is not None:
                mod._is_termux_environment = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
