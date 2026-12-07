"""twin for speech/voice/mode.py:start_thinking_sound."""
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
    PY_FN = "start_thinking_sound"
    C_FN = "start_thinking_sound"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "thinking_sound_enabled", None)
        try:
            if saved is not None:
                mod.thinking_sound_enabled = lambda: False
            return str(self._fn())
        finally:
            if saved is not None:
                mod.thinking_sound_enabled = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
