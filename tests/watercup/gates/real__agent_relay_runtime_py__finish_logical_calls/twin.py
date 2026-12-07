"""twin for agent/relay_runtime.py:finish_logical_calls."""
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
    PY_FN = "finish_logical_calls"
    C_FN = "finish_logical_calls"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "finish_logical_calls" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        turn = types.SimpleNamespace(closed=True, finalize_lock=_th.Lock())
        r = obj.finish_logical_calls(turn, outcome="ok")
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
