"""twin for agent/relay_runtime.py:_end_operation."""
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
    PY_FN = "_end_operation"
    C_FN = "_end_operation"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "_end_operation" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._active_operations = 1
        obj._operations_idle = _th.Event()
        obj._sessions_lock = _th.Lock()
        obj._end_operation()
        return "%s|%s" % (obj._active_operations, obj._operations_idle.is_set())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
