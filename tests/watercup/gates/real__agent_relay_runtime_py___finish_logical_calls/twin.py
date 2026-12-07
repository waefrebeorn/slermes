"""twin for agent/relay_runtime.py:_finish_logical_calls."""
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
    PY_FN = "_finish_logical_calls"
    C_FN = "_finish_logical_calls"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_finish_logical_calls" in vars(_v):
                owner_cls = _v
                break
        turn = types.SimpleNamespace(lease=types.SimpleNamespace(live_runtime=lambda: None))
        r = owner_cls._finish_logical_calls(turn, outcome="ok")
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
