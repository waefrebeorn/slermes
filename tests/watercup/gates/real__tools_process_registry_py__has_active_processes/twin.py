"""twin for tools/process_registry.py:has_active_processes."""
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
    PY_FN = "has_active_processes"
    C_FN = "has_active_processes"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._running = {"a": types.SimpleNamespace(exited=False, detached=False, task_id="t1", owner_task_id="t1")}
        obj._finished = {}
        return str(obj.has_active_processes(fx.get("task_id") or "t1"))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
