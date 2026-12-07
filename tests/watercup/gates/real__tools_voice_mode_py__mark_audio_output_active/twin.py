"""twin for speech/voice/mode.py:mark_audio_output_active."""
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
    PY_FN = "mark_audio_output_active"
    C_FN = "mark_audio_output_active"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_audio_output_active_count", None)
        try:
            mod._audio_output_active_count = 2
            r = self._fn(True)
            r2 = self._fn(False)
            return "%s|%s" % ("returned" if r is None else "value", "returned" if r2 is None else "value")
        finally:
            if saved is not None:
                mod._audio_output_active_count = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
