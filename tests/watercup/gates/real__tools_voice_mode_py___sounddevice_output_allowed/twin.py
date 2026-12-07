"""twin for speech/voice/mode.py:_sounddevice_output_allowed."""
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
    PY_FN = "_sounddevice_output_allowed"
    C_FN = "_sounddevice_output_allowed"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        return str(self._fn())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
