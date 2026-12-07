"""twin for hermes_cli/goals.py:load_goal."""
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
    PY_FN = "load_goal"
    C_FN = "load_goal"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved_db = getattr(mod, "_get_session_db", None)
        try:
            if saved_db is not None:
                mod._get_session_db = lambda: None
            r = self._fn(fx.get("session_id") or "s1")
            return "None" if r is None else "value"
        finally:
            if saved_db is not None:
                mod._get_session_db = saved_db

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
