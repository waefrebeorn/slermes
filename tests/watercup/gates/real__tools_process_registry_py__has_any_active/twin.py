"""twin for tools/process_registry.py:has_any_active."""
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
    PY_FN = "has_any_active"
    C_FN = "has_any_active"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._running = {"a": types.SimpleNamespace(exited=False, detached=False)}
        obj._finished = {}
        return str(obj.has_any_active())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
