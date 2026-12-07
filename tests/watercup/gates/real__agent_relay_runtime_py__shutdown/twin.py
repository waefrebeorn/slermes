"""twin for agent/relay_runtime.py:shutdown."""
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
    PY_FN = "shutdown"
    C_FN = "shutdown"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        owner_cls = None
        for _v in vars(self._mod).values():
            if isinstance(_v, type) and "shutdown" in vars(_v):
                _f = vars(_v)["shutdown"]
                if getattr(_f, "__code__", None) is not None:
                    owner_cls = _v
                    break
        import threading as _th
        obj = object.__new__(owner_cls)
        obj._sessions_lock = _th.Lock()
        obj._shutdown_started = True
        obj._closing = True
        obj._active_operations = 0
        obj._finish_shutdown = lambda: (_ for _ in ()).throw(RuntimeError("must not run"))
        r = obj.shutdown()
        return "returned" if r is None else "value"

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
