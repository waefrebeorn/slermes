"""twin for speech/voice/mode.py:full_duplex_listen."""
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
    PY_FN = "full_duplex_listen"
    C_FN = "full_duplex_listen"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_audio_available", None)
        try:
            if saved is not None:
                mod._audio_available = lambda: False
            try:
                r = self._fn(fx.get("transcribe") or (lambda w, np: None), lambda t, c: None)
                return "returned" if r is None else "value"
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
