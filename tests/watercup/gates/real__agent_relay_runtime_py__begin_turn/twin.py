"""twin for agent/relay_runtime.py:begin_turn."""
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
    PY_FN = "begin_turn"
    C_FN = "begin_turn"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "begin_turn" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._active_turns = {}
        obj._active_turns_lock = _th.Lock()
        lease = types.SimpleNamespace(released=True)
        try:
            obj.begin_turn(lease, turn_id="t1", task_id="task1")
            return "returned"
        except RuntimeError:
            return "raise:RuntimeError"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
