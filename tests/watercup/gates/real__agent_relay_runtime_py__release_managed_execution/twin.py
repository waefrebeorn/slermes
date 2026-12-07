"""twin for agent/relay_runtime.py:release_managed_execution."""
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
    PY_FN = "release_managed_execution"
    C_FN = "release_managed_execution"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "release_managed_execution" in vars(_v):
                _f = vars(_v)["release_managed_execution"]
                if getattr(_f, "__code__", None) is not None:
                    owner_cls = _v
                    break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._execution_consumers = {"c1", "c2"}
        obj._execution_consumers_lock = _th.Lock()
        obj.release_managed_execution(fx.get("consumer") or "c1")
        return str(len(obj._execution_consumers))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
