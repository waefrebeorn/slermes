"""twin for speech/wake_word/listener.py:_halt_thread."""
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
    PY_FN = "_halt_thread"
    C_FN = "_halt_thread"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_halt_thread" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._lock = _th.RLock()
        obj._stop = _th.Event()
        obj._thread = None
        r = obj._halt_thread()
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
