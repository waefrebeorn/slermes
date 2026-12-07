"""twin for tools/process_registry.py:submit_stdin."""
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
    PY_FN = "submit_stdin"
    C_FN = "submit_stdin"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        writes = []
        stdin = types.SimpleNamespace(write=lambda data: writes.append(data), flush=lambda: None)
        proc = types.SimpleNamespace(stdin=stdin, poll=lambda: None)
        session = types.SimpleNamespace(id="s1", proc=proc, exited=False, detached=False)
        obj.get = lambda session_id: session
        obj._running = {"s1": session}
        try:
            r = obj.submit_stdin(fx.get("session_id") or "s1", fx.get("data") or "hello\n")
            return "submitted|%s" % (r.get("status") if isinstance(r, dict) else r)
        except Exception as exc:
            return "exc:%s" % type(exc).__name__

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
