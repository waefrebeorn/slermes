"""twin for speech/voice/mode.py:stop_playback."""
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
    PY_FN = "stop_playback"
    C_FN = "stop_playback"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_active = getattr(mod, "_active_playback", None)
        saved_import = getattr(mod, "_import_audio", None)
        try:
            mod._active_playback = None
            if saved_import is not None:
                mod._import_audio = lambda: (types.SimpleNamespace(stop=lambda: None), None)
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved_active is not None:
                mod._active_playback = saved_active
            if saved_import is not None:
                mod._import_audio = saved_import

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
