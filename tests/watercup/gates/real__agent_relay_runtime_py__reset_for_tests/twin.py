"""twin for agent/relay_runtime.py:reset_for_tests."""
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
    PY_FN = "reset_for_tests"
    C_FN = "reset_for_tests"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "reset_for_tests" in vars(_v):
                _f = vars(_v)["reset_for_tests"]
                if getattr(_f, "__code__", None) is not None and _f.__code__.co_firstlineno == 360:
                    owner_cls = _v
                    break
        import threading as _th
        calls = []
        obj = object.__new__(owner_cls)
        obj._owners = {12345}
        obj._lock = _th.Lock()
        obj.retry_pending_cleanup = lambda: calls.append("cleanup")
        obj.reset_for_tests()
        return "%d|%s" % (len(obj._owners), calls[0] if calls else "none")

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
