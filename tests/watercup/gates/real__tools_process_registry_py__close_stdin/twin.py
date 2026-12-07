"""twin for tools/process_registry.py:close_stdin."""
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
    PY_FN = "close_stdin"
    C_FN = "close_stdin"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        closed = []
        stdin = types.SimpleNamespace(close=lambda: closed.append(1))
        proc = types.SimpleNamespace(stdin=stdin)
        session = types.SimpleNamespace(proc=proc)
        obj.get = lambda session_id: session
        try:
            r = obj.close_stdin(fx.get("session_id") or "s1")
            return "closed|%s" % (r if isinstance(r, (bool, int)) else type(r).__name__)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
