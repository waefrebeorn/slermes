"""twin for speech/voice/mode.py:listen_for_speech."""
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
    PY_FN = "listen_for_speech"
    C_FN = "listen_for_speech"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_audio_available", None)
        try:
            if saved is not None:
                mod._audio_available = lambda: False
            try:
                r = self._fn(fx.get("transcribe") or (lambda w, np: None))
                return "None" if r is None else "value:%s" % type(r).__name__
            except Exception as exc:
                return "exc:%s" % type(exc).__name__
        finally:
            if saved is not None:
                mod._audio_available = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
