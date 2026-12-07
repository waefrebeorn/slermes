"""twin for speech/voice/mode.py:_vad_log."""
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
    PY_FN = "_vad_log"
    C_FN = "_vad_log"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        os.environ.pop("HERMES_VOICE_DEBUG", None)
        r = self._fn(fx.get("msg") or "hello")
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
