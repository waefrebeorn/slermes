"""twin for agent/relay_runtime.py:_begin_operation."""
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
    PY_FN = "_begin_operation"
    C_FN = "_begin_operation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_begin_operation" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._closing = False
        obj._active_operations = 0
        obj._operations_idle = _th.Event()
        obj._sessions_lock = _th.Lock()
        obj._begin_operation()
        return str(obj._active_operations)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
