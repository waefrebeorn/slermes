"""twin for tools/process_registry.py:count_running."""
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
    PY_FN = "count_running"
    C_FN = "count_running"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        obj = object.__new__(cls)
        import threading as _th
        obj._lock = _th.RLock()
        obj._running = {"a": object(), "b": object()}
        obj._finished = {}
        return str(obj.count_running())

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
