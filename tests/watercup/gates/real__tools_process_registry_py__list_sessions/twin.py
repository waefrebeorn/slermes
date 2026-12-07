"""twin for tools/process_registry.py:list_sessions."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "tools/process_registry.py"
    PY_FN = "list_sessions"
    C_FN = "list_sessions"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        s = types.SimpleNamespace(id="s1", exited=False, detached=False)
        obj._running = {"s1": s}
        obj._finished = {}
        try:
            r = obj.list_sessions()
            return "count:%d" % len(r) if isinstance(r, list) else str(type(r).__name__)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
