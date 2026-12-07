"""twin for agent/relay_runtime.py:release."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/relay_runtime.py"
    PY_FN = "release"
    C_FN = "release"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "release" in vars(_v):
                _f = vars(_v)["release"]
                if getattr(_f, "__code__", None) is not None and _f.__code__.co_firstlineno == 283:
                    owner_cls = _v
                    break
        import threading as _th
        calls = []
        obj = object.__new__(owner_cls)
        obj._runtime = types.SimpleNamespace(_end_operation=lambda: calls.append(1))
        obj._lock = _th.Lock()
        obj.release()
        return "ended" if calls and obj._runtime is None else "other"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
