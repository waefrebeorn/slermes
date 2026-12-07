"""twin for agent/relay_runtime.py:managed_execution_enabled."""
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
    PY_FN = "managed_execution_enabled"
    C_FN = "managed_execution_enabled"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "managed_execution_enabled" in vars(_v):
                owner_cls = _v
                break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._execution_consumers = {"c1"} if fx.get("present") else set()
        obj._execution_consumers_lock = _th.Lock()
        return str(obj.managed_execution_enabled())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
