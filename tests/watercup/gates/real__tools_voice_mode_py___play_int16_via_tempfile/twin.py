"""twin for speech/voice/mode.py:_play_int16_via_tempfile."""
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
    PY_FN = "_play_int16_via_tempfile"
    C_FN = "_play_int16_via_tempfile"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        audio = types.SimpleNamespace(tobytes=lambda: (_ for _ in ()).throw(RuntimeError("boom")))
        r = self._fn(audio, 16000)
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
