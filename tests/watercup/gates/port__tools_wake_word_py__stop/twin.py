"""twin for speech/wake_word/listener.py:stop."""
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
    PY_FN = "stop"
    C_FN = "stop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["WakeWordDetector"]
        import threading as _th
        calls = []
        obj = object.__new__(cls)
        obj._lock = _th.RLock()
        obj._stop = _th.Event()
        obj._thread = None
        obj.engine = types.SimpleNamespace(close=lambda: calls.append(1))
        r = obj.stop()
        return "closed" if calls else "silent"


    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
