"""twin for agent/relay_runtime.py:retry_pending_cleanup."""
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
    PY_FN = "retry_pending_cleanup"
    C_FN = "retry_pending_cleanup"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "retry_pending_cleanup" in vars(_v):
                _f = vars(_v)["retry_pending_cleanup"]
                if getattr(_f, "__code__", None) is not None:
                    owner_cls = _v
                    break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._owners = {12345}
        obj._lock = _th.Lock()
        obj._state = "ACTIVE"
        obj.retry_pending_cleanup()
        return "kept" if obj._owners else "cleared"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
