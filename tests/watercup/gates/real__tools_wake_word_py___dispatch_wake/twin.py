"""twin for speech/wake_word/listener.py:_dispatch_wake."""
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
    PY_FN = "_dispatch_wake"
    C_FN = "_dispatch_wake"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_dispatch_wake" in vars(_v):
                owner_cls = _v
                break
        if owner_cls is None:
            return "noclass"
        import threading as _th
        calls = []
        obj = object.__new__(owner_cls)
        obj.on_wake = lambda: calls.append(1)
        obj._callback_inflight = _th.Event()
        obj._callback_inflight.set()
        r = obj._dispatch_wake()
        return "called" if calls else "silent"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
