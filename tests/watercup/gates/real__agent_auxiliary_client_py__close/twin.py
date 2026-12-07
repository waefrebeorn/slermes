"""twin for agent/auxiliary_client.py:close."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/auxiliary_client.py"
    PY_FN = "close"
    C_FN = "close"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "close" in vars(_v):
                _f = vars(_v)["close"]
                if getattr(_f, "__code__", None) is not None and _f.__code__.co_firstlineno == 1632:
                    owner_cls = _v
                    break
        calls = []
        obj = object.__new__(owner_cls)
        obj._real_client = types.SimpleNamespace(close=lambda: calls.append(1))
        obj.close()
        return "closed" if calls else "open"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
