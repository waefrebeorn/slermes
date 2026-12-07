"""twin for tools/process_registry.py:has_active_for_session."""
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
    PY_FN = "has_active_for_session"
    C_FN = "has_active_for_session"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        s = types.SimpleNamespace(session_key=fx.get("session_key") or "sk1", exited=False, detached=False)
        obj._running = {"a": s}
        obj._finished = {}
        return str(obj.has_active_for_session(fx.get("session_key") or "sk1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
