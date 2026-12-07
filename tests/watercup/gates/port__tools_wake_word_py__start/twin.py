"""twin for speech/wake_word/listener.py:start."""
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
    PY_FN = "start"
    C_FN = "start"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["WakeWordDetector"]
        import threading as _th
        obj = object.__new__(cls)
        obj._lock = _th.RLock()
        obj._thread = types.SimpleNamespace(is_alive=lambda: True)
        obj._stop = _th.Event()
        r = obj.start()
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
