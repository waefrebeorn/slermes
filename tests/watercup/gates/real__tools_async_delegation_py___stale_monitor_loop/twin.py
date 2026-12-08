"""twin for agent/subagents/background.py:_stale_monitor_loop."""
import json
import os
import sys
import tempfile
import threading
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "agent/subagents/background.py"
    PY_FN = "_stale_monitor_loop"
    C_FN = "_stale_monitor_loop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_monitor_stop", None)
        _ev = threading.Event()
        _ev.set()
        try:
            mod._monitor_stop = _ev
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod._monitor_stop = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
