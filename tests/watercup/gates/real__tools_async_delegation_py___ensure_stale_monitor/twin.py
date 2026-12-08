"""twin for agent/subagents/background.py:_ensure_stale_monitor."""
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
    PY_FN = "_ensure_stale_monitor"
    C_FN = "_ensure_stale_monitor"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "_monitor_thread", None)
        try:
            mod._monitor_thread = types.SimpleNamespace(is_alive=lambda: True)
            r = self._fn()
            return "returned" if r is None else "value"
        finally:
            mod._monitor_thread = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
