"""twin for agent/curator.py:should_run_now."""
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
    PY_FN = "should_run_now"
    C_FN = "should_run_now"

    def call(self, inp, inputs, idx=0):
        fx = json.loads(inp)
        mod = self._mod
        saved = getattr(mod, "is_enabled", None)
        try:
            if saved is not None:
                mod.is_enabled = lambda: False
            return str(self._fn())
        finally:
            if saved is not None:
                mod.is_enabled = saved

    def norm(self, c, result):
        c.valstr(result)


_t = _Twin()
trace = _t.trace
run = _t.run
