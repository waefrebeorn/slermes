"""twin for tools/process_registry.py:snapshot_running_ids."""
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
    PY_FN = "snapshot_running_ids"
    C_FN = "snapshot_running_ids"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._running = {"b": types.SimpleNamespace(id="b", task_id="t1", owner_task_id="t1", exited=False, detached=False), "a": types.SimpleNamespace(id="a", task_id="t1", owner_task_id="t1", exited=False, detached=False)}
        obj._finished = {}
        r = obj.snapshot_running_ids(fx.get("task_id") or "t1")
        return ",".join(sorted(r)) if isinstance(r, (set, frozenset, list, tuple)) else str(r)

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
