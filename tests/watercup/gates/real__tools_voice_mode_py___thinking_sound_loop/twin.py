"""twin for speech/voice/mode.py:_thinking_sound_loop."""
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
    PY_FN = "_thinking_sound_loop"
    C_FN = "_thinking_sound_loop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        import threading
        mod = self._mod
        saved = getattr(mod, "_sounddevice_output_allowed", None)
        try:
            if saved is not None:
                mod._sounddevice_output_allowed = lambda: False
            r = self._fn(threading.Event(), lambda: True)
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod._sounddevice_output_allowed = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
