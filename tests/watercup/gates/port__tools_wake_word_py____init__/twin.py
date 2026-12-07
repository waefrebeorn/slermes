"""twin for speech/wake_word/listener.py:__init__."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "speech/wake_word/listener.py"
    PY_FN = "__init__"
    C_FN = "__init__"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["WakeWordDetector"]
        has_lifecycle = all(hasattr(cls, n) for n in ("start", "stop", "resume"))
        return "%s|%s" % (cls.__name__, has_lifecycle)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
