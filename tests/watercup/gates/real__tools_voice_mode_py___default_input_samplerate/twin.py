"""twin for speech/voice/mode.py:_default_input_samplerate."""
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
    PY_FN = "_default_input_samplerate"
    C_FN = "_default_input_samplerate"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        class _Sd:
            def query_devices(self, *a):
                raise RuntimeError("no device")
        return str(self._fn(_Sd()))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
