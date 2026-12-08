"""twin for hermes_cli/loops.py:clear_loop."""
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
    PY_MODULE = "hermes_cli/loops.py"
    PY_FN = "clear_loop"
    C_FN = "clear_loop"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "load_loop", None)
        try:
            if saved is not None:
                mod.load_loop = lambda sid: None
            r = self._fn(fx.get("session_id") or "s1")
            return "returned" if r is None else "value"
        finally:
            if saved is not None:
                mod.load_loop = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
