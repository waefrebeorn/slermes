"""twin for hermes_cli/goals.py:clear_goal."""
import json
import os
import sys
import tempfile
import types
from datetime import datetime, timedelta, timezone
from pathlib import Path

from watercup_twin_runtime import TwinBase

class _Twin(TwinBase):
    PY_MODULE = "hermes_cli/goals.py"
    PY_FN = "clear_goal"
    C_FN = "clear_goal"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_load = getattr(mod, "load_goal", None)
        try:
            if saved_load is not None:
                mod.load_goal = lambda session_id: None
            r = self._fn(fx.get("session_id") or "s1")
            return "returned" if r is None else "value"
        finally:
            if saved_load is not None:
                mod.load_goal = saved_load

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
