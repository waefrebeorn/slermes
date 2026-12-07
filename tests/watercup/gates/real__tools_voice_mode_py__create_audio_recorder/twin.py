"""twin for speech/voice/mode.py:create_audio_recorder."""
import json
import os
import sys
import tempfile
import threading
import time
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/voice/mode.py"
    PY_FN = "create_audio_recorder"
    C_FN = "create_audio_recorder"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_termux_voice_capture_available", None)
        try:
            if saved is not None:
                mod._termux_voice_capture_available = lambda: False
            r = self._fn()
            return "value:%s" % type(r).__name__
        finally:
            if saved is not None:
                mod._termux_voice_capture_available = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
