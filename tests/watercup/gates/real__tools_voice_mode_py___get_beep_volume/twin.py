"""twin for speech/voice/mode.py:_get_beep_volume."""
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
    PY_FN = "_get_beep_volume"
    C_FN = "_get_beep_volume"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_voice_config", None)
        try:
            if saved is not None:
                mod._voice_config = lambda: {}
            return str(self._fn())
        finally:
            if saved is not None:
                mod._voice_config = saved


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
