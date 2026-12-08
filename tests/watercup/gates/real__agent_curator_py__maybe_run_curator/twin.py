"""twin for agent/curator.py:maybe_run_curator."""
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
    PY_MODULE = "agent/curator.py"
    PY_FN = "maybe_run_curator"
    C_FN = "maybe_run_curator"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "should_run_now", None)
        try:
            if saved is not None:
                mod.should_run_now = lambda *a, **kw: False
            return "None" if self._fn() is None else "value"
        finally:
            if saved is not None:
                mod.should_run_now = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
