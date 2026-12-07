"""twin for agent/relay_runtime.py:shutdown_all."""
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
    PY_FN = "shutdown_all"
    C_FN = "shutdown_all"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "shutdown_all" in vars(_v):
                _f = vars(_v)["shutdown_all"]
                if getattr(_f, "__code__", None) is not None:
                    owner_cls = _v
                    break
        import threading as _th
        calls = []
        obj = object.__new__(owner_cls)
        obj._hosts = {"k1": types.SimpleNamespace(shutdown=lambda: calls.append(1))}
        obj._lock = _th.Lock()
        obj.shutdown_all()
        return "%d|%d" % (len(calls), len(obj._hosts))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
