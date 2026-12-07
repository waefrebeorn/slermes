"""twin for tools/process_registry.py:_global_watch_admit."""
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
    PY_FN = "_global_watch_admit"
    C_FN = "_global_watch_admit"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        cls = vars(self._mod)["ProcessRegistry"]
        import threading as _th
        obj = object.__new__(cls)
        obj._global_watch_lock = _th.RLock()
        obj._global_watch_tripped_until = 0.0
        obj._global_watch_suppressed_during_trip = 0
        obj._global_watch_window_start = 1000.0
        obj._global_watch_window_hits = 0
        return str(obj._global_watch_admit(float(fx.get("now") or 1000.0)))

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
