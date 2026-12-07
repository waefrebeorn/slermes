"""twin for hermes_cli/gateway.py:_windows_scheduled_task_supervises."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/gateway.py"
    PY_FN = "_windows_scheduled_task_supervises"
    C_FN = "_windows_scheduled_task_supervises"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = mod._windows_scheduled_task_state
        seen = {}
        try:
            mod._windows_scheduled_task_state = lambda name: seen.update(name=name) or fx.get("state")
            r = self._fn(fx.get("task_name") or "HermesGateway")
            return "%s|%s" % ("1" if r else "0", seen.get("name"))
        finally:
            mod._windows_scheduled_task_state = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
